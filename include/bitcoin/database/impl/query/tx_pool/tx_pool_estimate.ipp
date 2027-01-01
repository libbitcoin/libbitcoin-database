/**
 * Copyright (c) 2011-2027 libbitcoin developers
 *
 * This file is part of libbitcoin.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef LIBBITCOIN_DATABASE_QUERY_TX_POOL_ESTIMATE_IPP
#define LIBBITCOIN_DATABASE_QUERY_TX_POOL_ESTIMATE_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// Marks of the rows continue the projection, and any others restart it.
TEMPLATE
bool CLASS::get_pool_projection(pool_projection& projection, size_t count,
    const pool_totals& budget) const NOEXCEPT
{
    pool_resolution kept{};
    return get_pool_projection(projection, kept, count, budget);
}

TEMPLATE
bool CLASS::get_pool_projection(pool_projection& projection,
    pool_resolution& kept, size_t count,
    const pool_totals& budget) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    pool_links owners{};
    algorithm::owners(owners, columns);
    columns.owners = owners;

    if (projection.marks.size() != columns.cells.size())
        set_pool_resolution(projection, kept, columns);

    pool_links rows{};
    while (!projection.exhausted && projection.blocks.size() < count)
        algorithm::project(rows, projection, columns, budget,
            store_.bytes_per_sigop());

    return true;
}

// Rows pooled since the projection was resolved are not of its snapshot.
TEMPLATE
bool CLASS::get_pool_continuation(pool_projection& projection, size_t count,
    const pool_totals& budget) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    if (!store_.pool.enabled() || projection.exhausted ||
        projection.blocks.size() >= count)
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    pool_links owners{};
    algorithm::owners(owners, columns);
    columns.owners = owners;

    if (projection.marks.size() > columns.cells.size())
        return false;

    projection.marks.resize(columns.cells.size(), algorithm::mark::excluded);

    pool_links rows{};
    while (!projection.exhausted && projection.blocks.size() < count)
        algorithm::project(rows, projection, columns, budget,
            store_.bytes_per_sigop());

    return true;
}

// Txs of a block stand for arrivals of the interval it closed, at weight
// without sigops, which are not archived.
TEMPLATE
bool CLASS::get_block_arrivals(pool_arrivals& out, const header_link& link,
    size_t count) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    header_links blocks{};
    blocks.reserve(count);
    for (auto block = link; !block.is_terminal() && blocks.size() < count;
        block = query_.to_parent(block))
        blocks.push_back(block);

    out.clear();
    out.resize(blocks.size());
    std::atomic_bool fail{};
    std::vector<size_t> ages(blocks.size());
    std::iota(ages.begin(), ages.end(), zero);
    const auto policy = poolstl::execution::par_if(store_.turbo());

    std::for_each(policy, ages.cbegin(), ages.cend(),
        [&](size_t age) NOEXCEPT
        {
            const auto txs = query_.to_transactions(blocks.at(age));
            if (txs.empty())
            {
                fail = true;
                return;
            }

            auto& takes = out.at(age);
            takes.reserve(sub1(txs.size()));
            for (auto tx = std::next(txs.cbegin()); tx != txs.cend(); ++tx)
            {
                uint64_t fee{};
                size_t light{}, heavy{};
                if (fail || !query_.get_tx_fee(fee, *tx) ||
                    !query_.get_tx_sizes(light, heavy, *tx))
                {
                    fail = true;
                    return;
                }

                const auto weight = possible_wide_cast<uint64_t>(
                    chain::weighted_size(light, heavy));
                takes.push_back({ algorithm::fee_rate(fee, weight), weight });
            }
        });

    return !fail;
}

// Row arrives at height of its context, and counts while it can confirm or has
// confirmed. Rows of top height are of open interval.
TEMPLATE
bool CLASS::get_pool_arrivals(pool_arrivals& out, size_t top,
    size_t count) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    out.clear();
    out.resize(count);
    if (!store_.pool.enabled() || is_zero(count))
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    for (size_t at{}; at < columns.cells.size(); ++at)
    {
        const auto cell = algorithm::from_column(columns.cells[at]);
        if (!algorithm::is_present(cell) && !algorithm::is_boundary(cell))
            continue;

        const size_t height = algorithm::from_column(columns.heights[at]);
        if (height >= top || (top - height) > count)
            continue;

        const auto totals = algorithm::from_column(columns.totals[at]);
        const auto rate = algorithm::fee_rate(totals, store_.bytes_per_sigop());
        const auto weight = algorithm::chargeable(totals,
            store_.bytes_per_sigop());
        out.at(sub1(top - height)).push_back({ rate, weight });
    }

    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
