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
#include <bitcoin/database/error.hpp>

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {
namespace error {

DEFINE_ERROR_T_MESSAGE_MAP(error)
{
    // general
    { success, "success" },

    // integrity (internal fault)
    { integrity, "store corrupted" },
    { integrity_spendable, "store corrupted, unspendable" },
    { integrity_get_prevouts, "store corrupted, get_prevouts" },
    { integrity_block_confirmable1, "store corrupted, block_confirmable1" },
    { integrity_block_confirmable2, "store corrupted, block_confirmable2" },

    // memory map
    { create_open, "creating open file" },
    { open_open, "opening open file" },
    { size_failure, "filure obtaining file size" },
    { close_loaded, "closing loaded file" },
    { load_loaded, "loading loaded file" },
    { load_locked, "loading locked file" },
    { load_failure, "file failed to load, disk may be full" },
    { reload_unloaded, "reloading unloaded file" },
    { flush_unloaded, "flushing unloaded file" },
    { flush_failure, "file failed to flush" },
    { unload_locked, "unloading locked file" },
    { unload_failure, "file failed to unload" },
    { shrink_unloaded, "shrinking unloaded file" },
    { shrink_unload_failure, "shrink failed to unload file" },
    { shrink_load_failure, "shrink failed to load file" },
    { shrink_locked, "shrinking locked file" },

    // mmap
    { disk_full, "disk full" },
    { mmap_failure, "mmap failure" },
    { mremap_failure, "mremap failure" },
    { munmap_failure, "munmap failure" },
    { madvise_failure, "madvise failure" },
    { sysconf_failure, "sysconf failure" },
    { ftruncate_failure, "ftruncate failure" },
    { fsync_failure, "fsync failure" },

    // locks
    { transactor_lock, "transactor lock failure" },
    { process_lock, "process lock failure" },
    { fault_lock, "fault lock failure" },
    { flush_lock, "flush lock failure" },
    { flush_unlock, "flush unlock failure" },
    { fault_unlock, "fault unlock failure" },
    { process_unlock, "process unlock failure" },

    // filesystem
    { missing_directory, "missing directory failure" },
    { clear_directory, "clear directory failure" },
    { rename_directory, "rename directory failure" },
    { copy_directory, "copy directory failure" },

    // store
    { not_coalesced, "not coalesced" },
    { missing_snapshot, "missing snapshot" },
    { unloaded_file, "file not loaded" },

    // tables
    { schema_version, "store schema version mismatch" },
    { create_table, "failed to create table" },
    { close_table, "failed to close table" },
    { trim_table, "failed to trim table" },
    { backup_table, "failed to backup table" },
    { restore_table, "failed to restore table" },
    { verify_table, "failed to verify table" },

    // states
    { block_unconfirmable, "block unconfirmable" },
    { unvalidated, "unvalidated" },
    { pool_limit, "pool component limit" },

    // tx archive
    { tx_empty, "tx_empty" },
    { tx_tx_allocate, "tx_tx_allocate" },
    { tx_input_put, "tx_input_put" },
    { tx_ins_put, "tx_ins_put" },
    { tx_output_put, "tx_output_put" },
    { tx_outs_put, "tx_outs_put" },
    { tx_point_allocate, "tx_point_allocate" },
    { tx_point_put, "tx_point_put" },
    { tx_null_point_put, "tx_null_point_put" },
    { tx_duplicate_put, "tx_duplicate_put" },
    { tx_tx_set, "tx_tx_set" },
    { tx_address_allocate, "tx_address_allocate" },
    { tx_address_put, "tx_address_put" },
    { tx_tx_commit, "tx_tx_commit" },

    // header archive
    { header_put, "header_put" },
    { header_work, "header_work" },
    { header_state_put, "header_state_put" },

    // txs archive
    { txs_header, "txs_header" },
    { txs_empty, "txs_empty" },
    { txs_height, "txs_height" },
    { txs_confirm, "txs_confirm" },
    { txs_txs_put, "txs_txs_put" },
    { txs_state_put, "txs_state_put" },
    { txs_size, "txs_size" },

    // prevouts cache
    { prevouts_put, "prevouts_put" },

    // services
    { not_found, "not_found" },
    { empty_block, "empty_block" },
    { depth_limited, "depth_limited" },
    { invalid_cursor, "invalid_cursor" },
    { query_canceled, "query_canceled" },
    { branch_inactive, "branch_inactive" },
    { invalid_argument, "invalid_argument" },
    { missing_prevouts, "missing_prevouts" },
    { merkle_proof, "merkle_proof" },
    { merkle_interval, "merkle_interval" },
    { merkle_hashes, "merkle_hashes" },
    { table_disabled, "table_disabled" },

    // memory map restage
    { restage_unloaded, "restaging unloaded file" },
    { restage_unload_failure, "restage failed to unload file" },
    { restage_load_failure, "restage failed to load file" },
    { restage_locked, "restaging locked file" },

    // pool compaction
    { compact_retain, "compact_retain" },
    { compact_clear, "compact_clear" },
    { compact_spends, "compact_spends" },
    { compact_pool, "compact_pool" },
    { compact_truncate, "compact_truncate" },
    { compact_wtxid, "compact_wtxid" },
    { compact_index, "compact_index" },
    { compact_count, "compact_count" },
    { compact_rig, "compact_rig" },

    // fork reconfiguration
    { reconfigure_witness, "witness forks require witness" },
    { reconfigure_evaluate, "reconfigure_evaluate" },
    { reconfigure_pop, "reconfigure_pop" },
    { reconfigure_pool, "reconfigure_pool" },
    { reconfigure_write, "reconfigure_write" }
};

DEFINE_ERROR_T_CATEGORY(error, "database", "database code")

} // namespace error
} // namespace database
} // namespace libbitcoin
