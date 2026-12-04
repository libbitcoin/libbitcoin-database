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
#ifndef LIBBITCOIN_DATABASE_STORE_CLOSE_IPP
#define LIBBITCOIN_DATABASE_STORE_CLOSE_IPP

#include <chrono>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// public
TEMPLATE
code CLASS::close(const event_handler& handler) NOEXCEPT
{
    // Transactor may be held outside of the node, such as for backup. 
    while (!transactor_mutex_.try_lock_for(std::chrono::seconds(1)))
    {
        handler(event_t::wait_lock, table_t::store);
    }

    code ec{ error::success };
    const auto close = [&handler](code& ec, auto& logical, table_t table) NOEXCEPT
    {
        if (!ec)
        {
            handler(event_t::close_table, table);
            if (!logical.close())
                ec = error::close_table;
        }
    };

    close(ec, header, table_t::header_table);
    close(ec, input, table_t::input_table);
    close(ec, output, table_t::output_table);
    close(ec, ins, table_t::ins_table);
    close(ec, outs, table_t::outs_table);
    close(ec, tx, table_t::tx_table);
    close(ec, txs, table_t::txs_table);

    close(ec, candidate, table_t::candidate_table);
    close(ec, confirmed, table_t::confirmed_table);
    close(ec, strong, table_t::strong_table);
    close(ec, scan, table_t::scan_table);
    close(ec, scan_prefix, table_t::scan_prefix_table);

    close(ec, ecdsa0, table_t::ecdsa0_table);
    close(ec, ecdsa1, table_t::ecdsa1_table);
    close(ec, schnorr0, table_t::schnorr0_table);
    close(ec, schnorr1, table_t::schnorr1_table);
    close(ec, silent0, table_t::silent0_table);
    close(ec, silent1, table_t::silent1_table);
    close(ec, silent0_prefix, table_t::silent0_prefix_table);
    close(ec, silent1_prefix, table_t::silent1_prefix_table);
    close(ec, envelope, table_t::envelope_table);
    close(ec, duplicate, table_t::duplicate_table);
    close(ec, prevalid0, table_t::prevalid0_table);
    close(ec, prevalid1, table_t::prevalid1_table);
    close(ec, presilent0, table_t::presilent0_table);
    close(ec, presilent1, table_t::presilent1_table);
    close(ec, prevout, table_t::prevout_table);
    close(ec, state, table_t::state_table);
    close(ec, pool, table_t::pool_table);
    close(ec, spends, table_t::spends_table);
    close(ec, pool_index, table_t::pool_index_table);
    close(ec, spends_index, table_t::spends_index_table);
    close(ec, wtxid, table_t::wtxid_table);
    close(ec, rig, table_t::rig_table);
    close(ec, worker, table_t::worker_table);
    close(ec, share, table_t::share_table);

    close(ec, filter_bk, table_t::filter_bk_table);
    close(ec, filter_tx, table_t::filter_tx_table);

    if (!ec) ec = unload_close(handler);

    // unlock errors override ec.
    if (!process_lock_.try_unlock())
        ec = error::process_unlock;

    // fault overrides unlock errors, leaves flush_lock and fault locks store.
    if (get_fault())
    {
        /* bool */ set_fault_lock();
        ec = error::integrity;
    }
    else if (!flush_lock_.try_unlock())
    {
        ec = error::flush_unlock;
    }

    transactor_mutex_.unlock();
    return ec;
}

} // namespace database
} // namespace libbitcoin

#endif
