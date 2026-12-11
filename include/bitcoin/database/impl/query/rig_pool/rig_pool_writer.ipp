/**
 * Copyright (c) 2011-2026 libbitcoin developers (see AUTHORS)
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
#ifndef LIBBITCOIN_DATABASE_QUERY_RIG_POOL_WRITER_IPP
#define LIBBITCOIN_DATABASE_QUERY_RIG_POOL_WRITER_IPP

#include <atomic>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// A row is written whole and then published by the cell that reaches it: a
// rig by its connected cell, a worker and a share by the head of their chain.

// rigs
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::set_rig(rig_link& rig_out, worker_link& worker_out,
    share_link& share_out, const rig_record& rig, const worker_record& worker,
    const share_record& share) NOEXCEPT
{
    using namespace system;
    BC_ASSERT(!is_zero(rig.connected));

    rig_out = store_.rig.allocate(1);
    if (rig_out.is_terminal())
        return false;

    worker_out = store_.worker.allocate(1);
    if (worker_out.is_terminal())
    {
        store_.rig.abandon(rig_out, 1);
        return false;
    }

    auto share_row = share;
    share_row.worker_fk = worker_out.value;
    share_row.share_fk = share_link::terminal;
    if (!store_.share.put_link(share_out, share_row))
    {
        store_.worker.abandon(worker_out, 1);
        store_.rig.abandon(rig_out, 1);
        return false;
    }

    auto worker_row = worker;
    worker_row.worker_fk = worker_link::terminal;
    worker_row.share_fk = share_out.value;
    worker_row.rig_fk = rig_out.value;
    if (!store_.worker.put(worker_out, worker_row))
        return false;

    auto rig_row = rig;
    rig_row.worker_fk = worker_out.value;
    rig_row.connected = 0;
    rig_row.active = true;

    const auto ptr = store_.rig.get_memory();
    const auto connected = to_cell<uint32_t, schema::rig>(ptr, rig_out,
        table::rig::connected_offset);

    if (is_null(connected) || !store_.rig.put(ptr, rig_out, rig_row))
        return false;

    connected->store(native_to_little_end(rig.connected),
        std::memory_order_release);

    return true;
}

TEMPLATE
bool CLASS::set_rejected(const rig_link& link) NOEXCEPT
{
    using namespace system;

    const auto ptr = store_.rig.get_memory();
    const auto rejected = to_cell<uint32_t, schema::rig>(ptr, link,
        table::rig::rejected_offset);

    if (is_null(rejected))
        return false;

    const auto count = native_from_little_end(
        rejected->load(std::memory_order_acquire));

    rejected->store(native_to_little_end(ceilinged_add(count, 1_u32)),
        std::memory_order_release);

    return true;
}

TEMPLATE
bool CLASS::set_inactive(const rig_link& link) NOEXCEPT
{
    const auto ptr = store_.rig.get_memory();
    const auto active = to_cell<uint8_t, schema::rig>(ptr, link,
        table::rig::active_offset);

    if (is_null(active))
        return false;

    active->store(uint8_t{}, std::memory_order_release);
    return true;
}

// workers
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::set_worker(worker_link& worker_out, share_link& share_out,
    const rig_link& link, const worker_record& worker,
    const share_record& share) NOEXCEPT
{
    using namespace system;

    if (link.value >= store_.rig.count().value)
        return false;

    worker_out = store_.worker.allocate(1);
    if (worker_out.is_terminal())
        return false;

    auto share_row = share;
    share_row.worker_fk = worker_out.value;
    share_row.share_fk = share_link::terminal;
    if (!store_.share.put_link(share_out, share_row))
    {
        store_.worker.abandon(worker_out, 1);
        return false;
    }

    auto worker_row = worker;
    worker_row.worker_fk = to_worker(link).value;
    worker_row.share_fk = share_out.value;
    worker_row.rig_fk = link.value;
    if (!store_.worker.put(worker_out, worker_row))
        return false;

    const auto ptr = store_.rig.get_memory();
    const auto head = to_cell<worker_link::integer, schema::rig>(ptr, link,
        table::rig::worker_offset);

    if (is_null(head))
        return false;

    head->store(native_to_little_end(worker_out.value),
        std::memory_order_release);

    return true;
}

// shares
// ----------------------------------------------------------------------------

TEMPLATE
share_link CLASS::set_share(const worker_link& link,
    const share_record& share) NOEXCEPT
{
    using namespace system;

    if (link.value >= store_.worker.count().value)
        return {};

    auto row = share;
    row.worker_fk = link.value;
    row.share_fk = to_share(link).value;

    share_link out{};
    if (!store_.share.put_link(out, row))
        return {};

    const auto ptr = store_.worker.get_memory();
    const auto head = to_cell<share_link::integer, schema::worker>(ptr, link,
        table::worker::share_offset);

    if (is_null(head))
        return {};

    head->store(native_to_little_end(out.value), std::memory_order_release);
    return out;
}

// compact
// ----------------------------------------------------------------------------

// private
TEMPLATE
share_link::integer CLASS::to_kept(const share_integers& kept,
    share_link::integer link) NOEXCEPT
{
    using namespace system;
    const auto it = std::lower_bound(kept.begin(), kept.end(), link);
    if (it == kept.end() || *it != link)
        return share_link::terminal;

    return possible_narrow_sign_cast<share_link::integer>(
        std::distance(kept.begin(), it));
}

// private
// Shares are in order of time, so those kept move down in their order.
TEMPLATE
bool CLASS::compact_shares(bool& compacted, const worker_links& workers,
    size_t limit) NOEXCEPT
{
    using namespace system;
    using integer = share_link::integer;

    share_record row{};
    share_integers kept{};
    const auto count = store_.share.count().value;
    for (integer link{}; link < count; ++link)
        if (get_share(row, link) && std::binary_search(workers.begin(),
            workers.end(), row.worker_fk))
            kept.push_back(link);

    if (kept.size() > limit)
        kept.erase(kept.begin(), std::prev(kept.end(), limit));

    if (kept.size() == count)
        return true;

    {
        const auto ptr = store_.share.get_memory();
        for (size_t position{}; position < kept.size(); ++position)
        {
            if (!get_share(row, kept.at(position)))
                return false;

            row.share_fk = to_kept(kept, row.share_fk);
            if (!store_.share.put(ptr, possible_narrow_cast<integer>(position),
                row))
                return false;
        }
    }

    {
        const auto ptr = store_.worker.get_memory();
        for (const auto worker: workers)
        {
            const auto head = to_cell<integer, schema::worker>(ptr, worker,
                table::worker::share_offset);

            if (is_null(head))
                return false;

            head->store(native_to_little_end(to_kept(kept,
                native_from_little_end(head->load(
                    std::memory_order_acquire)))), std::memory_order_release);
        }
    }

    compacted = true;
    return store_.share.truncate(possible_narrow_cast<integer>(kept.size()));
}

TEMPLATE
bool CLASS::compact(bool& compacted, size_t limit) NOEXCEPT
{
    compacted = false;
    std::unique_lock lock{ compact_mutex_, std::try_to_lock };
    if (!lock)
        return true;

    const auto rigs = to_active_rigs(0);
    if (rigs.empty())
    {
        compacted = !is_zero(store_.rig.count().value);
        return store_.share.truncate(0) && store_.worker.truncate(0) &&
            store_.rig.truncate(0);
    }

    worker_links workers{};
    for (const auto rig: rigs)
        for (const auto worker: to_workers(rig))
            workers.push_back(worker);

    std::sort(workers.begin(), workers.end());
    if (!compact_shares(compacted, workers, limit))
        return false;

    // Rows of inactive rigs above those of all active rigs.
    const auto rig_count = add1(rigs.back());
    const auto worker_count = add1(workers.back());
    compacted |= rig_count < store_.rig.count().value;
    return store_.worker.truncate(worker_count) &&
        store_.rig.truncate(rig_count);
}

} // namespace database
} // namespace libbitcoin

#endif
