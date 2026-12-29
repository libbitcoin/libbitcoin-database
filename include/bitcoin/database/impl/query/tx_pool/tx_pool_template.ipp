/**
 * Copyright (c) 2011-2026 libbitcoin developers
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
#ifndef LIBBITCOIN_DATABASE_QUERY_TX_POOL_TEMPLATE_IPP
#define LIBBITCOIN_DATABASE_QUERY_TX_POOL_TEMPLATE_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

TEMPLATE
bool CLASS::get_pool_template(pool_template& out, pool_projection& projection,
    const pool_totals& budget) const NOEXCEPT
{
    pool_resolution kept{};
    return get_pool_template(out, projection, kept, budget);
}

TEMPLATE
bool CLASS::get_pool_template(pool_template& out, pool_projection& projection,
    pool_resolution& kept, const pool_totals& budget) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using lane_t = schema::pool::witness_lane;
    out = {};
    projection = {};
    out.witness_leaves.push_back(null_hash);
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    pool_links owners{};
    algorithm::owners(owners, columns);
    columns.owners = owners;

    pool_links rows{};
    set_pool_resolution(projection, kept, columns);
    algorithm::project(rows, projection, columns, budget,
        store_.bytes_per_sigop());

    const std::array lanes
    {
        store_.pool.id0.get_raw(), store_.pool.id1.get_raw(),
        store_.pool.id2.get_raw(), store_.pool.id3.get_raw()
    };

    // Overallocate as required for the common merkle scenario.
    const auto count = add1(rows.size());
    const auto size = is_odd(count) && !is_one(count) ? add1(count) : count;
    out.links.reserve(rows.size());
    out.witness_leaves.reserve(size);
    for (const auto row: rows)
    {
        const tx_link tx{ store_.pool.get_key(guards.pool, pool_link{ row }) };
        if (tx.is_terminal())
            return false;

        hash_digest wtxid{};
        auto it = wtxid.begin();
        for (const auto lane: lanes)
            it = std::copy_n(std::next(lane, row * sizeof(lane_t)),
                sizeof(lane_t), it);

        const auto totals = algorithm::from_column(columns.totals[row]);
        out.fees = ceilinged_add(out.fees, totals.fee);
        out.witness_leaves.push_back(wtxid);
        out.links.push_back(tx);
    }

    return true;
}

TEMPLATE
bool CLASS::get_template_txs(template_txs& out,
    const tx_links& links) const NOEXCEPT
{
    using prevout = table::prevout::slab_get;
    out.clear();
    out.reserve(links.size());
    std::unordered_map<tx_link::integer, size_t> positions{};
    positions.reserve(links.size());
    for (const tx_link link: links)
    {
        table::pool_edge edge{};
        table::pool_total total{};
        const auto fk = store_.pool.first(link);
        if (fk.is_terminal() || !store_.pool.totals.get(fk, total) ||
            !store_.pool.edges.get(fk, edge))
            return false;

        table::spends::get_refs::parents parents(edge.inputs);
        table::spends::get_refs spent{ {}, parents };
        if (!store_.spends.get(edge.spends_fk, spent))
            return false;

        template_tx tx{ get_pooled_wtxid_(fk), total.fee, total.sigops, {} };
        for (const auto merged: parents)
        {
            const tx_link parent{ prevout::output_tx_fk(merged) };
            const auto it = positions.find(parent.value);
            if (it == positions.end())
                continue;

            if (!system::contains(tx.parents, it->second))
                tx.parents.push_back(it->second);
        }

        positions.emplace(link.value, out.size());
        out.push_back(std::move(tx));
    }

    return true;
}

// Rows pooled since the projection was resolved are not of its snapshot.
TEMPLATE
bool CLASS::get_pool_successors(pool_templates& out,
    pool_projection& projection, size_t count,
    const pool_totals& budget) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    out.clear();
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
    {
        const auto blocks = projection.blocks.size();
        algorithm::project(rows, projection, columns, budget,
            store_.bytes_per_sigop());

        if (projection.blocks.size() == blocks)
            continue;

        pool_template block{};
        block.links.reserve(rows.size());
        for (const auto row: rows)
        {
            const tx_link tx{ store_.pool.get_key(guards.pool,
                pool_link{ row }) };
            if (tx.is_terminal())
                return false;

            const auto totals = algorithm::from_column(columns.totals[row]);
            block.fees = system::ceilinged_add(block.fees, totals.fee);
            block.links.push_back(tx);
        }

        out.push_back(std::move(block));
    }

    return true;
}

// protected
TEMPLATE
void CLASS::set_pool_resolution(pool_projection& projection,
    pool_resolution& kept, const pool_columns& columns) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    projection = {};
    projection.marks.resize(columns.cells.size());
    algorithm::resolve(projection.marks, kept, columns,
        store_.maximum_outcomes(), store_.cutoff_rate(),
        store_.bytes_per_sigop());
}

} // namespace database
} // namespace libbitcoin

#endif
