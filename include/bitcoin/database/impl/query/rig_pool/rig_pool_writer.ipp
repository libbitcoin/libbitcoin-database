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

// A rig row is written whole and then published to scans by its connected
// cell.

// rigs
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::set_rig(share_link& share_out, rig_id rid, worker_id wid,
    const rig_record& rig, const worker_record& worker,
    const share_record& share) NOEXCEPT
{
    using namespace system;
    BC_ASSERT(!is_zero(rig.connected));

    auto rig_row = rig;
    rig_row.connected = 0;
    rig_row.active = true;

    rig_link link{};
    if (!store_.rig.put_link(link, to_little_endian(rid), rig_row) ||
        !set_worker(share_out, rid, wid, worker, share))
        return false;

    const auto ptr = store_.rig.get_memory();
    const auto connected = to_cell<uint32_t, schema::rig>(ptr, link,
        table::rig::connected_offset);

    if (is_null(connected))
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
bool CLASS::set_worker(share_link& share_out, rig_id rid, worker_id wid,
    const worker_record& worker, const share_record& share) NOEXCEPT
{
    auto worker_row = worker;
    worker_row.rid = rid;
    if (!store_.worker.put(system::to_little_endian(wid), worker_row))
        return false;

    share_out = set_share(wid, share);
    return !share_out.is_terminal();
}

// shares
// ----------------------------------------------------------------------------

TEMPLATE
share_link CLASS::set_share(worker_id wid, const share_record& share) NOEXCEPT
{
    auto row = share;
    row.wid = wid;

    share_link out{};
    return store_.share.put_link(out, row) ? out : share_link{};
}

// tables
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::clear() NOEXCEPT
{
    return store_.rig.drop() && store_.worker.drop() &&
        store_.share.drop();
}

TEMPLATE
code CLASS::compact(bool& compacted, size_t limit,
    const typename Store::event_handler& handler) NOEXCEPT
{
    compacted = false;
    std::unique_lock lock{ compact_mutex_, std::try_to_lock };
    if (!lock.owns_lock())
        return error::success;

    return store_.compact_rigs(compacted, limit, handler);
}

} // namespace database
} // namespace libbitcoin

#endif
