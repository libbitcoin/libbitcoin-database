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
#ifndef LIBBITCOIN_DATABASE_STORE_RESTORE_IPP
#define LIBBITCOIN_DATABASE_STORE_RESTORE_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// public
TEMPLATE
code CLASS::restore(const event_handler& handler) NOEXCEPT
{
    if (!transactor_mutex_.try_lock())
        return error::transactor_lock;

    if (!process_lock_.try_lock())
    {
        transactor_mutex_.unlock();
        return error::process_lock;
    }

    if (fault_lock_.is_locked())
    {
        /* bool */ process_lock_.try_unlock();
        transactor_mutex_.unlock();
        return error::fault_lock;
    }

    // Requires that the store is already flush locked (corrupted).
    if (!flush_lock_.is_locked())
    {
        /* bool */ process_lock_.try_unlock();
        transactor_mutex_.unlock();
        return error::flush_lock;
    }

    database::envelope snapshot{};
    auto ec = read_snapshot(snapshot);
    if (ec == error::missing_snapshot)
        ec = error::success;
    else if (!ec && snapshot.schema != database::envelope::compiled)
        ec = error::schema_version;

    if (ec)
    {
        if (!process_lock_.try_unlock()) ec = error::process_unlock;
        transactor_mutex_.unlock();
        return ec;
    }

    const auto heads = configuration_.path / schema::dir::heads;
    const auto primary = configuration_.path / schema::dir::primary;
    const auto secondary = configuration_.path / schema::dir::secondary;
    const auto temporary = configuration_.path / schema::dir::temporary;

    handler(event_t::recover_snapshot, table_t::store);

    // Clean up any residual /temporary.
    file::clear_directory(temporary);
    file::remove(temporary);

    if (file::is_directory(primary))
    {
        // Clear invalid /heads and clone /primary (retained) to /heads.
        // Snapshot never vacated, so no fault leaves /heads as only copy (which
        // recreation below would otherwise clear).
        ec = file::clear_directory_ex(heads);
        if (!ec) ec = file::remove_ex(heads);
        if (!ec) ec = file::copy_directory_ex(primary, heads);
        if (!ec) ec = file::discharge_directory_ex(primary);
    }
    else if (file::is_directory(secondary))
    {
        // Clone /secondary to /heads and promote it to /primary (atomic).
        ec = file::clear_directory_ex(heads);
        if (!ec) ec = file::remove_ex(heads);
        if (!ec) ec = file::copy_directory_ex(secondary, heads);
        if (!ec) ec = file::rename_ex(secondary, primary);
        if (!ec) ec = file::discharge_directory_ex(primary);
    }
    else
    {
        // A corrupted store with no snapshot is unrecoverable, so recreate.
        ec = create_load(handler);

        if (ec)
        {
            /* code */ unload_close(handler);

            // unlock errors override ec.
            // on failure flush_lock is left in place (store corrupt).
            if (!process_lock_.try_unlock()) ec = error::process_unlock;
        }

        // store is open after successful recreate but not otherwise.
        transactor_mutex_.unlock();
        return ec;
    }

    // Height index (headmap) content is captured/restored with the heads.
    const auto restore = [&handler](code& ec, auto& logical,
        table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::restore_table, table);
            if (!logical.restore())
                ec = error::restore_table;
        }
    };

    const auto dropped = [&handler](code& ec, auto& logical,
        table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::restore_table, table);
            if (!logical.drop())
                ec = error::restore_table;
        }
    };

    const auto create = [&handler](code& ec, const auto& file,
        table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::create_file, table);
            ec = file.create();
        }
    };

    const auto populate = [&handler](code& ec, auto& logical,
        table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::create_table, table);
            if (!logical.create())
                ec = error::create_table;
        }
    };

    // Pool and rig heads are not in the snapshot.
    create(ec, pool_head_, table_t::pool_head);
    create(ec, spends_head_, table_t::spends_head);
    create(ec, pool_index_head_, table_t::pool_index_head);
    create(ec, spends_index_head_, table_t::spends_index_head);
    create(ec, wtxid_head_, table_t::wtxid_head);
    create(ec, rig_head_, table_t::rig_head);
    create(ec, worker_head_, table_t::worker_head);
    create(ec, share_head_, table_t::share_head);

    if (!ec)
        ec = open_load(handler);

    // The stored envelope governs sizing, so it precedes restoration.
    if (!ec)
        ec = load_envelope();

    if (!ec)
    {
        restore(ec, header, table_t::header_table);
        restore(ec, input, table_t::input_table);
        restore(ec, output, table_t::output_table);
        restore(ec, ins, table_t::ins_table);
        restore(ec, outs, table_t::outs_table);
        restore(ec, tx, table_t::tx_table);
        restore(ec, txs, table_t::txs_table);

        restore(ec, candidate, table_t::candidate_table);
        restore(ec, confirmed, table_t::confirmed_table);
        restore(ec, strong, table_t::strong_table);
        restore(ec, scan, table_t::scan_table);
        restore(ec, scan_prefix, table_t::scan_prefix_table);

        // ecdsa, schnorr, silent, prevalid, and presilent are dropped.
        //---------------------------------------------------------------------
        // Signatures could be retained and verified, but this becomes redundant
        // work unless prevalid is retained. That would require flush of
        // batched_ at snapshot (requires handle message and send complete).
        // Would also require external transactor or terminal prefills in
        // threshold batched rows to prevent recovering unpopulated rows. Extra
        // complexity probably not worth saving batch for snap.
        //---------------------------------------------------------------------
        dropped(ec, ecdsa0, table_t::ecdsa0_table);
        dropped(ec, ecdsa1, table_t::ecdsa1_table);
        dropped(ec, schnorr0, table_t::schnorr0_table);
        dropped(ec, schnorr1, table_t::schnorr1_table);
        dropped(ec, silent0, table_t::silent0_table);
        dropped(ec, silent1, table_t::silent1_table);
        dropped(ec, silent0_prefix, table_t::silent0_prefix_table);
        dropped(ec, silent1_prefix, table_t::silent1_prefix_table);
        restore(ec, envelope, table_t::envelope_table);
        restore(ec, duplicate, table_t::duplicate_table);
        dropped(ec, prevalid0, table_t::prevalid0_table);
        dropped(ec, prevalid1, table_t::prevalid1_table);
        dropped(ec, presilent0, table_t::presilent0_table);
        dropped(ec, presilent1, table_t::presilent1_table);
        restore(ec, prevout, table_t::prevout_table);
        restore(ec, state, table_t::state_table);

        populate(ec, pool, table_t::pool_table);
        populate(ec, spends, table_t::spends_table);
        populate(ec, pool_index, table_t::pool_index_table);
        populate(ec, spends_index, table_t::spends_index_table);
        populate(ec, wtxid, table_t::wtxid_table);
        populate(ec, rig, table_t::rig_table);
        populate(ec, worker, table_t::worker_table);
        populate(ec, share, table_t::share_table);

        // Dropped pool has no top.
        if (!ec && !set_pool_top(header_link::terminal))
            ec = error::restore_table;

        restore(ec, filter_bk, table_t::filter_bk_table);
        restore(ec, filter_tx, table_t::filter_tx_table);

        if (ec)
            /* code */ unload_close(handler);
    }

    if (!ec && file::is_directory(secondary))
    {
        // Delete crash remnant /secondary, superseded by restored /primary.
        /* bool */ file::clear_directory(secondary);
        /* bool */ file::remove(secondary);
    }

    if (ec)
    {
        // unlock errors override ec.
        // on failure flush_lock is left in place (store corrupt).
        // on success process and flush locks are held until close().
        ////if (!flush_lock_.try_unlock()) ec = error::flush_unlock;
        if (!process_lock_.try_unlock()) ec = error::process_unlock;
    }

    // store is open after successful restore but not otherwise.
    transactor_mutex_.unlock();
    return ec;
}

} // namespace database
} // namespace libbitcoin

#endif
