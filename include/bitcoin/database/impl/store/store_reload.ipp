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
#ifndef LIBBITCOIN_DATABASE_STORE_RELOAD_IPP
#define LIBBITCOIN_DATABASE_STORE_RELOAD_IPP

#include <chrono>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// public
TEMPLATE
code CLASS::reload(const event_handler& handler) NOEXCEPT
{
    while (!transactor_mutex_.try_lock_for(std::chrono::seconds(1)))
    {
        handler(event_t::wait_lock, table_t::store);
    }

    code ec{ error::success };
    const auto reload = [&handler, this](code& ec, auto& file,
        table_t table) NOEXCEPT
    {
        if (!ec)
        {
            if (to_bool(file.get_space()))
            {
                handler(event_t::load_file, table);
                this->dirty_.store(true, std::memory_order_relaxed);
            }

            // Reload all storages, as staged instances must discard extents
            // orphaned by abandoned writes (which may span into tables that did
            // not themselves fault). Returns any storage fault as failure.
            ec = file.reload();
        }
    };

    reload(ec, header_head_, table_t::header_head);
    reload(ec, header_body_, table_t::header_body);
    reload(ec, input_head_, table_t::input_head);
    reload(ec, input_body_, table_t::input_body);
    reload(ec, output_head_, table_t::output_head);
    reload(ec, output_body_, table_t::output_body);
    reload(ec, ins_head_, table_t::ins_head);
    reload(ec, ins_body_, table_t::ins_body);
    reload(ec, outs_head_, table_t::outs_head);
    reload(ec, *outs_body_, table_t::outs_body);
    reload(ec, tx_head_, table_t::tx_head);
    reload(ec, tx_body_, table_t::tx_body);
    reload(ec, txs_head_, table_t::txs_head);
    reload(ec, txs_body_, table_t::txs_body);

    reload(ec, candidate_head_, table_t::candidate_head);
    reload(ec, confirmed_head_, table_t::confirmed_head);
    reload(ec, strong_head_, table_t::strong_head);
    reload(ec, scan_head_, table_t::scan_head);
    reload(ec, scan_body_, table_t::scan_body);
    reload(ec, scan_prefix_head_, table_t::scan_prefix_head);
    reload(ec, scan_prefix_body_, table_t::scan_prefix_body);

    reload(ec, ecdsa0_head_, table_t::ecdsa0_head);
    reload(ec, ecdsa0_body_, table_t::ecdsa0_body);
    reload(ec, ecdsa1_head_, table_t::ecdsa1_head);
    reload(ec, ecdsa1_body_, table_t::ecdsa1_body);
    reload(ec, schnorr0_head_, table_t::schnorr0_head);
    reload(ec, schnorr0_body_, table_t::schnorr0_body);
    reload(ec, schnorr1_head_, table_t::schnorr1_head);
    reload(ec, schnorr1_body_, table_t::schnorr1_body);
    reload(ec, silent0_head_, table_t::silent0_head);
    reload(ec, silent0_body_, table_t::silent0_body);
    reload(ec, silent1_head_, table_t::silent1_head);
    reload(ec, silent1_body_, table_t::silent1_body);
    reload(ec, silent0_prefix_head_, table_t::silent0_prefix_head);
    reload(ec, silent0_prefix_body_, table_t::silent0_prefix_body);
    reload(ec, silent1_prefix_head_, table_t::silent1_prefix_head);
    reload(ec, silent1_prefix_body_, table_t::silent1_prefix_body);
    reload(ec, envelope_head_, table_t::envelope_head);
    reload(ec, duplicate_head_, table_t::duplicate_head);
    reload(ec, duplicate_body_, table_t::duplicate_body);
    reload(ec, prevalid0_head_, table_t::prevalid0_head);
    reload(ec, prevalid0_body_, table_t::prevalid0_body);
    reload(ec, prevalid1_head_, table_t::prevalid1_head);
    reload(ec, prevalid1_body_, table_t::prevalid1_body);
    reload(ec, presilent0_head_, table_t::presilent0_head);
    reload(ec, presilent0_body_, table_t::presilent0_body);
    reload(ec, presilent1_head_, table_t::presilent1_head);
    reload(ec, presilent1_body_, table_t::presilent1_body);
    reload(ec, prevout_head_, table_t::prevout_head);
    reload(ec, prevout_body_, table_t::prevout_body);
    reload(ec, state_head_, table_t::state_head);
    reload(ec, pool_head_, table_t::pool_head);
    reload(ec, pool_body_, table_t::pool_body);
    reload(ec, spends_head_, table_t::spends_head);
    reload(ec, pool_index_head_, table_t::pool_index_head);
    reload(ec, spends_index_head_, table_t::spends_index_head);
    reload(ec, spends_body_, table_t::spends_body);
    reload(ec, wtxid_head_, table_t::wtxid_head);
    reload(ec, wtxid_body_, table_t::wtxid_body);
    reload(ec, rig_head_, table_t::rig_head);
    reload(ec, rig_body_, table_t::rig_body);
    reload(ec, worker_head_, table_t::worker_head);
    reload(ec, worker_body_, table_t::worker_body);
    reload(ec, share_head_, table_t::share_head);
    reload(ec, share_body_, table_t::share_body);

    reload(ec, filter_bk_head_, table_t::filter_bk_head);
    reload(ec, filter_bk_body_, table_t::filter_bk_body);
    reload(ec, filter_tx_head_, table_t::filter_tx_head);
    reload(ec, filter_tx_body_, table_t::filter_tx_body);

    transactor_mutex_.unlock();
    return ec;
}

} // namespace database
} // namespace libbitcoin

#endif
