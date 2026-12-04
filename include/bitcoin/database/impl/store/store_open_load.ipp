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
#ifndef LIBBITCOIN_DATABASE_STORE_OPEN_LOAD_IPP
#define LIBBITCOIN_DATABASE_STORE_OPEN_LOAD_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// protected
TEMPLATE
code CLASS::open_load(const event_handler& handler) NOEXCEPT
{
    code ec{ error::success };
    const auto open = [&handler](code& ec, auto& file, table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::open_file, table);
            ec = file.open();
        }
    };

    const auto load = [&handler](code& ec, auto& file, table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::load_file, table);
            ec = file.load();
        }
    };

    // The schema is verified before any other file is opened.
    open(ec, envelope_head_, table_t::envelope_head);
    load(ec, envelope_head_, table_t::envelope_head);
    if (!ec)
        ec = load_schema();

    // A mismatched store is not left open.
    if (ec == error::schema_version)
    {
        handler(event_t::unload_file, table_t::envelope_head);
        /* code */ envelope_head_.unload();
        handler(event_t::close_file, table_t::envelope_head);
        /* code */ envelope_head_.close();
        return ec;
    }

    open(ec, header_head_, table_t::header_head);
    open(ec, header_body_, table_t::header_body);
    open(ec, input_head_, table_t::input_head);
    open(ec, input_body_, table_t::input_body);
    open(ec, output_head_, table_t::output_head);
    open(ec, output_body_, table_t::output_body);
    open(ec, ins_head_, table_t::ins_head);
    open(ec, ins_body_, table_t::ins_body);
    open(ec, outs_head_, table_t::outs_head);
    open(ec, *outs_body_, table_t::outs_body);
    open(ec, tx_head_, table_t::tx_head);
    open(ec, tx_body_, table_t::tx_body);
    open(ec, txs_head_, table_t::txs_head);
    open(ec, txs_body_, table_t::txs_body);

    open(ec, candidate_head_, table_t::candidate_head);
    open(ec, confirmed_head_, table_t::confirmed_head);
    open(ec, strong_head_, table_t::strong_head);
    open(ec, scan_head_, table_t::scan_head);
    open(ec, scan_body_, table_t::scan_body);
    open(ec, scan_prefix_head_, table_t::scan_prefix_head);
    open(ec, scan_prefix_body_, table_t::scan_prefix_body);

    open(ec, ecdsa0_head_, table_t::ecdsa0_head);
    open(ec, ecdsa0_body_, table_t::ecdsa0_body);
    open(ec, ecdsa1_head_, table_t::ecdsa1_head);
    open(ec, ecdsa1_body_, table_t::ecdsa1_body);
    open(ec, schnorr0_head_, table_t::schnorr0_head);
    open(ec, schnorr0_body_, table_t::schnorr0_body);
    open(ec, schnorr1_head_, table_t::schnorr1_head);
    open(ec, schnorr1_body_, table_t::schnorr1_body);
    open(ec, silent0_head_, table_t::silent0_head);
    open(ec, silent0_body_, table_t::silent0_body);
    open(ec, silent1_head_, table_t::silent1_head);
    open(ec, silent1_body_, table_t::silent1_body);
    open(ec, silent0_prefix_head_, table_t::silent0_prefix_head);
    open(ec, silent0_prefix_body_, table_t::silent0_prefix_body);
    open(ec, silent1_prefix_head_, table_t::silent1_prefix_head);
    open(ec, silent1_prefix_body_, table_t::silent1_prefix_body);
    open(ec, duplicate_head_, table_t::duplicate_head);
    open(ec, duplicate_body_, table_t::duplicate_body);
    open(ec, prevalid0_head_, table_t::prevalid0_head);
    open(ec, prevalid0_body_, table_t::prevalid0_body);
    open(ec, prevalid1_head_, table_t::prevalid1_head);
    open(ec, prevalid1_body_, table_t::prevalid1_body);
    open(ec, presilent0_head_, table_t::presilent0_head);
    open(ec, presilent0_body_, table_t::presilent0_body);
    open(ec, presilent1_head_, table_t::presilent1_head);
    open(ec, presilent1_body_, table_t::presilent1_body);
    open(ec, prevout_head_, table_t::prevout_head);
    open(ec, prevout_body_, table_t::prevout_body);
    open(ec, state_head_, table_t::state_head);
    open(ec, pool_head_, table_t::pool_head);
    open(ec, pool_body_, table_t::pool_body);
    open(ec, spends_head_, table_t::spends_head);
    open(ec, pool_index_head_, table_t::pool_index_head);
    open(ec, spends_index_head_, table_t::spends_index_head);
    open(ec, spends_body_, table_t::spends_body);
    open(ec, wtxid_head_, table_t::wtxid_head);
    open(ec, wtxid_body_, table_t::wtxid_body);
    open(ec, rig_head_, table_t::rig_head);
    open(ec, rig_body_, table_t::rig_body);
    open(ec, worker_head_, table_t::worker_head);
    open(ec, worker_body_, table_t::worker_body);
    open(ec, share_head_, table_t::share_head);
    open(ec, share_body_, table_t::share_body);

    open(ec, filter_bk_head_, table_t::filter_bk_head);
    open(ec, filter_bk_body_, table_t::filter_bk_body);
    open(ec, filter_tx_head_, table_t::filter_tx_head);
    open(ec, filter_tx_body_, table_t::filter_tx_body);

    load(ec, header_head_, table_t::header_head);
    load(ec, header_body_, table_t::header_body);
    load(ec, input_head_, table_t::input_head);
    load(ec, input_body_, table_t::input_body);
    load(ec, output_head_, table_t::output_head);
    load(ec, output_body_, table_t::output_body);
    load(ec, ins_head_, table_t::ins_head);
    load(ec, ins_body_, table_t::ins_body);
    load(ec, outs_head_, table_t::outs_head);
    load(ec, *outs_body_, table_t::outs_body);
    load(ec, tx_head_, table_t::tx_head);
    load(ec, tx_body_, table_t::tx_body);
    load(ec, txs_head_, table_t::txs_head);
    load(ec, txs_body_, table_t::txs_body);

    load(ec, candidate_head_, table_t::candidate_head);
    load(ec, confirmed_head_, table_t::confirmed_head);
    load(ec, strong_head_, table_t::strong_head);
    load(ec, scan_head_, table_t::scan_head);
    load(ec, scan_body_, table_t::scan_body);
    load(ec, scan_prefix_head_, table_t::scan_prefix_head);
    load(ec, scan_prefix_body_, table_t::scan_prefix_body);

    load(ec, ecdsa0_head_, table_t::ecdsa0_head);
    load(ec, ecdsa0_body_, table_t::ecdsa0_body);
    load(ec, ecdsa1_head_, table_t::ecdsa1_head);
    load(ec, ecdsa1_body_, table_t::ecdsa1_body);
    load(ec, schnorr0_head_, table_t::schnorr0_head);
    load(ec, schnorr0_body_, table_t::schnorr0_body);
    load(ec, schnorr1_head_, table_t::schnorr1_head);
    load(ec, schnorr1_body_, table_t::schnorr1_body);
    load(ec, silent0_head_, table_t::silent0_head);
    load(ec, silent0_body_, table_t::silent0_body);
    load(ec, silent1_head_, table_t::silent1_head);
    load(ec, silent1_body_, table_t::silent1_body);
    load(ec, silent0_prefix_head_, table_t::silent0_prefix_head);
    load(ec, silent0_prefix_body_, table_t::silent0_prefix_body);
    load(ec, silent1_prefix_head_, table_t::silent1_prefix_head);
    load(ec, silent1_prefix_body_, table_t::silent1_prefix_body);
    load(ec, duplicate_head_, table_t::duplicate_head);
    load(ec, duplicate_body_, table_t::duplicate_body);
    load(ec, prevalid0_head_, table_t::prevalid0_head);
    load(ec, prevalid0_body_, table_t::prevalid0_body);
    load(ec, prevalid1_head_, table_t::prevalid1_head);
    load(ec, prevalid1_body_, table_t::prevalid1_body);
    load(ec, presilent0_head_, table_t::presilent0_head);
    load(ec, presilent0_body_, table_t::presilent0_body);
    load(ec, presilent1_head_, table_t::presilent1_head);
    load(ec, presilent1_body_, table_t::presilent1_body);
    load(ec, prevout_head_, table_t::prevout_head);
    load(ec, prevout_body_, table_t::prevout_body);
    load(ec, state_head_, table_t::state_head);
    load(ec, pool_head_, table_t::pool_head);
    load(ec, pool_body_, table_t::pool_body);
    load(ec, spends_head_, table_t::spends_head);
    load(ec, pool_index_head_, table_t::pool_index_head);
    load(ec, spends_index_head_, table_t::spends_index_head);
    load(ec, spends_body_, table_t::spends_body);
    load(ec, wtxid_head_, table_t::wtxid_head);
    load(ec, wtxid_body_, table_t::wtxid_body);
    load(ec, rig_head_, table_t::rig_head);
    load(ec, rig_body_, table_t::rig_body);
    load(ec, worker_head_, table_t::worker_head);
    load(ec, worker_body_, table_t::worker_body);
    load(ec, share_head_, table_t::share_head);
    load(ec, share_body_, table_t::share_body);

    load(ec, filter_bk_head_, table_t::filter_bk_head);
    load(ec, filter_bk_body_, table_t::filter_bk_body);
    load(ec, filter_tx_head_, table_t::filter_tx_head);
    load(ec, filter_tx_body_, table_t::filter_tx_body);

    // create, open, and restore each invoke open_load.
    const auto dirty = header_body_.size() > schema::header::minrow;
    dirty_.store(dirty, std::memory_order_relaxed);
    return ec;
}

} // namespace database
} // namespace libbitcoin

#endif
