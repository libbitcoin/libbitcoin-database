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

/// Queries of rig tables.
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

    /// Rows, false if link is not of a row.
    bool get_rig(rig_record& out, const rig_link& link) const NOEXCEPT;
    bool get_worker(worker_record& out,
        const worker_link& link) const NOEXCEPT;
    bool get_share(share_record& out, const share_link& link) const NOEXCEPT;

    /// Cells of a rig updated in place.
    bool is_written_rig(const rig_link& link) const NOEXCEPT;
    bool is_active_rig(const rig_link& link) const NOEXCEPT;
    uint32_t get_rejected(const rig_link& link) const NOEXCEPT;

    /// Newest worker of rig and newest share of worker, terminal if none.
    worker_link to_worker(const rig_link& link) const NOEXCEPT;
    share_link to_share(const worker_link& link) const NOEXCEPT;

    /// Workers of rig, and up to limit shares of worker, newest first.
    worker_links to_workers(const rig_link& link) const NOEXCEPT;
    share_links to_shares(const worker_link& link,
        size_t limit=max_size_t) const NOEXCEPT;

    /// Active rigs at or above first, in link order.
    rig_links to_active_rigs(const rig_link& first) const NOEXCEPT;

    /// Hold rows in place for reads off the writer's thread.
    std::shared_lock<std::shared_mutex> hold() const NOEXCEPT;

    /// Async (single writer).
    /// -----------------------------------------------------------------------

    /// Append rig with its first worker and share, active.
    bool set_rig(rig_link& rig_out, worker_link& worker_out,
        share_link& share_out, const rig_record& rig,
        const worker_record& worker, const share_record& share) NOEXCEPT;

    /// Append worker with its first share, as the newest of written rig.
    bool set_worker(worker_link& worker_out, share_link& share_out,
        const rig_link& link, const worker_record& worker,
        const share_record& share) NOEXCEPT;

    /// Append share as the newest of worker.
    share_link set_share(const worker_link& link,
        const share_record& share) NOEXCEPT;

    /// Count a rejected share of rig.
    bool set_rejected(const rig_link& link) NOEXCEPT;

    /// Clear active of rig.
    bool set_inactive(const rig_link& link) NOEXCEPT;

    /// Drop the rows of inactive rigs and all but the newest limit shares,
    /// skipped if rows are held. Rig and worker links are unchanged, share
    /// links are not. False on store failure.
    bool compact(bool& compacted, size_t limit) NOEXCEPT;

protected:
    /// A cell of a row, updated in place, null if link is not of a row.
    template <typename Integer, typename Table>
    static std::atomic<Integer>* to_cell(const memory& ptr,
        const typename Table::link& link, size_t offset) NOEXCEPT;

private:
    using share_integers = std::vector<share_link::integer>;

    // The link of a kept share (ascending), terminal if not kept.
    static share_link::integer to_kept(const share_integers& kept,
        share_link::integer link) NOEXCEPT;

    bool compact_shares(bool& compacted, const worker_links& workers,
        size_t limit) NOEXCEPT;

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
