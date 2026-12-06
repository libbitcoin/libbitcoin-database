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
#ifndef LIBBITCOIN_DATABASE_QUERY_TX_POOL_WRITER_IPP
#define LIBBITCOIN_DATABASE_QUERY_TX_POOL_WRITER_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

TEMPLATE
bool CLASS::set_pooled(const tx_link& link, const transaction& tx,
    const chain_context& ctx, uint32_t time) NOEXCEPT
{
    return set_pooled(link, tx, context::from(ctx), time);
}

TEMPLATE
bool CLASS::set_pooled(const tx_link& link, const transaction& tx,
    const context& ctx, uint32_t time) NOEXCEPT
{
    size_t repooled{};
    return set_pooled(repooled, link, tx, ctx, time);
}

// Pooled spender of tx (pooled while tx was confirmed) holds lower row, so it
// and its pooled descendants are purged and pooled after tx.
TEMPLATE
bool CLASS::set_pooled(size_t& repooled, const tx_link& link,
    const transaction& tx, const context& ctx, uint32_t time) NOEXCEPT
{
    using namespace system::chain;
    const auto bip16 = ctx.is_enabled(flags::bip16_rule);
    const auto bip141 = ctx.is_enabled(flags::bip141_rule);
    const auto sigops = tx.signature_operations(bip16, bip141);
    return set_pooled(repooled, link, tx, ctx, time, sigops, true);
}

TEMPLATE
bool CLASS::set_pooled(size_t& repooled, const tx_link& link,
    const transaction& tx, const context& ctx, uint32_t time, size_t sigops,
    bool archived) NOEXCEPT
{
    repooled = zero;
    if (!store_.pool.enabled())
        return true;

    // ========================================================================
    const auto scope = query_.get_transactor();

    if (!set_pool_row(link, tx, ctx, time, sigops))
        return false;

    tx_links purged{};
    if (archived && (!set_pool_purged(purged, { link.value }, false) ||
        !set_pool_repooled(purged, {})))
        return false;

    repooled = purged.size();
    return true;
    // ========================================================================
}

// protected
TEMPLATE
bool CLASS::set_pool_row(const tx_link& link, const transaction& tx,
    const context& ctx, uint32_t time, size_t sigops) NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    constexpr auto none = algorithm::none;
    const auto& ins = *tx.inputs_ptr();
    const auto inputs = ins.size();
    auto conflicted = false;
    tx_links prevouts(inputs);
    spends_links mates(inputs, none);
    pool_links parents(inputs, none);

    for (size_t at{}; at < inputs; ++at)
    {
        const auto& in = *ins.at(at);
        const auto& point = in.point();
        tx_link parent{ in.metadata.parent_tx };
        auto coinbase = in.metadata.coinbase;

        // Prevouts populated from the tx's own package are not yet linked.
        if (in.metadata.parent_tx == max_uint32)
        {
            if ((parent = query_.to_tx(point.hash())).is_terminal())
                return false;

            coinbase = query_.is_coinbase(parent);
        }

        prevouts.at(at) = table::prevout::merge(coinbase, parent);
        const auto fk = store_.pool.first(parent);
        if (!fk.is_terminal())
            parents.at(at) = possible_narrow_cast<link_t>(fk.value);

        bool conflict{};
        auto& mate = mates.at(at);
        point_spenders spenders{};
        get_point_spenders(spenders, conflict, point, link, true);
        if (!get_pooled_spender(mate, store_.pool.get_memory(), spenders))
            return false;

        conflicted |= conflict;
    }

    using lane_t = schema::pool::witness_lane;
    const auto hash = tx.get_hash(true);
    const auto words = from_little_endians(array_cast<lane_t>(hash));

    // Disk full is reached only here, before any allocation.
    auto& vtx = store_.pool;
    using spends_int = table::spends::link::integer;
    const auto spends = possible_narrow_cast<spends_int>(inputs);
    const auto rows = add1(vtx.count().value);
    const auto end = store_.spends.count().value + spends;
    if (!store_.spends.reserve(spends) || !vtx.reserve(1) ||
        !store_.wtxid.reserve(floored_subtract(rows,
            store_.wtxid.count().value)) ||
        !store_.pool_index.reserve(floored_subtract(rows,
            store_.pool_index.count().value)) ||
        !store_.spends_index.reserve(floored_subtract(end,
            store_.spends_index.count().value)))
        return false;

    table::spends::link first{};
    const table::spends::put_refs spent{ {}, prevouts };
    if (!store_.spends.put_link(first, spent))
        return false;

    const auto fk = vtx.allocate(1);
    if (fk.is_terminal())
        return false;

    if (!store_.wtxid.put(fk, hash))
    {
        vtx.abandon(fk, 1);
        return false;
    }

    // Column puts are unguarded, the accessor guards their rows against remap.
    using word = table::pool_word;
    using scalar = table::pool_scalar;
    const table::pool_total total
    {
        {},
        tx.fee(),
        possible_narrow_cast<uint32_t>(tx.weight()),
        possible_narrow_cast<uint32_t>(sigops)
    };
    const table::pool_edge edge
    {
        {},
        first,
        possible_narrow_cast<uint32_t>(inputs)
    };

    auto guard = vtx.get_memory();
    if (!guard ||
        !vtx.id0.put(fk, word{ {}, std::get<0>(words) }) ||
        !vtx.id1.put(fk, word{ {}, std::get<1>(words) }) ||
        !vtx.id2.put(fk, word{ {}, std::get<2>(words) }) ||
        !vtx.id3.put(fk, word{ {}, std::get<3>(words) }) ||
        !vtx.totals.put(fk, total) ||
        !vtx.edges.put(fk, edge) ||
        !vtx.flags.put(fk, scalar{ {}, ctx.flags }) ||
        !vtx.heights.put(fk, scalar{ {}, ctx.height }) ||
        !vtx.medians.put(fk, scalar{ {}, ctx.mtp }))
    {
        guard.reset();
        vtx.abandon(fk, 1);
        return false;
    }

    guard.reset();

    // Commit is deferred until the columns are set.
    if (!vtx.put(fk, link, table::pool::record{ {}, time }))
    {
        vtx.abandon(fk, 1);
        return false;
    }

    const auto row = possible_narrow_cast<link_t>(fk.value);
    const auto start = possible_narrow_cast<link_t>(first.value);
    if (!set_pool_rows(row, add1(row)) ||
        !set_pool_links(start, parents, mates))
        return false;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    // Conflict with confirmed spender is absent for it, and component over
    // member limit is labeled by columns.
    if (!algorithm::admit(columns, row, conflicted))
        system::pool::label(columns);

    return true;
}

// protected
// Row purged or confirmed is passed over, with its spenders.
TEMPLATE
bool CLASS::set_pool_purged(tx_links& out, const tx_links& links,
    bool inclusive) NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using row_cell = table::pool_index::replace;
    using integer = pool_link::integer;
    auto& cells = store_.pool_index.cells;
    std::vector<std::pair<integer, tx_link>> found{};
    tx_links pending{};
    out.clear();

    const auto purge = [&](const tx_link& tx, const pool_link& row) NOEXCEPT
    {
        const auto cell = cells.at(row.value);
        const auto purged = algorithm::is_absent(cell) &&
            is_nonzero(bit_and(cell, algorithm::purged));
        if (purged || algorithm::is_boundary(cell))
            return true;

        const auto next = algorithm::raised(cell, algorithm::purged);
        if (!cells.set(row.value, row_cell{ {}, next }))
            return false;

        found.emplace_back(row.value, tx);
        pending.push_back(tx.value);
        return true;
    };

    for (const tx_link link: links)
    {
        if (!inclusive)
        {
            pending.push_back(link.value);
            continue;
        }

        const auto fk = store_.pool.first(link);
        if (fk.is_terminal() || !purge(link, fk))
            return false;
    }

    while (!pending.empty())
    {
        const tx_link parent{ pending.back() };
        pending.pop_back();
        const auto outputs = query_.to_outputs(parent).size();
        for (uint32_t index{}; index < outputs; ++index)
        {
            for (const auto& in: query_.to_spenders(parent, index))
            {
                const auto child = query_.to_input_tx(in);
                const auto fk = store_.pool.first(child);
                if (!fk.is_terminal() && !purge(child, fk))
                    return false;
            }
        }
    }

    if (found.empty())
        return true;

    std::ranges::sort(found, {}, &std::pair<integer, tx_link>::first);
    for (const auto& item: found)
        out.push_back(item.second.value);

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    system::pool::label(columns);
    return true;
}

// protected
TEMPLATE
bool CLASS::get_pool_stored(context& ctx, uint32_t& time, size_t& sigops,
    const tx_link& link) const NOEXCEPT
{
    table::pool::record record{};
    table::pool_total total{};
    table::pool_scalar flags{}, height{}, median{};
    const auto fk = store_.pool.first(link);
    if (!store_.pool.get(fk, record) ||
        !store_.pool.totals.get(fk, total) ||
        !store_.pool.flags.get(fk, flags) ||
        !store_.pool.heights.get(fk, height) ||
        !store_.pool.medians.get(fk, median))
        return false;

    ctx = { flags.value, height.value, median.value };
    time = record.time;
    sigops = total.sigops;
    return true;
}

// protected
TEMPLATE
bool CLASS::set_pool_repooled(const tx_links& purged,
    const pool_amender& amend) NOEXCEPT
{
    for (const tx_link link: purged)
    {
        context ctx{};
        uint32_t time{};
        size_t sigops{};
        if (!get_pool_stored(ctx, time, sigops, link))
            return false;

        const auto tx = query_.get_transaction(link, true);
        if (!tx || !query_.populate_with_metadata(*tx, true, true))
            return false;

        if (amend)
            amend(ctx, sigops, link);

        if (!set_pool_row(link, *tx, ctx, time, sigops))
            return false;
    }

    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
