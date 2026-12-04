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
#ifndef LIBBITCOIN_DATABASE_STORE_UNLOAD_CLOSE_IPP
#define LIBBITCOIN_DATABASE_STORE_UNLOAD_CLOSE_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// protected
TEMPLATE
code CLASS::unload_close(const event_handler& handler) NOEXCEPT
{
    set_current(false);

    code ec{ error::success };
    const auto unload = [&handler](code& ec, auto& file, table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::unload_file, table);
            ec = file.unload();
        }
    };

    unload(ec, header_head_, table_t::header_head);
    unload(ec, header_body_, table_t::header_body);
    unload(ec, input_head_, table_t::input_head);
    unload(ec, input_body_, table_t::input_body);
    unload(ec, output_head_, table_t::output_head);
    unload(ec, output_body_, table_t::output_body);
    unload(ec, ins_head_, table_t::ins_head);
    unload(ec, ins_body_, table_t::ins_body);
    unload(ec, outs_head_, table_t::outs_head);
    unload(ec, *outs_body_, table_t::outs_body);
    unload(ec, tx_head_, table_t::tx_head);
    unload(ec, tx_body_, table_t::tx_body);
    unload(ec, txs_head_, table_t::txs_head);
    unload(ec, txs_body_, table_t::txs_body);

    unload(ec, candidate_head_, table_t::candidate_head);
    unload(ec, confirmed_head_, table_t::confirmed_head);
    unload(ec, strong_head_, table_t::strong_head);
    unload(ec, scan_head_, table_t::scan_head);
    unload(ec, scan_body_, table_t::scan_body);
    unload(ec, scan_prefix_head_, table_t::scan_prefix_head);
    unload(ec, scan_prefix_body_, table_t::scan_prefix_body);

    unload(ec, ecdsa0_head_, table_t::ecdsa0_head);
    unload(ec, ecdsa0_body_, table_t::ecdsa0_body);
    unload(ec, ecdsa1_head_, table_t::ecdsa1_head);
    unload(ec, ecdsa1_body_, table_t::ecdsa1_body);
    unload(ec, schnorr0_head_, table_t::schnorr0_head);
    unload(ec, schnorr0_body_, table_t::schnorr0_body);
    unload(ec, schnorr1_head_, table_t::schnorr1_head);
    unload(ec, schnorr1_body_, table_t::schnorr1_body);
    unload(ec, silent0_head_, table_t::silent0_head);
    unload(ec, silent0_body_, table_t::silent0_body);
    unload(ec, silent1_head_, table_t::silent1_head);
    unload(ec, silent1_body_, table_t::silent1_body);
    unload(ec, silent0_prefix_head_, table_t::silent0_prefix_head);
    unload(ec, silent0_prefix_body_, table_t::silent0_prefix_body);
    unload(ec, silent1_prefix_head_, table_t::silent1_prefix_head);
    unload(ec, silent1_prefix_body_, table_t::silent1_prefix_body);
    unload(ec, envelope_head_, table_t::envelope_head);
    unload(ec, duplicate_head_, table_t::duplicate_head);
    unload(ec, duplicate_body_, table_t::duplicate_body);
    unload(ec, prevalid0_head_, table_t::prevalid0_head);
    unload(ec, prevalid0_body_, table_t::prevalid0_body);
    unload(ec, prevalid1_head_, table_t::prevalid1_head);
    unload(ec, prevalid1_body_, table_t::prevalid1_body);
    unload(ec, presilent0_head_, table_t::presilent0_head);
    unload(ec, presilent0_body_, table_t::presilent0_body);
    unload(ec, presilent1_head_, table_t::presilent1_head);
    unload(ec, presilent1_body_, table_t::presilent1_body);
    unload(ec, prevout_head_, table_t::prevout_head);
    unload(ec, prevout_body_, table_t::prevout_body);
    unload(ec, state_head_, table_t::state_head);
    unload(ec, pool_head_, table_t::pool_head);
    unload(ec, pool_body_, table_t::pool_body);
    unload(ec, spends_head_, table_t::spends_head);
    unload(ec, pool_index_head_, table_t::pool_index_head);
    unload(ec, spends_index_head_, table_t::spends_index_head);
    unload(ec, spends_body_, table_t::spends_body);
    unload(ec, wtxid_head_, table_t::wtxid_head);
    unload(ec, wtxid_body_, table_t::wtxid_body);
    unload(ec, rig_head_, table_t::rig_head);
    unload(ec, rig_body_, table_t::rig_body);
    unload(ec, worker_head_, table_t::worker_head);
    unload(ec, worker_body_, table_t::worker_body);
    unload(ec, share_head_, table_t::share_head);
    unload(ec, share_body_, table_t::share_body);

    unload(ec, filter_bk_head_, table_t::filter_bk_head);
    unload(ec, filter_bk_body_, table_t::filter_bk_body);
    unload(ec, filter_tx_head_, table_t::filter_tx_head);
    unload(ec, filter_tx_body_, table_t::filter_tx_body);

    const auto close = [&handler](code& ec, auto& file, table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::close_file, table);
            ec = file.close();
        }
    };

    close(ec, header_head_, table_t::header_head);
    close(ec, header_body_, table_t::header_body);
    close(ec, input_head_, table_t::input_head);
    close(ec, input_body_, table_t::input_body);
    close(ec, output_head_, table_t::output_head);
    close(ec, output_body_, table_t::output_body);
    close(ec, ins_head_, table_t::ins_head);
    close(ec, ins_body_, table_t::ins_body);
    close(ec, outs_head_, table_t::outs_head);
    close(ec, *outs_body_, table_t::outs_body);
    close(ec, tx_head_, table_t::tx_head);
    close(ec, tx_body_, table_t::tx_body);
    close(ec, txs_head_, table_t::txs_head);
    close(ec, txs_body_, table_t::txs_body);

    close(ec, candidate_head_, table_t::candidate_head);
    close(ec, confirmed_head_, table_t::confirmed_head);
    close(ec, strong_head_, table_t::strong_head);
    close(ec, scan_head_, table_t::scan_head);
    close(ec, scan_body_, table_t::scan_body);
    close(ec, scan_prefix_head_, table_t::scan_prefix_head);
    close(ec, scan_prefix_body_, table_t::scan_prefix_body);

    close(ec, ecdsa0_head_, table_t::ecdsa0_head);
    close(ec, ecdsa0_body_, table_t::ecdsa0_body);
    close(ec, ecdsa1_head_, table_t::ecdsa1_head);
    close(ec, ecdsa1_body_, table_t::ecdsa1_body);
    close(ec, schnorr0_head_, table_t::schnorr0_head);
    close(ec, schnorr0_body_, table_t::schnorr0_body);
    close(ec, schnorr1_head_, table_t::schnorr1_head);
    close(ec, schnorr1_body_, table_t::schnorr1_body);
    close(ec, silent0_head_, table_t::silent0_head);
    close(ec, silent0_body_, table_t::silent0_body);
    close(ec, silent1_head_, table_t::silent1_head);
    close(ec, silent1_body_, table_t::silent1_body);
    close(ec, silent0_prefix_head_, table_t::silent0_prefix_head);
    close(ec, silent0_prefix_body_, table_t::silent0_prefix_body);
    close(ec, silent1_prefix_head_, table_t::silent1_prefix_head);
    close(ec, silent1_prefix_body_, table_t::silent1_prefix_body);
    close(ec, envelope_head_, table_t::envelope_head);
    close(ec, duplicate_head_, table_t::duplicate_head);
    close(ec, duplicate_body_, table_t::duplicate_body);
    close(ec, prevalid0_head_, table_t::prevalid0_head);
    close(ec, prevalid0_body_, table_t::prevalid0_body);
    close(ec, prevalid1_head_, table_t::prevalid1_head);
    close(ec, prevalid1_body_, table_t::prevalid1_body);
    close(ec, presilent0_head_, table_t::presilent0_head);
    close(ec, presilent0_body_, table_t::presilent0_body);
    close(ec, presilent1_head_, table_t::presilent1_head);
    close(ec, presilent1_body_, table_t::presilent1_body);
    close(ec, prevout_head_, table_t::prevout_head);
    close(ec, prevout_body_, table_t::prevout_body);
    close(ec, state_head_, table_t::state_head);
    close(ec, pool_head_, table_t::pool_head);
    close(ec, pool_body_, table_t::pool_body);
    close(ec, spends_head_, table_t::spends_head);
    close(ec, pool_index_head_, table_t::pool_index_head);
    close(ec, spends_index_head_, table_t::spends_index_head);
    close(ec, spends_body_, table_t::spends_body);
    close(ec, wtxid_head_, table_t::wtxid_head);
    close(ec, wtxid_body_, table_t::wtxid_body);
    close(ec, rig_head_, table_t::rig_head);
    close(ec, rig_body_, table_t::rig_body);
    close(ec, worker_head_, table_t::worker_head);
    close(ec, worker_body_, table_t::worker_body);
    close(ec, share_head_, table_t::share_head);
    close(ec, share_body_, table_t::share_body);

    close(ec, filter_bk_head_, table_t::filter_bk_head);
    close(ec, filter_bk_body_, table_t::filter_bk_body);
    close(ec, filter_tx_head_, table_t::filter_tx_head);
    close(ec, filter_tx_body_, table_t::filter_tx_body);

    return ec;
}

} // namespace database
} // namespace libbitcoin

#endif
