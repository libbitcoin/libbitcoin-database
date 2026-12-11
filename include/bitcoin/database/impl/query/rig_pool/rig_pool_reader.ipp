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
#ifndef LIBBITCOIN_DATABASE_QUERY_RIG_POOL_READER_IPP
#define LIBBITCOIN_DATABASE_QUERY_RIG_POOL_READER_IPP

#include <atomic>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

TEMPLATE
CLASS::rig_pool(Store& store, const query<Store>& query) NOEXCEPT
  : store_(store), query_(query)
{
}

// protected
// Cells are little-endian and naturally aligned (rows are word multiples).
TEMPLATE
template <typename Integer, typename Table>
std::atomic<Integer>* CLASS::to_cell(const memory& ptr,
    const typename Table::link& link, size_t offset) NOEXCEPT
{
    using namespace system;
    if (!ptr || link.is_terminal())
        return nullptr;

    const size_t row = link.value;
    const auto start = ceilinged_add(ceilinged_multiply(row, Table::minrow),
        offset);
    const auto end = ceilinged_add(start, sizeof(Integer));
    if (is_greater(end, ptr.size()))
        return nullptr;

    return pointer_cast<std::atomic<Integer>>(ptr.offset(start));
}

TEMPLATE
std::shared_lock<std::shared_mutex> CLASS::hold() const NOEXCEPT
{
    return std::shared_lock{ compact_mutex_ };
}

// keys
// ----------------------------------------------------------------------------

TEMPLATE
rig_link CLASS::to_rig(rig_id rid) const NOEXCEPT
{
    return store_.rig.first(system::to_little_endian(rid));
}

TEMPLATE
worker_link CLASS::to_worker(worker_id wid) const NOEXCEPT
{
    return store_.worker.first(system::to_little_endian(wid));
}

TEMPLATE
rig_id CLASS::get_rig_id(const rig_link& link) const NOEXCEPT
{
    return system::from_little_endian<rig_id>(store_.rig.get_key(link));
}

TEMPLATE
worker_id CLASS::get_worker_id(const worker_link& link) const NOEXCEPT
{
    return system::from_little_endian<worker_id>(
        store_.worker.get_key(link));
}

// rows
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::get_rig(rig_record& out, const rig_link& link) const NOEXCEPT
{
    return store_.rig.get(link, out);
}

TEMPLATE
bool CLASS::get_worker(worker_record& out,
    const worker_link& link) const NOEXCEPT
{
    return store_.worker.get(link, out);
}

TEMPLATE
bool CLASS::get_share(share_record& out,
    const share_link& link) const NOEXCEPT
{
    return store_.share.get(link, out);
}

// cells
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::is_written_rig(const rig_link& link) const NOEXCEPT
{
    const auto ptr = store_.rig.get_memory();
    const auto cell = to_cell<uint32_t, schema::rig>(ptr, link,
        table::rig::connected_offset);

    return !is_null(cell) && !is_zero(cell->load(std::memory_order_acquire));
}

TEMPLATE
bool CLASS::is_active_rig(const rig_link& link) const NOEXCEPT
{
    const auto ptr = store_.rig.get_memory();
    const auto cell = to_cell<uint8_t, schema::rig>(ptr, link,
        table::rig::active_offset);

    return is_written_rig(link) && !is_null(cell) &&
        to_bool(cell->load(std::memory_order_acquire));
}

TEMPLATE
uint32_t CLASS::get_rejected(const rig_link& link) const NOEXCEPT
{
    using namespace system;
    const auto ptr = store_.rig.get_memory();
    const auto cell = to_cell<uint32_t, schema::rig>(ptr, link,
        table::rig::rejected_offset);

    return is_null(cell) ? uint32_t{} : native_from_little_end(
        cell->load(std::memory_order_acquire));
}

// scans
// ----------------------------------------------------------------------------

TEMPLATE
rig_links CLASS::to_active_rigs() const NOEXCEPT
{
    rig_links out{};
    const auto count = store_.rig.count().value;
    for (rig_link::integer link{}; link < count; ++link)
        if (is_active_rig(link))
            out.push_back(link);

    return out;
}

} // namespace database
} // namespace libbitcoin

#endif
