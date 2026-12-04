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
#ifndef LIBBITCOIN_DATABASE_STORE_BACKUP_IPP
#define LIBBITCOIN_DATABASE_STORE_BACKUP_IPP

#include <atomic>
#include <chrono>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// public
TEMPLATE
code CLASS::backup(const event_handler& handler, bool trim) NOEXCEPT
{
    code ec{ error::success };
    const auto backup = [&handler](code& ec, auto& logical,
        table_t table, bool trim=false) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::backup_table, table);
            if (!logical.backup(trim))
                ec = error::backup_table;
        }
    };

    backup(ec, header, table_t::header_table);
    backup(ec, input, table_t::input_table);
    backup(ec, output, table_t::output_table);
    backup(ec, ins, table_t::ins_table);
    backup(ec, outs, table_t::outs_table);
    backup(ec, tx, table_t::tx_table);
    backup(ec, txs, table_t::txs_table);

    backup(ec, candidate, table_t::candidate_table);
    backup(ec, confirmed, table_t::confirmed_table);
    backup(ec, strong, table_t::strong_table);
    backup(ec, scan, table_t::scan_table);
    backup(ec, scan_prefix, table_t::scan_prefix_table);

    backup(ec, ecdsa0, table_t::ecdsa0_table);
    backup(ec, ecdsa1, table_t::ecdsa1_table);
    backup(ec, schnorr0, table_t::schnorr0_table);
    backup(ec, schnorr1, table_t::schnorr1_table);
    backup(ec, silent0, table_t::silent0_table);
    backup(ec, silent1, table_t::silent1_table);
    backup(ec, silent0_prefix, table_t::silent0_prefix_table);
    backup(ec, silent1_prefix, table_t::silent1_prefix_table);
    backup(ec, envelope, table_t::envelope_table);
    backup(ec, duplicate, table_t::duplicate_table);
    backup(ec, prevalid0, table_t::prevalid0_table, trim);
    backup(ec, prevalid1, table_t::prevalid1_table, trim);
    backup(ec, presilent0, table_t::presilent0_table, trim);
    backup(ec, presilent1, table_t::presilent1_table, trim);
    backup(ec, prevout, table_t::prevout_table, trim);
    backup(ec, state, table_t::state_table);
    backup(ec, pool, table_t::pool_table);
    backup(ec, spends, table_t::spends_table);
    backup(ec, pool_index, table_t::pool_index_table);
    backup(ec, spends_index, table_t::spends_index_table);
    backup(ec, wtxid, table_t::wtxid_table);
    backup(ec, rig, table_t::rig_table);
    backup(ec, worker, table_t::worker_table);
    backup(ec, share, table_t::share_table);

    backup(ec, filter_bk, table_t::filter_bk_table);
    backup(ec, filter_tx, table_t::filter_tx_table);

    if (ec) return ec;

    const auto primary = configuration_.path / schema::dir::primary;
    const auto secondary = configuration_.path / schema::dir::secondary;
    const auto temporary = configuration_.path / schema::dir::temporary;

    handler(event_t::archive_snapshot, table_t::store);

    // Ensure existing and empty /temporary.
    if ((ec = file::clear_directory_ex(temporary))) return ec;

    // Ensure no /primary.
    if (file::is_directory(primary))
    {
        // Delete /secondary.
        if ((ec = file::clear_directory_ex(secondary))) return ec;
        if ((ec = file::remove_ex(secondary))) return ec;

        // Rename /primary to /secondary (atomic).
        if ((ec = file::rename_ex(primary, secondary))) return ec;
    }

    // Dump /heads memory maps to /temporary and flush to disk.
    ec = dump(temporary, handler);
    if (!ec) ec = file::flush_directory_ex(temporary);
    if (ec)
    {
        // Failed dump, clear temporary and rename secondary to primary.
        if (file::clear_directory(temporary) && file::remove(temporary))
            file::rename(secondary, primary);

        // Return original fault.
        return ec;
    }

    // Rename /temporary to /primary (atomic).
    if ((ec = file::rename_ex(temporary, primary))) return ec;

    // Delete rotated /secondary, superseded by new /primary. Best effort, as
    // snapshot is committed (remnant deleted by next backup or restore, and
    // unreachable while /primary exists).
    if (file::is_directory(secondary))
    {
        /* bool */ file::clear_directory(secondary);
        /* bool */ file::remove(secondary);
    }

    return ec;
}

} // namespace database
} // namespace libbitcoin

#endif
