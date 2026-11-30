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
#ifndef LIBBITCOIN_DATABASE_STORE_TRIM_IPP
#define LIBBITCOIN_DATABASE_STORE_TRIM_IPP

#include <chrono>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// public
TEMPLATE
code CLASS::trim(const event_handler& handler) NOEXCEPT
{
    // Transactor lock generally only covers writes, but here prevout reads must
    // also be guarded, as body shrinks and head is cleared.
    while (!transactor_mutex_.try_lock_for(std::chrono::seconds(1)))
    {
        handler(event_t::wait_lock, table_t::store);
    }

    code ec{ error::success };

    // Prevouts resettable if all candidates confirmed (fork is candidate top).
    if (!query<CLASS>{ *this }.is_coalesced())
    {
        ec = error::not_coalesced;
    }
    else
    {
        handler(event_t::trim_table, table_t::prevout_head);

        // nullify table head, set reference body count to zero.
        // If snapshot from this state fails previous snapshot remains valid.
        // Batch tables drop at start and under lock after verify (not here).
        if (!prevout.clear())
            ec = error::trim_table;

        // Snapshot with nullified head and zero body count.
        // 'trim' parameter signals not to reset body count.
        // Success deletes pre-trim snapshot (trim strands nothing).
        if (!ec)
            ec = snapshot(handler, true);

        // Reclaim logical extent (the snapshot remains valid on failure).
        if (!ec)
        {
            handler(event_t::trim_table, table_t::prevout_body);
            if (!prevout_body_.truncate(0))
                ec = error::trim_table;
        }

        if (!ec)
        {
            // Reclaim disk space to logical extent.
            handler(event_t::unload_file, table_t::prevout_body);
            if (!ec) ec = prevout_body_.shrink();
            handler(event_t::load_file, table_t::prevout_body);

            handler(event_t::unload_file, table_t::ecdsa0_body);
            if (!ec) ec = ecdsa0_body_.shrink();
            handler(event_t::load_file, table_t::ecdsa0_body);
            handler(event_t::unload_file, table_t::ecdsa1_body);
            if (!ec) ec = ecdsa1_body_.shrink();
            handler(event_t::load_file, table_t::ecdsa1_body);

            handler(event_t::unload_file, table_t::schnorr0_body);
            if (!ec) ec = schnorr0_body_.shrink();
            handler(event_t::load_file, table_t::schnorr0_body);
            handler(event_t::unload_file, table_t::schnorr1_body);
            if (!ec) ec = schnorr1_body_.shrink();
            handler(event_t::load_file, table_t::schnorr1_body);

            handler(event_t::unload_file, table_t::silent0_body);
            if (!ec) ec = silent0_body_.shrink();
            handler(event_t::load_file, table_t::silent0_body);
            handler(event_t::unload_file, table_t::silent1_body);
            if (!ec) ec = silent1_body_.shrink();
            handler(event_t::load_file, table_t::silent1_body);

            handler(event_t::unload_file, table_t::silent0_prefix_body);
            if (!ec) ec = silent0_prefix_body_.shrink();
            handler(event_t::load_file, table_t::silent0_prefix_body);
            handler(event_t::unload_file, table_t::silent1_prefix_body);
            if (!ec) ec = silent1_prefix_body_.shrink();
            handler(event_t::load_file, table_t::silent1_prefix_body);

            handler(event_t::unload_file, table_t::prevalid0_body);
            if (!ec) ec = prevalid0_body_.shrink();
            handler(event_t::load_file, table_t::prevalid0_body);
            handler(event_t::unload_file, table_t::prevalid1_body);
            if (!ec) ec = prevalid1_body_.shrink();
            handler(event_t::load_file, table_t::prevalid1_body);

            handler(event_t::unload_file, table_t::presilent0_body);
            if (!ec) ec = presilent0_body_.shrink();
            handler(event_t::load_file, table_t::presilent0_body);
            handler(event_t::unload_file, table_t::presilent1_body);
            if (!ec) ec = presilent1_body_.shrink();
            handler(event_t::load_file, table_t::presilent1_body);
        }
    }

    transactor_mutex_.unlock();
    return ec;
}

} // namespace database
} // namespace libbitcoin

#endif
