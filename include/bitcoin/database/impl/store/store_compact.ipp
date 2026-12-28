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
#ifndef LIBBITCOIN_DATABASE_STORE_COMPACT_IPP
#define LIBBITCOIN_DATABASE_STORE_COMPACT_IPP

#include <numeric>
#include <unordered_set>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// Each kept record moves down to row of its rank, as do its
// spends, over dropped records. Staged body is not rewritable,
// so pool and spends bodies are mapped shared for move. Requires
// nothing reading pool, and failure leaves pool undefined.
TEMPLATE
code CLASS::compact(const event_handler& handler) NOEXCEPT
{
    const auto top = get_pool_top();
    if (!top.is_terminal() && top == query<CLASS>{ *this }.to_top_confirmed())
        return error::success;

    bool compacted{};
    pool_links kept{};
    return compact(compacted, kept, zero, handler);
}

TEMPLATE
code CLASS::compact(bool& compacted, pool_links& out, size_t ratio,
    const event_handler& handler) NOEXCEPT
{
    using namespace system;
    constexpr size_t percent = 100;
    compacted = false;
    out.clear();
    if (!pool.enabled() || is_zero(pool.count().value))
        return error::success;

    // Cells are of pool top, so are of archive when it is confirmed top.
    query<CLASS> writer{ *this };
    const auto top = get_pool_top();
    const auto current = !top.is_terminal() &&
        top == writer.to_top_confirmed();

    const auto count = pool.count().value;
    const auto under = [&](auto dropped) NOEXCEPT
    {
        return multiply<uint64_t>(dropped, percent) <
            multiply<uint64_t>(count, ratio);
    };

    if (current && under(unretained_cells()))
        return error::success;

    retentions keep{};
    if (!(current ? retain_cells(keep) : retain_pool(keep)))
        return error::compact_retain;

    using rows_t = table::pool::link::integer;
    using inputs_t = table::spends::link::integer;
    const auto rows = possible_narrow_cast<rows_t>(keep.size());
    const auto inputs = std::accumulate(keep.cbegin(), keep.cend(),
        inputs_t{}, [](inputs_t total, const retention& kept) NOEXCEPT
        {
            return total + kept.inputs;
        });

    if (rows == count && inputs == spends.count().value)
        return current || writer.pool.set_pool_index() ? error::success :
            error::compact_index;

    if (under(count - rows))
        return error::success;

    code ec{ error::success };
    const auto restage = [&](auto& table, table_t body, bool staged) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::unload_file, body);
            ec = table.restage(staged);
            handler(event_t::load_file, body);
        }
    };

    restage(pool, table_t::pool_body, false);
    restage(spends, table_t::spends_body, false);

    if (!ec)
    {
        handler(event_t::compact_table, table_t::pool_head);
        handler(event_t::compact_table, table_t::pool_body);
        handler(event_t::compact_table, table_t::spends_body);
        handler(event_t::compact_table, table_t::wtxid_head);
        handler(event_t::compact_table, table_t::wtxid_body);
        handler(event_t::compact_table, table_t::pool_index_head);
        handler(event_t::compact_table, table_t::spends_index_head);

        if (!pool.clear())
            ec = error::compact_clear;
        else if (!move_spends(keep))
            ec = error::compact_spends;
        else if (!move_pool(keep))
            ec = error::compact_pool;
        else if (!pool.truncate(rows) || !spends.truncate(inputs))
            ec = error::compact_truncate;
        else if (!index_pool())
            ec = error::compact_wtxid;
        else if (!writer.pool.set_pool_index())
            ec = error::compact_index;
        else if (!pool.backup() || !spends.backup() || !wtxid.backup())
            ec = error::compact_count;
    }

    // Unloading reclaims disk space to logical extent.
    restage(pool, table_t::pool_body, true);
    restage(spends, table_t::spends_body, true);

    if (!ec)
    {
        handler(event_t::unload_file, table_t::wtxid_body);
        ec = wtxid_body_.shrink();
        handler(event_t::load_file, table_t::wtxid_body);
    }

    if (!ec)
    {
        compacted = true;
        out.reserve(keep.size());
        for (const auto& kept: keep)
            out.push_back(kept.row);
    }

    return ec;
}

// protected
// Retained records in row order (record is first of its key).
TEMPLATE
bool CLASS::retain_pool(retentions& out) NOEXCEPT
{
    const auto end = pool.count().value;
    for (pool_link::integer row{}; row < end; ++row)
    {
        const tx_link tx_fk{ pool.get_key(row) };
        if (pool.first(tx_fk) != row)
            continue;

        bool keep{};
        if (!is_retained(keep, tx_fk, out))
            return false;

        if (!keep)
            continue;

        table::pool_edge edge{};
        if (!pool.edges.get(row, edge))
            return false;

        out.push_back({ row, edge.spends_fk, edge.inputs });
    }

    return true;
}

// protected
// Tx retained if its cell is not boundary nor absent for a lost cause (a
// confirmed rival or spender, or pooled again), and no pooled parent is
// dropped. A pooled parent is of a lower row, so decided before its child.
TEMPLATE
bool CLASS::retain_cells(retentions& out) NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using parents = table::spends::get_refs::parents;
    using prevout = table::prevout::slab_get;
    constexpr auto lost = bit_or(bit_or(algorithm::rivaled,
        algorithm::conflicted), algorithm::purged);

    const auto& cells = pool_index.cells;
    const auto end = pool.count().value;
    std::vector<bool> kept(end);
    for (pool_link::integer row{}; row < end; ++row)
    {
        const auto cell = cells.at(row);
        if (algorithm::is_boundary(cell) || (algorithm::is_absent(cell) &&
            is_nonzero(bit_and(cell, lost))))
            continue;

        table::pool_edge edge{};
        if (!pool.edges.get(row, edge))
            return false;

        parents spent(edge.inputs);
        table::spends::get_refs run{ {}, spent };
        if (!spends.get(edge.spends_fk, run))
            return false;

        const auto dropped = std::ranges::any_of(spent,
            [&](const auto merged) NOEXCEPT
            {
                const tx_link parent{ prevout::output_tx_fk(merged) };
                const auto fk = pool.first(parent);
                return !fk.is_terminal() && !kept.at(fk.value) &&
                    !algorithm::is_boundary(cells.at(fk.value));
            });

        if (dropped)
            continue;

        kept.at(row) = true;
        out.push_back({ row, edge.spends_fk, edge.inputs });
    }

    return true;
}

// protected
// Rows whose cells are boundary, absent for a lost cause or absent for an
// absent parent, so no fewer than rows retain_cells drops for its cells.
TEMPLATE
pool_link::integer CLASS::unretained_cells() const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    constexpr auto causes = bit_or(bit_or(bit_or(algorithm::rivaled,
        algorithm::conflicted), algorithm::purged), algorithm::ancestor);

    pool_link::integer out{};
    const auto& cells = pool_index.cells;
    const auto end = pool.count().value;
    const auto ptr = pool_index.get_memory();
    for (pool_link::integer row{}; row < end; ++row)
    {
        const auto cell = cells.at(ptr, row);
        if (algorithm::is_boundary(cell) || (algorithm::is_absent(cell) &&
            is_nonzero(bit_and(cell, causes))))
            ++out;
    }

    return out;
}

// protected
// Tx retained if not confirmed, and no confirmed tx spends a point of it or of
// its unconfirmed ancestry, which is followed through pooled ancestors only.
TEMPLATE
bool CLASS::is_retained(bool& out, const tx_link& link,
    const retentions& kept) NOEXCEPT
{
    using parents = table::spends::get_refs::parents;
    using prevout = table::prevout::slab_get;
    const query<CLASS> reader{ *this };
    std::vector<tx_link::integer> pending{ link };
    std::unordered_set<tx_link::integer> visited{ link };

    out = false;
    if (reader.is_confirmed_tx(link))
        return true;

    while (!pending.empty())
    {
        const tx_link next{ pending.back() };
        pending.pop_back();

        for (const auto& point: reader.to_points(next))
        {
            const auto prevout = reader.get_point_key(point);
            if (!reader.find_confirmed_spender(prevout).is_terminal())
                return true;
        }

        const auto fk = pool.first(next);
        if (fk.is_terminal())
            continue;

        table::pool_edge edge{};
        if (!pool.edges.get(fk, edge))
            return false;

        parents spent(edge.inputs);
        table::spends::get_refs run{ {}, spent };
        if (!spends.get(edge.spends_fk, run))
            return false;

        for (const auto merged: spent)
        {
            const tx_link parent{ prevout::output_tx_fk(merged) };
            if (reader.is_confirmed_tx(parent))
                continue;

            const auto row = pool.first(parent).value;
            if (std::ranges::binary_search(kept, row, {}, &retention::row))
                continue;

            if (visited.insert(parent).second)
                pending.push_back(parent);
        }
    }

    out = true;
    return true;
}

// protected
// Runs disjoint, so in order of their records
// each moves down over dropped records only.
TEMPLATE
bool CLASS::move_spends(retentions& keep) NOEXCEPT
{
    using parents = table::spends::get_refs::parents;
    std::vector<size_t> order(keep.size());
    std::iota(order.begin(), order.end(), zero);
    std::ranges::sort(order, [&](size_t left, size_t right) NOEXCEPT
    {
        return keep.at(left).spends_fk < keep.at(right).spends_fk;
    });

    table::spends::link::integer next{};
    for (const auto index: order)
    {
        auto& kept = keep.at(index);
        parents spent(kept.inputs);
        table::spends::get_refs run{ {}, spent };
        if (!spends.get(kept.spends_fk, run) ||
            !spends.put(next, table::spends::put_refs{ {}, spent }))
            return false;

        kept.spends_fk = next;
        next += kept.inputs;
    }

    return true;
}

// protected
// Records kept in row order, so each moves down over dropped records only, and
// is committed to cleared head at its new row.
TEMPLATE
bool CLASS::move_pool(const retentions& keep) NOEXCEPT
{
    using word = table::pool_word;
    using scalar = table::pool_scalar;
    pool_link::integer next{};
    for (const auto& kept: keep)
    {
        word id0{}, id1{}, id2{}, id3{};
        scalar flags{}, height{}, median{};
        table::pool_edge edge{};
        table::pool_total total{};
        table::pool::record record{};
        const tx_link tx_fk{ pool.get_key(kept.row) };
        if (!pool.get(kept.row, record) ||
            !pool.id0.get(kept.row, id0) || !pool.id1.get(kept.row, id1) ||
            !pool.id2.get(kept.row, id2) || !pool.id3.get(kept.row, id3) ||
            !pool.totals.get(kept.row, total) ||
            !pool.edges.get(kept.row, edge) ||
            !pool.flags.get(kept.row, flags) ||
            !pool.heights.get(kept.row, height) ||
            !pool.medians.get(kept.row, median))
            return false;

        // Column puts are unguarded, the accessor guards their rows.
        edge.spends_fk = kept.spends_fk;
        auto guard = pool.get_memory();
        if (!guard ||
            !pool.id0.put(next, id0) || !pool.id1.put(next, id1) ||
            !pool.id2.put(next, id2) || !pool.id3.put(next, id3) ||
            !pool.totals.put(next, total) || !pool.edges.put(next, edge) ||
            !pool.flags.put(next, flags) || !pool.heights.put(next, height) ||
            !pool.medians.put(next, median))
            return false;

        guard.reset();

        if (!pool.put(next, tx_fk, record))
            return false;

        ++next;
    }

    return true;
}

// protected
// Wtxid record is that of its pool row,
// so index is rebuilt from witness hash of each row.
TEMPLATE
bool CLASS::index_pool() NOEXCEPT
{
    using namespace system;
    using word = table::pool_word;
    using lane_t = schema::pool::witness_lane;
    using lanes_t = std::array<lane_t, schema::pool::witness_lanes>;
    if (!wtxid.drop())
        return false;

    const auto end = pool.count().value;
    for (pool_link::integer row{}; row < end; ++row)
    {
        word id0{}, id1{}, id2{}, id3{};
        if (!pool.id0.get(row, id0) || !pool.id1.get(row, id1) ||
            !pool.id2.get(row, id2) || !pool.id3.get(row, id3))
            return false;

        const auto words = to_little_endians(lanes_t
        {
            id0.word, id1.word, id2.word, id3.word
        });

        if (!wtxid.put(row, array_cast<uint8_t>(words)))
            return false;
    }

    return true;
}

// A rig is kept if active, a worker if of a kept rig, and a share if of a kept
// worker and among the newest limit of these. Rows kept move down in row order
// over rows dropped, each rig and worker committed to its cleared head under
// its key. Staged body is not rewritable, so share body is mapped shared for
// move. Requires nothing reading the tables, and failure leaves them undefined.
TEMPLATE
code CLASS::compact_rigs(bool& compacted, size_t limit,
    const event_handler& handler) NOEXCEPT
{
    using namespace system;
    using rig_t = table::rig::link::integer;
    using worker_t = table::worker::link::integer;
    using share_t = table::share::link::integer;
    compacted = false;

    rig_links rigs{};
    worker_links workers{};
    share_links shares{};
    std::unordered_set<rig_id> rids{};
    std::unordered_set<worker_id> wids{};

    const auto rig_end = rig.count().value;
    for (rig_t row{}; row < rig_end; ++row)
    {
        table::rig::record record{};
        if (!rig.get(row, record))
            return error::compact_retain;

        if (!record.active || is_zero(record.connected))
            continue;

        rigs.push_back(row);
        rids.insert(from_little_endian<rig_id>(rig.get_key(row)));
    }

    const auto worker_end = worker.count().value;
    for (worker_t row{}; row < worker_end; ++row)
    {
        table::worker::record record{};
        if (!worker.get(row, record))
            return error::compact_retain;

        if (!rids.contains(record.rid))
            continue;

        workers.push_back(row);
        wids.insert(from_little_endian<worker_id>(worker.get_key(row)));
    }

    const auto share_end = share.count().value;
    for (share_t row{}; row < share_end; ++row)
    {
        table::share::record record{};
        if (!share.get(row, record))
            return error::compact_retain;

        if (wids.contains(record.wid))
            shares.push_back(row);
    }

    if (shares.size() > limit)
        shares.erase(shares.begin(), std::prev(shares.end(), limit));

    if (rigs.size() == rig_end && workers.size() == worker_end &&
        shares.size() == share_end)
        return error::success;

    handler(event_t::unload_file, table_t::share_body);
    auto ec = share.restage(false);
    handler(event_t::load_file, table_t::share_body);

    if (!ec)
    {
        handler(event_t::compact_table, table_t::rig_head);
        handler(event_t::compact_table, table_t::rig_body);
        handler(event_t::compact_table, table_t::worker_head);
        handler(event_t::compact_table, table_t::worker_body);
        handler(event_t::compact_table, table_t::share_body);

        const auto rig_count = possible_narrow_cast<rig_t>(rigs.size());
        const auto worker_count = possible_narrow_cast<worker_t>(
            workers.size());
        const auto share_count = possible_narrow_cast<share_t>(shares.size());

        if (!rig.clear() || !worker.clear())
            ec = error::compact_clear;
        else if (!move_rigs(rigs) || !move_workers(workers) ||
            !move_shares(shares))
            ec = error::compact_rig;
        else if (!rig.truncate(rig_count) || !worker.truncate(worker_count) ||
            !share.truncate(share_count))
            ec = error::compact_truncate;
        else if (!rig.backup() || !worker.backup() || !share.backup())
            ec = error::compact_count;
    }

    // Unloading reclaims disk space to logical extent.
    handler(event_t::unload_file, table_t::share_body);
    if (const auto restaged = share.restage(true); !ec) ec = restaged;
    handler(event_t::load_file, table_t::share_body);

    compacted = !ec;
    return ec;
}

// protected
TEMPLATE
bool CLASS::move_rigs(const rig_links& rows) NOEXCEPT
{
    table::rig::link::integer next{};
    for (const auto row: rows)
    {
        table::rig::record record{};
        const auto key = rig.get_key(row);
        if (!rig.get(row, record) || !rig.put(next++, key, record))
            return false;
    }

    return true;
}

// protected
TEMPLATE
bool CLASS::move_workers(const worker_links& rows) NOEXCEPT
{
    table::worker::link::integer next{};
    for (const auto row: rows)
    {
        table::worker::record record{};
        const auto key = worker.get_key(row);
        if (!worker.get(row, record) || !worker.put(next++, key, record))
            return false;
    }

    return true;
}

// protected
TEMPLATE
bool CLASS::move_shares(const share_links& rows) NOEXCEPT
{
    table::share::link::integer next{};
    const auto ptr = share.get_memory();
    for (const auto row: rows)
    {
        table::share::record record{};
        if (!share.get(row, record) || !share.put(ptr, next++, record))
            return false;
    }

    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
