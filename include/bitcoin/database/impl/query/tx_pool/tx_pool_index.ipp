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
#ifndef LIBBITCOIN_DATABASE_QUERY_TX_POOL_INDEX_IPP
#define LIBBITCOIN_DATABASE_QUERY_TX_POOL_INDEX_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

TEMPLATE
code CLASS::compact(bool& deferred, pool_links& out,
    const typename Store::event_handler& handler) NOEXCEPT
{
    out.clear();
    deferred = false;
    if (!query_.is_coalesced())
        return error::not_coalesced;

    std::unique_lock lock{ compact_mutex_, std::try_to_lock };
    deferred = !lock.owns_lock();
    if (deferred)
        return error::success;

    return store_.compact(out, store_.compact_ratio(), handler);
}

// Pool index rebuilt from compacted pool. Retained rows are confirmable, so
// none has a stored cause of absence. Inputs follow row order, so row joins
// only rings of rows rebuilt before it. Parent may follow its child, so all
// rows are set before any input is linked.
TEMPLATE
bool CLASS::set_pool_index() NOEXCEPT
{
    if (!store_.pool.enabled())
        return true;

    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    constexpr auto none = algorithm::none;

    if (!store_.pool_index.truncate(0) ||
        !store_.spends_index.truncate(0))
        return false;

    const auto count = store_.pool.count().value;
    if (!set_pool_rows({}, count))
        return false;

    for (pool_link::integer row{}; row < count; ++row)
    {
        const tx_link tx{ store_.pool.get_key(row) };
        table::pool_edge edge{};
        if (!store_.pool.edges.get(row, edge))
            return false;

        const auto inputs = edge.inputs;
        table::spends::get_refs::parents prevouts(inputs);
        table::spends::get_refs spent{ {}, prevouts };
        if (!store_.spends.get(edge.spends_fk, spent))
            return false;

        spends_links mates(inputs, none);
        pool_links parents(inputs, none);
        for (uint32_t at{}; at < inputs; ++at)
        {
            using prevout = table::prevout::slab_get;
            const tx_link parent{ prevout::output_tx_fk(prevouts.at(at)) };
            const auto parent_fk = store_.pool.first(parent);
            if (!parent_fk.is_terminal())
                parents.at(at) = possible_narrow_cast<link_t>(parent_fk.value);

            bool conflict{};
            auto& mate = mates.at(at);
            const auto point = query_.get_point_key(query_.to_point(tx, at));
            point_spenders spenders{};
            get_point_spenders(spenders, conflict, point, tx, true);
            if (!get_pooled_spender(mate, store_.pool.get_memory(), spenders,
                edge.spends_fk))
                return false;
        }

        if (!set_pool_links(edge.spends_fk, parents, mates))
            return false;

        // A row its key does not resolve to has been pooled again later.
        using row_cell = table::pool_index::replace;
        constexpr auto purged = bit_or(algorithm::absent, algorithm::purged);
        if ((store_.pool.first(tx) != row) &&
            !store_.pool_index.cells.set(row, row_cell{ {}, purged }))
            return false;
    }

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    system::pool::settle(columns);
    system::pool::label(columns);
    return true;
}

// protected
// Cell and children head of each row in range.
TEMPLATE
bool CLASS::set_pool_rows(pool_link::integer begin,
    pool_link::integer end) NOEXCEPT
{
    using row_cell = table::pool_index::replace;
    constexpr auto none = system::pool::algorithm::none;
    constexpr auto absent = system::pool::algorithm::absent;
    auto& index = store_.pool_index;
    if (!index.expand(end))
        return false;

    // An accessor guards every column of its table against remap.
    const auto guard = index.get_memory();
    for (auto row = begin; row < end; ++row)
        if (!index.cells.set(guard, row, row_cell{ {}, absent }) ||
            !index.children.set(guard, row, row_cell{ {}, none }))
            return false;

    return true;
}

// protected
// Each input's parent row,
// sibling (joining list of inputs spending its parent) and
// rival (joining ring of inputs spending its point at a pooled spender of it).
TEMPLATE
bool CLASS::set_pool_links(spends_link::integer start,
    const pool_links& parents, const spends_links& mates) NOEXCEPT
{
    using namespace system;
    using link_t = system::pool::algorithm::link_t;
    using row_cell = table::pool_index::replace;
    using input_cell = table::spends_index::replace;
    constexpr auto none = system::pool::algorithm::none;
    auto& index = store_.pool_index;
    auto& links = store_.spends_index;

    const auto inputs = parents.size();
    const auto end = start + possible_narrow_cast<link_t>(inputs);
    if (!links.expand(end))
        return false;

    // An accessor guards every column of its table against remap.
    const auto index_guard = index.get_memory();
    const auto links_guard = links.get_memory();
    if (is_nonzero(inputs) && (!index_guard || !links_guard))
        return false;

    for (size_t at{}; at < inputs; ++at)
    {
        const auto input = start + possible_narrow_cast<link_t>(at);
        const auto parent = parents.at(at);
        const auto mate = mates.at(at);
        auto sibling = none;
        auto rival = none;

        if (parent != none)
        {
            sibling = index.children.at(index_guard, parent);
            if (!index.children.set(index_guard, parent, row_cell{ {}, input }))
                return false;
        }

        if (mate != none)
        {
            const auto next = links.rivals.at(links_guard, mate);
            rival = (next == none) ? mate : next;
            if (!links.rivals.set(links_guard, mate, input_cell{ {}, input }))
                return false;
        }

        if (!links.rows.set(links_guard, input, input_cell{ {}, parent }) ||
            !links.siblings.set(links_guard, input,
                input_cell{ {}, sibling }) ||
            !links.rivals.set(links_guard, input, input_cell{ {}, rival }))
            return false;
    }

    return true;
}

// protected
// Index heads hold no count cell, so each column is a plain array of cells.
TEMPLATE
bool CLASS::get_pool_columns(pool_columns& out,
    pool_guards& guards) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    using edges_t = algorithm::edges_t;
    using totals_t = algorithm::totals_t;

    const auto& index = store_.pool_index;
    const auto& links = store_.spends_index;
    const auto rows = std::min(
        possible_narrow_cast<size_t>(store_.pool.count().value),
        possible_narrow_cast<size_t>(index.count().value));

    const auto inputs = std::min(
        possible_narrow_cast<size_t>(store_.spends.count().value),
        possible_narrow_cast<size_t>(links.count().value));

    if (!guards.pool && is_nonzero(rows))
        guards.pool = store_.pool.get_memory();

    if (!guards.pool_index && is_nonzero(rows))
        guards.pool_index = index.get_memory();

    if (!guards.spends_index && is_nonzero(inputs))
        guards.spends_index = links.get_memory();

    if (is_nonzero(rows) && (!guards.pool || !guards.pool_index))
        return false;

    if (is_nonzero(inputs) && !guards.spends_index)
        return false;

    // An unguarded (empty) table has no data.
    link_t* cells{};
    link_t* children{};
    if (guards.pool_index)
    {
        cells = pointer_cast<link_t>(index.cells.get_raw());
        children = pointer_cast<link_t>(index.children.get_raw());
    }

    link_t* spent{};
    link_t* siblings{};
    link_t* rivals{};
    if (guards.spends_index)
    {
        spent = pointer_cast<link_t>(links.rows.get_raw());
        siblings = pointer_cast<link_t>(links.siblings.get_raw());
        rivals = pointer_cast<link_t>(links.rivals.get_raw());
    }

    const auto raw_edges = store_.pool.edges.get_raw();
    const auto raw_totals = store_.pool.totals.get_raw();
    const auto raw_flags = store_.pool.flags.get_raw();
    const auto raw_heights = store_.pool.heights.get_raw();
    const auto raw_medians = store_.pool.medians.get_raw();
    const auto edges = pointer_cast<const edges_t>(raw_edges);
    const auto totals = pointer_cast<const totals_t>(raw_totals);
    out =
    {
        { cells, rows },
        { children, rows },
        { edges, rows },
        { totals, rows },
        { spent, inputs },
        { siblings, inputs },
        { rivals, inputs },
        { pointer_cast<const uint32_t>(raw_flags), rows },
        { pointer_cast<const uint32_t>(raw_heights), rows },
        { pointer_cast<const uint32_t>(raw_medians), rows }
    };

    return true;
}

// protected
// Point archived with one spender is not in duplicate table.
TEMPLATE
void CLASS::get_point_spenders(point_spenders& out, bool& conflicted,
    const point& point, const tx_link& self, bool archived) const NOEXCEPT
{
    using namespace system;
    using link_t = system::pool::algorithm::link_t;
    out.clear();
    conflicted = false;

    if (archived && !store_.duplicate.exists(point))
        return;

    for (const auto& in: query_.to_spenders(point))
    {
        const auto tx = query_.to_input_tx(in);
        if (tx == self)
            continue;

        if (query_.is_confirmed_tx(tx))
            conflicted = true;

        const auto position = in - query_.to_point(tx, zero).value;
        out.push_back({ tx.value, possible_narrow_cast<link_t>(position) });
    }
}

// protected
TEMPLATE
bool CLASS::get_pooled_spender(spends_link::integer& out, const memory& pool,
    const point_spenders& spenders, spends_link::integer bound) const NOEXCEPT
{
    out = system::pool::algorithm::none;
    for (const auto& spender: spenders)
    {
        const auto fk = store_.pool.first(pool, tx_link{ spender.tx });
        if (fk.is_terminal())
            continue;

        table::pool_edge edge{};
        if (!store_.pool.edges.get_raw(fk, edge))
            return false;

        const auto input = edge.spends_fk + spender.offset;
        if (input < bound)
        {
            out = input;
            break;
        }
    }

    return true;
}

// protected
TEMPLATE
bool CLASS::get_pool_conflicts(tx_links& out,
    const tx_links& txs) const NOEXCEPT
{
    for (const auto tx: txs)
    {
        table::transaction::get_puts record{};
        if (!store_.tx.get(tx, record))
            return false;

        // Point links are contiguous (computed).
        const auto end = record.points_fk + record.ins_count;
        for (auto fk = record.points_fk; fk < end; ++fk)
            if (!query_.get_doubles(out, query_.get_point_key(fk)))
                return false;
    }

    return true;
}

TEMPLATE
bool CLASS::is_pool_conflicted(bool& out, const tx_link& link) const NOEXCEPT
{
    out = false;
    table::transaction::get_puts record{};
    if (!store_.tx.get(link, record))
        return false;

    // Point links are contiguous (computed).
    point_spenders spenders{};
    const auto end = record.points_fk + record.ins_count;
    for (auto fk = record.points_fk; !out && fk < end; ++fk)
        get_point_spenders(spenders, out, query_.get_point_key(fk), link, true);

    return true;
}

// Conflicts of block's txs are pooled spenders of its points as of
// transition, as a tx may be pooled after block's prevouts are cached:
// rivals of its pooled txs by ring, and archived spenders of points of
// its other txs. Conflict is cleared at reorganization only if no other
// confirmed tx spends a point of row.
TEMPLATE
bool CLASS::set_pool_block(const header_link& link, bool confirmed) NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    if (!store_.pool.enabled())
        return true;

    // ========================================================================
    const auto scope = query_.get_transactor();

    const auto count = store_.pool.count().value;
    if (is_zero(count))
        return !confirmed || store_.set_pool_top(link);

    table::txs::get_txs txs{};
    if (!store_.txs.at(query_.to_txs(link), txs) || txs.tx_fks.empty())
        return false;

    pool_links block{};
    tx_links unpooled{};
    tx_links spenders{};
    const auto doubles = !is_zero(store_.duplicate.body_size());
    {
        pool_guards guards{};
        algorithm::columns_t columns{};
        if (!get_pool_columns(columns, guards))
            return false;

        const auto beyond = [&](link_t row) NOEXCEPT
        {
            return row >= columns.cells.size();
        };

        // First tx is coinbase, which is not pooled and spends nothing.
        for (auto fk = std::next(txs.tx_fks.cbegin()); fk != txs.tx_fks.cend();
            ++fk)
        {
            const auto pool_fk = store_.pool.first(guards.pool,
                tx_link{ *fk });

            if (pool_fk.is_terminal() || pool_fk.value >= count ||
                beyond(pool_fk.value))
                unpooled.push_back(*fk);
            else
                block.push_back(possible_narrow_cast<link_t>(pool_fk.value));
        }

        if (doubles)
        {
            pool_links rivals{};
            algorithm::rivals(rivals, columns, block);
            for (const auto row: rivals)
                spenders.push_back(tx_link{ store_.pool.get_key(guards.pool,
                    row) }.value);
        }
    }

    if (doubles && !get_pool_conflicts(spenders, unpooled))
        return false;

    auto own = txs.tx_fks;
    std::ranges::sort(own);
    tx_links conflicting{};
    for (const auto conflict: spenders)
    {
        if (std::ranges::binary_search(own, conflict))
            continue;

        // A tx still spent by another confirmed tx keeps its conflict.
        auto still = false;
        if (!confirmed && !is_pool_conflicted(still, tx_link{ conflict }))
            return false;

        if (!still)
            conflicting.push_back(conflict);
    }

    {
        pool_guards guards{};
        algorithm::columns_t columns{};
        if (!get_pool_columns(columns, guards))
            return false;

        const auto beyond = [&](link_t row) NOEXCEPT
        {
            return row >= columns.cells.size();
        };

        pool_links conflicts{};
        for (const auto conflict: conflicting)
        {
            const tx_link tx{ conflict };
            const auto fk = store_.pool.first(guards.pool, tx);
            if (!fk.is_terminal() && fk.value < count && !beyond(fk.value))
                conflicts.push_back(possible_narrow_cast<link_t>(fk.value));
        }

        const auto complete = confirmed ?
            algorithm::confirm(columns, block, conflicts) :
            algorithm::unconfirm(columns, block, conflicts);

        // A component over the member limit is labeled by the columns.
        if (!complete)
            system::pool::label(columns);
    }

    return !confirmed || store_.set_pool_top(link);
    // ========================================================================
}

} // namespace database
} // namespace libbitcoin

#endif
