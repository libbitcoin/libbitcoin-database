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
#ifndef LIBBITCOIN_DATABASE_QUERY_RIG_POOL_HPP
#define LIBBITCOIN_DATABASE_QUERY_RIG_POOL_HPP

#include <atomic>
#include <shared_mutex>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/types/types.hpp>

namespace libbitcoin {
namespace database {

template <typename Store>
class query;

/// Queries of rig tables. A rig and a worker are found by a key given by the
/// writer, and rows associate by key: a share to its worker and a worker to
/// its rig. Links are of rows, which compact moves.
template <typename Store>
class rig_pool
{
public:
    DELETE_COPY_MOVE_DESTRUCT(rig_pool);

    using rig_record = table::rig::record;
    using worker_record = table::worker::record;
    using share_record = table::share::record;

    rig_pool(Store& store, const query<Store>& query) NOEXCEPT;

    /// Sync (thread safe).
    /// -----------------------------------------------------------------------

    /// Hold rows in place for reads off the writer's thread.
    std::shared_lock<std::shared_mutex> hold() const NOEXCEPT;

    /// Row of key, terminal if none.
    rig_link to_rig(rig_id rid) const NOEXCEPT;
    worker_link to_worker(worker_id wid) const NOEXCEPT;

    /// Key of row, zero if link is not of a row.
    rig_id get_rig_id(const rig_link& link) const NOEXCEPT;
    worker_id get_worker_id(const worker_link& link) const NOEXCEPT;

    /// Rows, false if link is not of a row.
    bool get_rig(rig_record& out, const rig_link& link) const NOEXCEPT;
    bool get_worker(worker_record& out,
        const worker_link& link) const NOEXCEPT;
    bool get_share(share_record& out, const share_link& link) const NOEXCEPT;

    /// Cells of a rig updated in place.
    bool is_written_rig(const rig_link& link) const NOEXCEPT;
    bool is_active_rig(const rig_link& link) const NOEXCEPT;
    uint32_t get_rejected(const rig_link& link) const NOEXCEPT;

    /// Active rigs, in row order.
    rig_links to_active_rigs() const NOEXCEPT;

    /// Async (single writer).
    /// -----------------------------------------------------------------------

    /// Append rig with its first worker and share, active.
    bool set_rig(share_link& share_out, rig_id rid, worker_id wid,
        const rig_record& rig, const worker_record& worker,
        const share_record& share) NOEXCEPT;

    /// Append worker of rig with its first share.
    bool set_worker(share_link& share_out, rig_id rid, worker_id wid,
        const worker_record& worker, const share_record& share) NOEXCEPT;

    /// Append share of worker.
    share_link set_share(worker_id wid, const share_record& share) NOEXCEPT;

    /// Count a rejected share of rig.
    bool set_rejected(const rig_link& link) NOEXCEPT;

    /// Clear active of rig.
    bool set_inactive(const rig_link& link) NOEXCEPT;

    /// Drop all rows.
    bool clear() NOEXCEPT;

    /// Drop the rows of inactive rigs and all but the newest limit shares,
    /// skipped if rows are held.
    code compact(bool& compacted, size_t limit,
        const typename Store::event_handler& handler) NOEXCEPT;

protected:
    /// A cell of a row, updated in place, null if link is not of a row.
    template <typename Integer, typename Table>
    static std::atomic<Integer>* to_cell(const memory& ptr,
        const typename Table::link& link, size_t offset) NOEXCEPT;

private:
    // Shared by reads off the writer's thread, exclusive to compact.
    mutable std::shared_mutex compact_mutex_{};

    Store& store_;
    const query<Store>& query_;
};

} // namespace database
} // namespace libbitcoin

#define TEMPLATE template <typename Store>
#define CLASS rig_pool<Store>

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

#include <bitcoin/database/impl/query/rig_pool/rig_pool_reader.ipp>
#include <bitcoin/database/impl/query/rig_pool/rig_pool_writer.ipp>

BC_POP_WARNING()

#undef CLASS
#undef TEMPLATE

#endif
