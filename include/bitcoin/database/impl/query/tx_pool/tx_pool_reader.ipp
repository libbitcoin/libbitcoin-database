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
#ifndef LIBBITCOIN_DATABASE_QUERY_TX_POOL_READER_IPP
#define LIBBITCOIN_DATABASE_QUERY_TX_POOL_READER_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

TEMPLATE
CLASS::tx_pool(Store& store, const query<Store>& query) NOEXCEPT
  : store_(store), query_(query)
{
}

TEMPLATE
bool CLASS::enabled() const NOEXCEPT
{
    return store_.pool.enabled();
}

// Candidates verified against pool following iterator disposal.
TEMPLATE
tx_link CLASS::to_witness_tx(const hash_digest& key) const NOEXCEPT
{
    std::shared_lock lock{ compact_mutex_ };
    std::vector<table::pool::link> candidates{};
    for (auto it = store_.wtxid.it({ key }); it; ++it)
        candidates.push_back(*it);

    for (const auto& fk: candidates)
    {
        hash_digest wtxid{};
        const tx_link link{ store_.pool.get_key(fk) };
        if (store_.pool.first(link) == fk && get_pooled_wtxid_(wtxid, fk) &&
            wtxid == key)
            return link;
    }

    return {};
}

TEMPLATE
bool CLASS::get_pooled_wtxid(hash_digest& out,
    const tx_link& link) const NOEXCEPT
{
    if (!store_.pool.enabled())
        return false;

    std::shared_lock lock{ compact_mutex_ };
    const auto fk = store_.pool.first(link);
    return !fk.is_terminal() && get_pooled_wtxid_(out, fk);
}

TEMPLATE
hash_digest CLASS::get_pooled_wtxid(const pool_link& link) const NOEXCEPT
{
    hash_digest out{};
    std::shared_lock lock{ compact_mutex_ };
    return get_pooled_wtxid_(out, link) ? out : hash_digest{};
}

TEMPLATE
bool CLASS::is_pooled(const tx_link& link) const NOEXCEPT
{
    if (!store_.pool.enabled())
        return false;

    std::shared_lock lock{ compact_mutex_ };
    return !store_.pool.first(link).is_terminal();
}

TEMPLATE
pool_link CLASS::to_pool_row(const tx_link& link) const NOEXCEPT
{
    return store_.pool.enabled() ? store_.pool.first(link) : pool_link{};
}

TEMPLATE
pool_link CLASS::to_pool_prior(const pool_link& link) const NOEXCEPT
{
    if (!store_.pool.enabled())
        return {};

    auto found = false;
    for (auto it = store_.pool.it(store_.pool.get_key(link)); it; ++it)
    {
        if (found)
            return *it;

        found = (*it == link);
    }

    return {};
}

TEMPLATE
tx_state CLASS::get_tx_state(const tx_link& link) const NOEXCEPT
{
    if (query_.is_confirmed_tx(link))
        return tx_state::confirmed;

    std::shared_lock lock{ compact_mutex_ };
    return get_row_state(to_pool_row(link));
}

// protected
TEMPLATE
tx_state CLASS::get_tx_state_(const tx_link& link) const NOEXCEPT
{
    if (query_.is_confirmed_tx(link))
        return tx_state::confirmed;

    return get_row_state(to_pool_row(link));
}

// protected
// A row is committed before it is indexed.
TEMPLATE
tx_state CLASS::get_row_state(const pool_link& link) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    const auto& index = store_.pool_index;
    if (link.is_terminal() || link.value >= index.count().value)
        return tx_state::unknown;

    const auto cell = index.cells.at(link.value);
    if (algorithm::is_present(cell))
        return tx_state::confirmable;

    return algorithm::is_absent(cell) ? tx_state::unconfirmable :
        tx_state::unknown;
}

TEMPLATE
bool CLASS::get_pool_states(pool_states& out, const tx_links& links,
    bool conflicts) const NOEXCEPT
{
    if (!get_row_states(out, links))
        return false;

    if (conflicts)
        return true;

    pool_choices choices{};
    return get_chosen_states(out, choices);
}

TEMPLATE
bool CLASS::get_unconfirmed_states(pool_states& out, const tx_links& links,
    const pool_receipts& receipts, pool_outcome outcome) const NOEXCEPT
{
    if (!get_row_states(out, links))
        return false;

    size_t txs{};
    size_t confirmable{};
    address_totals totals{};
    pool_choices choices{};
    if (outcome != pool_outcome::expected)
    {
        if (!get_unconfirmed_totals(totals, txs, confirmable, choices, receipts,
            outcome))
            return false;
    }

    return get_chosen_states(out, choices);
}

// protected
TEMPLATE
bool CLASS::get_chosen_states(pool_states& out,
    pool_choices& choices) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    if (out.empty())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    for (auto& [link, state]: out)
    {
        if (state.state != tx_state::confirmable)
            continue;

        const auto fk = store_.pool.first(guards.pool, tx_link{ link });
        if (fk.value >= columns.cells.size())
            return false;

        if (!is_chosen(choices, columns,
            possible_narrow_cast<link_t>(fk.value)))
            state.state = tx_state::unconfirmable;
    }

    return true;
}

// protected
TEMPLATE
bool CLASS::get_row_states(pool_states& out,
    const tx_links& links) const NOEXCEPT
{
    out.clear();
    if (!store_.pool.enabled())
        return true;

    out.reserve(links.size());
    for (const tx_link link: links)
    {
        const auto fk = store_.pool.first(link);
        if (fk.is_terminal())
            continue;

        table::pool_total total{};
        table::pool::record pooled{};
        if (!store_.pool.totals.get(fk, total) ||
            !store_.pool.get(fk, pooled))
            return false;

        out.insert_or_assign(link.value, pool_state
        {
            get_row_state(fk), total.fee, pooled.time
        });
    }

    return true;
}

TEMPLATE
bool CLASS::get_pool_entries(pool_entries& out, const tx_links& links,
    bool conflicts) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return true;

    pool_links rows{};
    pool_entries entries{};
    for (const tx_link link: links)
    {
        const auto fk = store_.pool.first(link);
        if (fk.is_terminal())
            continue;

        hash_digest wtxid{};
        if (!get_pooled_wtxid_(wtxid, fk))
            return false;

        rows.push_back(possible_narrow_cast<link_t>(fk.value));
        entries.push_back({ link.value, wtxid });
    }

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    pool_choices choices{};
    const auto presented = to_pool_filter(choices, columns, conflicts);

    pool_links relatives{};
    out.reserve(rows.size());
    for (size_t index{}; index < rows.size(); ++index)
    {
        const auto row = rows.at(index);
        if (row >= columns.cells.size() || !presented(row))
            continue;

        table::pool::record pooled{};
        if (!store_.pool.get(guards.pool, pool_link{ row }, pooled))
            return false;

        auto& entry = entries.at(index);
        entry.totals = algorithm::from_column(columns.totals[row]);
        entry.height = algorithm::from_column(columns.heights[row]);
        entry.time = pooled.time;

        get_related_rows(relatives, columns, row, true, false, presented);
        entry.parents = to_pool_txs(guards.pool, relatives);
        get_related_rows(relatives, columns, row, false, false, presented);
        entry.children = to_pool_txs(guards.pool, relatives);
        get_related_rows(relatives, columns, row, true, true, presented);
        entry.ancestors = get_row_totals(columns, row, relatives);
        get_related_rows(relatives, columns, row, false, true, presented);
        entry.descendants = get_row_totals(columns, row, relatives);
        out.push_back(std::move(entry));
    }

    return true;
}

TEMPLATE
code CLASS::get_pooled(pooled_tx& out, const tx_link& link,
    const context& ctx) const NOEXCEPT
{
    using prevout = table::prevout::slab_get;
    if (!store_.pool.enabled())
        return error::unvalidated;

    std::shared_lock lock{ compact_mutex_ };
    const auto fk = store_.pool.first(link);
    if (fk.is_terminal())
        return error::unvalidated;

    table::pool_scalar flags{}, height{}, median{};
    if (!store_.pool.flags.get(fk, flags) ||
        !store_.pool.heights.get(fk, height) ||
        !store_.pool.medians.get(fk, median))
        return error::integrity;

    if (!query_.is_sufficient(ctx, { flags.value, height.value, median.value }))
        return error::unvalidated;

    table::pool_edge edge{};
    table::pool_total total{};
    if (!store_.pool.totals.get(fk, total) || !store_.pool.edges.get(fk, edge))
        return error::integrity;

    table::spends::get_refs::parents parents(out.prevouts.size());
    table::spends::get_refs run{ {}, parents };
    if (!store_.spends.get(edge.spends_fk, run))
        return error::integrity;

    out.fee = total.fee;
    out.sigops = total.sigops;
    std::ranges::transform(parents, out.prevouts.begin(),
        [](auto merged) NOEXCEPT
        {
            return pooled_tx::prevout
            {
                prevout::output_tx_fk(merged), prevout::coinbase(merged)
            };
        });

    return error::success;
}

// protected
// Tx of uncommitted record (its key does not resolve to it) is terminal.
TEMPLATE
tx_link CLASS::to_pool_tx(const memory& pool,
    const pool_link& link) const NOEXCEPT
{
    const tx_link tx{ store_.pool.get_key(pool, link) };
    return store_.pool.first(pool, tx) == link ? tx : tx_link{};
}

TEMPLATE
tx_link CLASS::to_pool_tx(const pool_link& link) const NOEXCEPT
{
    return to_pool_tx(store_.pool.get_memory(), link);
}

TEMPLATE
bool CLASS::get_pooled_totals(pool_totals& out,
    const tx_link& link) const NOEXCEPT
{
    if (!store_.pool.enabled())
        return false;

    std::shared_lock lock{ compact_mutex_ };
    const auto fk = store_.pool.first(link);
    if (fk.is_terminal())
        return false;

    table::pool_total total{};
    if (!store_.pool.totals.get(fk, total))
        return false;

    out = { total.fee, total.weight, total.sigops };
    return true;
}

TEMPLATE
bool CLASS::get_pooled_fee(uint64_t& out, const tx_link& link) const NOEXCEPT
{
    size_t height{};
    return get_pooled_fee(out, height, link);
}

TEMPLATE
bool CLASS::get_pooled_fee(uint64_t& fee, size_t& height,
    const tx_link& link) const NOEXCEPT
{
    size_t weight{};
    return get_pooled_fee(fee, weight, height, link);
}

TEMPLATE
bool CLASS::get_pooled_fee(uint64_t& fee, size_t& weight, size_t& height,
    const tx_link& link) const NOEXCEPT
{
    if (!store_.pool.enabled())
        return false;

    std::shared_lock lock{ compact_mutex_ };
    const auto fk = store_.pool.first(link);
    if (fk.is_terminal())
        return false;

    table::pool_total total{};
    table::pool_scalar pooled{};
    if (!store_.pool.heights.get(fk, pooled) ||
        !store_.pool.totals.get(fk, total))
        return false;

    fee = total.fee;
    weight = total.weight;
    height = pooled.value;
    return true;
}

// protected
TEMPLATE
bool CLASS::get_pooled_wtxid_(hash_digest& out,
    const pool_link& link) const NOEXCEPT
{
    using namespace system;
    table::pool_word id0{}, id1{}, id2{}, id3{};
    if (!store_.pool.id0.get(link, id0) ||
        !store_.pool.id1.get(link, id1) ||
        !store_.pool.id2.get(link, id2) ||
        !store_.pool.id3.get(link, id3))
        return false;

    using lane_t = schema::pool::witness_lane;
    using lanes_t = std::array<lane_t, schema::pool::witness_lanes>;
    const auto words = to_little_endians(lanes_t
    {
        id0.word, id1.word, id2.word, id3.word
    });

    out = array_cast<uint8_t>(words);
    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
