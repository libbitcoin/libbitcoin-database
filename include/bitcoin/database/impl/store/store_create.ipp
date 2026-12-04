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
#ifndef LIBBITCOIN_DATABASE_STORE_CREATE_IPP
#define LIBBITCOIN_DATABASE_STORE_CREATE_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// public
TEMPLATE
code CLASS::create(const event_handler& handler) NOEXCEPT
{
    if (!transactor_mutex_.try_lock())
        return error::transactor_lock;

    if (!process_lock_.try_lock())
    {
        transactor_mutex_.unlock();
        return error::process_lock;
    }

    if (!flush_lock_.try_lock())
    {
        /* bool */ process_lock_.try_unlock();
        transactor_mutex_.unlock();
        return error::flush_lock;
    }

    auto ec = create_load(handler);

    if (ec)
    {
        /* code */ unload_close(handler);

        // unlock errors override ec.
        if (!flush_lock_.try_unlock()) ec = error::flush_unlock;
        if (!process_lock_.try_unlock()) ec = error::process_unlock;
        /* bool */ file::clear_directory(configuration_.path);
        /* bool */ file::remove(configuration_.path);
    }

    // process and flush locks remain open until close().
    transactor_mutex_.unlock();
    return ec;
}

// protected
TEMPLATE
code CLASS::create_load(const event_handler& handler) NOEXCEPT
{
    const auto create = [&handler](code& ec, const auto& file,
        table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::create_file, table);
            ec = file.create();
        }
    };

    const auto heads = configuration_.path / schema::dir::heads;
    auto ec = file::clear_directory_ex(heads);

    create(ec, header_head_, table_t::header_head);
    create(ec, header_body_, table_t::header_body);
    create(ec, input_head_, table_t::input_head);
    create(ec, input_body_, table_t::input_body);
    create(ec, output_head_, table_t::output_head);
    create(ec, output_body_, table_t::output_body);
    create(ec, ins_head_, table_t::ins_head);
    create(ec, ins_body_, table_t::ins_body);
    create(ec, outs_head_, table_t::outs_head);
    create(ec, *outs_body_, table_t::outs_body);
    create(ec, tx_head_, table_t::tx_head);
    create(ec, tx_body_, table_t::tx_body);
    create(ec, txs_head_, table_t::txs_head);
    create(ec, txs_body_, table_t::txs_body);

    create(ec, candidate_head_, table_t::candidate_head);
    create(ec, confirmed_head_, table_t::confirmed_head);
    create(ec, strong_head_, table_t::strong_head);
    create(ec, scan_head_, table_t::scan_head);
    create(ec, scan_body_, table_t::scan_body);
    create(ec, scan_prefix_head_, table_t::scan_prefix_head);
    create(ec, scan_prefix_body_, table_t::scan_prefix_body);

    create(ec, ecdsa0_head_, table_t::ecdsa0_head);
    create(ec, ecdsa0_body_, table_t::ecdsa0_body);
    create(ec, ecdsa1_head_, table_t::ecdsa1_head);
    create(ec, ecdsa1_body_, table_t::ecdsa1_body);
    create(ec, schnorr0_head_, table_t::schnorr0_head);
    create(ec, schnorr0_body_, table_t::schnorr0_body);
    create(ec, schnorr1_head_, table_t::schnorr1_head);
    create(ec, schnorr1_body_, table_t::schnorr1_body);
    create(ec, silent0_head_, table_t::silent0_head);
    create(ec, silent0_body_, table_t::silent0_body);
    create(ec, silent1_head_, table_t::silent1_head);
    create(ec, silent1_body_, table_t::silent1_body);
    create(ec, silent0_prefix_head_, table_t::silent0_prefix_head);
    create(ec, silent0_prefix_body_, table_t::silent0_prefix_body);
    create(ec, silent1_prefix_head_, table_t::silent1_prefix_head);
    create(ec, silent1_prefix_body_, table_t::silent1_prefix_body);
    create(ec, envelope_head_, table_t::envelope_head);
    create(ec, duplicate_head_, table_t::duplicate_head);
    create(ec, duplicate_body_, table_t::duplicate_body);
    create(ec, prevalid0_head_, table_t::prevalid0_head);
    create(ec, prevalid0_body_, table_t::prevalid0_body);
    create(ec, prevalid1_head_, table_t::prevalid1_head);
    create(ec, prevalid1_body_, table_t::prevalid1_body);
    create(ec, presilent0_head_, table_t::presilent0_head);
    create(ec, presilent0_body_, table_t::presilent0_body);
    create(ec, presilent1_head_, table_t::presilent1_head);
    create(ec, presilent1_body_, table_t::presilent1_body);
    create(ec, prevout_head_, table_t::prevout_head);
    create(ec, prevout_body_, table_t::prevout_body);
    create(ec, state_head_, table_t::state_head);
    create(ec, pool_head_, table_t::pool_head);
    create(ec, pool_body_, table_t::pool_body);
    create(ec, spends_head_, table_t::spends_head);
    create(ec, spends_body_, table_t::spends_body);
    create(ec, pool_index_head_, table_t::pool_index_head);
    create(ec, spends_index_head_, table_t::spends_index_head);
    create(ec, wtxid_head_, table_t::wtxid_head);
    create(ec, wtxid_body_, table_t::wtxid_body);
    create(ec, rig_head_, table_t::rig_head);
    create(ec, rig_body_, table_t::rig_body);
    create(ec, worker_head_, table_t::worker_head);
    create(ec, worker_body_, table_t::worker_body);
    create(ec, share_head_, table_t::share_head);
    create(ec, share_body_, table_t::share_body);

    create(ec, filter_bk_head_, table_t::filter_bk_head);
    create(ec, filter_bk_body_, table_t::filter_bk_body);
    create(ec, filter_tx_head_, table_t::filter_tx_head);
    create(ec, filter_tx_body_, table_t::filter_tx_body);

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

    if (!ec) ec = open_load(handler);

    // Populate /heads files and truncate body sizes to zero.
    populate(ec, header, table_t::header_table);
    populate(ec, input, table_t::input_table);
    populate(ec, output, table_t::output_table);
    populate(ec, ins, table_t::ins_table);
    populate(ec, outs, table_t::outs_table);
    populate(ec, tx, table_t::tx_table);
    populate(ec, txs, table_t::txs_table);

    populate(ec, candidate, table_t::candidate_table);
    populate(ec, confirmed, table_t::confirmed_table);
    populate(ec, strong, table_t::strong_table);
    populate(ec, scan, table_t::scan_table);
    populate(ec, scan_prefix, table_t::scan_prefix_table);

    populate(ec, ecdsa0, table_t::ecdsa0_table);
    populate(ec, ecdsa1, table_t::ecdsa1_table);
    populate(ec, schnorr0, table_t::schnorr0_table);
    populate(ec, schnorr1, table_t::schnorr1_table);
    populate(ec, silent0, table_t::silent0_table);
    populate(ec, silent1, table_t::silent1_table);
    populate(ec, silent0_prefix, table_t::silent0_prefix_table);
    populate(ec, silent1_prefix, table_t::silent1_prefix_table);
    populate(ec, envelope, table_t::envelope_table);
    populate(ec, duplicate, table_t::duplicate_table);
    populate(ec, prevalid0, table_t::prevalid0_table);
    populate(ec, prevalid1, table_t::prevalid1_table);
    populate(ec, presilent0, table_t::presilent0_table);
    populate(ec, presilent1, table_t::presilent1_table);
    populate(ec, prevout, table_t::prevout_table);
    populate(ec, state, table_t::state_table);
    populate(ec, pool, table_t::pool_table);
    populate(ec, spends, table_t::spends_table);
    populate(ec, pool_index, table_t::pool_index_table);
    populate(ec, spends_index, table_t::spends_index_table);
    populate(ec, wtxid, table_t::wtxid_table);
    populate(ec, rig, table_t::rig_table);
    populate(ec, worker, table_t::worker_table);
    populate(ec, share, table_t::share_table);

    populate(ec, filter_bk, table_t::filter_bk_table);
    populate(ec, filter_tx, table_t::filter_tx_table);

    // The envelope is written once the tables it governs are created.
    store_envelope(ec);
    return ec;
}

} // namespace database
} // namespace libbitcoin

#endif
