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
#ifndef LIBBITCOIN_DATABASE_STORE_TABLES_IPP
#define LIBBITCOIN_DATABASE_STORE_TABLES_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

TEMPLATE
const CLASS::table_map CLASS::tables
{
    { table_t::store, "store" },

    // Archives.
    { table_t::header_table, "header_table" },
    { table_t::header_head, "header_head" },
    { table_t::header_body, "header_body" },
    { table_t::input_table, "input_table" },
    { table_t::input_head, "input_head" },
    { table_t::input_body, "input_body" },
    { table_t::output_table, "output_table" },
    { table_t::output_head, "output_head" },
    { table_t::output_body, "output_body" },
    { table_t::ins_table, "ins_table" },
    { table_t::ins_head, "ins_head" },
    { table_t::ins_body, "ins_body" },
    { table_t::outs_table, "outs_table" },
    { table_t::outs_head, "outs_head" },
    { table_t::outs_body, "outs_body" },
    { table_t::tx_table, "tx_table" },
    { table_t::tx_head, "tx_head" },
    { table_t::txs_table, "txs_table" },
    { table_t::tx_body, "tx_body" },
    { table_t::txs_head, "txs_head" },
    { table_t::txs_body, "txs_body" },

    // Indexes.
    { table_t::candidate_table, "candidate_table" },
    { table_t::candidate_head, "candidate_head" },
    { table_t::confirmed_table, "confirmed_table" },
    { table_t::confirmed_head, "confirmed_head" },
    { table_t::strong_table, "strong_table" },
    { table_t::strong_head, "strong_head" },
    { table_t::scan_table, "scan_table" },
    { table_t::scan_head, "scan_head" },
    { table_t::scan_body, "scan_body" },
    { table_t::scan_prefix_table, "scan_prefix_table" },
    { table_t::scan_prefix_head, "scan_prefix_head" },
    { table_t::scan_prefix_body, "scan_prefix_body" },

    // Caches.
    { table_t::ecdsa0_table, "ecdsa0_table" },
    { table_t::ecdsa0_head, "ecdsa0_head" },
    { table_t::ecdsa0_body, "ecdsa0_body" },
    { table_t::ecdsa1_table, "ecdsa1_table" },
    { table_t::ecdsa1_head, "ecdsa1_head" },
    { table_t::ecdsa1_body, "ecdsa1_body" },
    { table_t::schnorr0_table, "schnorr0_table" },
    { table_t::schnorr0_head, "schnorr0_head" },
    { table_t::schnorr0_body, "schnorr0_body" },
    { table_t::schnorr1_table, "schnorr1_table" },
    { table_t::schnorr1_head, "schnorr1_head" },
    { table_t::schnorr1_body, "schnorr1_body" },
    { table_t::silent0_table, "silent0_table" },
    { table_t::silent0_head, "silent0_head" },
    { table_t::silent0_body, "silent0_body" },
    { table_t::silent1_table, "silent1_table" },
    { table_t::silent1_head, "silent1_head" },
    { table_t::silent1_body, "silent1_body" },
    { table_t::silent0_prefix_table, "silent0_prefix_table" },
    { table_t::silent0_prefix_head, "silent0_prefix_head" },
    { table_t::silent0_prefix_body, "silent0_prefix_body" },
    { table_t::silent1_prefix_table, "silent1_prefix_table" },
    { table_t::silent1_prefix_head, "silent1_prefix_head" },
    { table_t::silent1_prefix_body, "silent1_prefix_body" },
    { table_t::envelope_table, "envelope_table" },
    { table_t::envelope_head, "envelope_head" },
    { table_t::duplicate_table, "duplicate_table" },
    { table_t::duplicate_head, "duplicate_head" },
    { table_t::duplicate_body, "duplicate_body" },
    { table_t::prevalid0_table, "prevalid0_table" },
    { table_t::prevalid0_head, "prevalid0_head" },
    { table_t::prevalid0_body, "prevalid0_body" },
    { table_t::prevalid1_table, "prevalid1_table" },
    { table_t::prevalid1_head, "prevalid1_head" },
    { table_t::prevalid1_body, "prevalid1_body" },
    { table_t::presilent0_table, "presilent0_table" },
    { table_t::presilent0_head, "presilent0_head" },
    { table_t::presilent0_body, "presilent0_body" },
    { table_t::presilent1_table, "presilent1_table" },
    { table_t::presilent1_head, "presilent1_head" },
    { table_t::presilent1_body, "presilent1_body" },
    { table_t::prevout_table, "prevout_table" },
    { table_t::prevout_head, "prevout_head" },
    { table_t::prevout_body, "prevout_body" },
    { table_t::state_table, "state_table" },
    { table_t::state_head, "state_head" },
    { table_t::pool_table, "pool_table" },
    { table_t::pool_head, "pool_head" },
    { table_t::pool_body, "pool_body" },
    { table_t::spends_table, "spends_table" },
    { table_t::spends_head, "spends_head" },
    { table_t::spends_body, "spends_body" },
    { table_t::wtxid_table, "wtxid_table" },
    { table_t::wtxid_head, "wtxid_head" },
    { table_t::wtxid_body, "wtxid_body" },
    { table_t::pool_index_table, "pool_index_table" },
    { table_t::pool_index_head, "pool_index_head" },
    { table_t::spends_index_table, "spends_index_table" },
    { table_t::spends_index_head, "spends_index_head" },
    { table_t::rig_table, "rig_table" },
    { table_t::rig_head, "rig_head" },
    { table_t::rig_body, "rig_body" },
    { table_t::worker_table, "worker_table" },
    { table_t::worker_head, "worker_head" },
    { table_t::worker_body, "worker_body" },
    { table_t::share_table, "share_table" },
    { table_t::share_head, "share_head" },
    { table_t::share_body, "share_body" },

    // Optionals.
    { table_t::filter_bk_table, "filter_bk_table" },
    { table_t::filter_bk_head, "filter_bk_head" },
    { table_t::filter_bk_body, "filter_bk_body" },
    { table_t::filter_tx_table, "filter_tx_table" },
    { table_t::filter_tx_head, "filter_tx_head" },
    { table_t::filter_tx_body, "filter_tx_body" }
};

} // namespace database
} // namespace libbitcoin

#endif
