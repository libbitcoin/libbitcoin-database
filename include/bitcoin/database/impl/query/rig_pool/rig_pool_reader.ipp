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

TEMPLATE
worker_link CLASS::to_worker(const rig_link& link) const NOEXCEPT
{
    using namespace system;
    const auto ptr = store_.rig.get_memory();
    const auto cell = to_cell<worker_link::integer, schema::rig>(ptr, link,
        table::rig::worker_offset);

    return is_null(cell) ? worker_link{} : worker_link{ native_from_little_end(
        cell->load(std::memory_order_acquire)) };
}

TEMPLATE
share_link CLASS::to_share(const worker_link& link) const NOEXCEPT
{
    using namespace system;
    const auto ptr = store_.worker.get_memory();
    const auto cell = to_cell<share_link::integer, schema::worker>(ptr, link,
        table::worker::share_offset);

    return is_null(cell) ? share_link{} : share_link{ native_from_little_end(
        cell->load(std::memory_order_acquire)) };
}

// chains
// ----------------------------------------------------------------------------

TEMPLATE
worker_links CLASS::to_workers(const rig_link& link) const NOEXCEPT
{
    worker_links out{};
    worker_record worker{};
    for (auto next = to_worker(link); get_worker(worker, next);
        next = worker_link{ worker.worker_fk })
        out.push_back(next.value);

    return out;
}

TEMPLATE
share_links CLASS::to_shares(const worker_link& link,
    size_t limit) const NOEXCEPT
{
    share_links out{};
    share_record share{};
    for (auto next = to_share(link);
        out.size() < limit && get_share(share, next);
        next = share_link{ share.share_fk })
        out.push_back(next.value);

    return out;
}

TEMPLATE
rig_links CLASS::to_active_rigs(const rig_link& first) const NOEXCEPT
{
    rig_links out{};
    const auto count = store_.rig.count().value;
    for (auto link = first.value; link < count; ++link)
        if (is_active_rig(link))
            out.push_back(link);

    return out;
}

TEMPLATE
rig_links CLASS::to_unwritten_rigs() const NOEXCEPT
{
    rig_links out{};
    const auto count = store_.rig.count().value;
    for (rig_link::integer link{}; link < count; ++link)
        if (!is_written_rig(link))
            out.push_back(link);

    return out;
}

} // namespace database
} // namespace libbitcoin

#endif
