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
// rig by its active cell, a worker and a share by the head of their chain.

// rigs
// ----------------------------------------------------------------------------

TEMPLATE
rig_link CLASS::set_rig(const rig_record& rig) NOEXCEPT
{
    // ========================================================================
    const auto scope = query_.get_transactor();

    auto row = rig;
    row.active = false;
    row.worker_fk = worker_link::terminal;

    rig_link link{};
    if (!store_.rig.put_link(link, row))
        return {};

    const auto ptr = store_.rig.get_memory();
    const auto active = to_cell<uint8_t, schema::rig>(ptr, link,
        table::rig::active_offset);

    if (is_null(active))
        return {};

    active->store(uint8_t{ 1 }, std::memory_order_release);
    return link;
    // ========================================================================
}

TEMPLATE
bool CLASS::set_rig(const rig_link& link, const rig_record& rig) NOEXCEPT
{
    // ========================================================================
    const auto scope = query_.get_transactor();

    const auto ptr = store_.rig.get_memory();
    const auto active = to_cell<uint8_t, schema::rig>(ptr, link,
        table::rig::active_offset);

    if (is_null(active))
        return false;

    auto row = rig;
    row.active = false;
    row.worker_fk = worker_link::terminal;

    active->store(uint8_t{}, std::memory_order_release);
    if (!store_.rig.put(ptr, link, row))
        return false;

    active->store(uint8_t{ 1 }, std::memory_order_release);
    return true;
    // ========================================================================
}

TEMPLATE
bool CLASS::set_rejected(const rig_link& link) NOEXCEPT
{
    using namespace system;

    // ========================================================================
    const auto scope = query_.get_transactor();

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
    // ========================================================================
}

TEMPLATE
bool CLASS::set_inactive(const rig_link& link) NOEXCEPT
{
    // ========================================================================
    const auto scope = query_.get_transactor();

    const auto ptr = store_.rig.get_memory();
    const auto active = to_cell<uint8_t, schema::rig>(ptr, link,
        table::rig::active_offset);

    if (is_null(active))
        return false;

    active->store(uint8_t{}, std::memory_order_release);
    return true;
    // ========================================================================
}

// workers
// ----------------------------------------------------------------------------

TEMPLATE
worker_link CLASS::set_worker(const rig_link& link,
    const worker_record& worker) NOEXCEPT
{
    using namespace system;

    // ========================================================================
    const auto scope = query_.get_transactor();

    if (link.value >= store_.rig.count().value)
        return {};

    auto row = worker;
    row.rig_fk = link.value;
    row.worker_fk = to_worker(link).value;
    row.share_fk = share_link::terminal;

    worker_link out{};
    if (!store_.worker.put_link(out, row))
        return {};

    const auto ptr = store_.rig.get_memory();
    const auto head = to_cell<worker_link::integer, schema::rig>(ptr, link,
        table::rig::worker_offset);

    if (is_null(head))
        return {};

    head->store(native_to_little_end(out.value), std::memory_order_release);
    return out;
    // ========================================================================
}

TEMPLATE
bool CLASS::set_worker(const worker_link& link, const rig_link& rig,
    const worker_record& worker) NOEXCEPT
{
    using namespace system;

    // ========================================================================
    const auto scope = query_.get_transactor();

    auto row = worker;
    row.rig_fk = rig.value;
    row.worker_fk = to_worker(rig).value;
    row.share_fk = share_link::terminal;

    const auto ptr = store_.rig.get_memory();
    const auto head = to_cell<worker_link::integer, schema::rig>(ptr, rig,
        table::rig::worker_offset);

    if (is_null(head) ||
        !store_.worker.put(store_.worker.get_memory(), link, row))
        return false;

    head->store(native_to_little_end(link.value), std::memory_order_release);
    return true;
    // ========================================================================
}

// shares
// ----------------------------------------------------------------------------

TEMPLATE
share_link CLASS::set_share(const worker_link& link,
    const share_record& share) NOEXCEPT
{
    using namespace system;

    // ========================================================================
    const auto scope = query_.get_transactor();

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
    // ========================================================================
}

} // namespace database
} // namespace libbitcoin

#endif
