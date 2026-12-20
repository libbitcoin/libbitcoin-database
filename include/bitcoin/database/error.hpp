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
#ifndef LIBBITCOIN_DATABASE_ERROR_HPP
#define LIBBITCOIN_DATABASE_ERROR_HPP

#include <bitcoin/database/preprocessor.hpp>

namespace libbitcoin {
namespace database {

/// Alias system code.
/// std::error_code "database" category holds database::error::error_t.
typedef std::error_code code;

namespace error {

enum error_t : uint8_t
{
    /// general
    success,

    /// integrity (internal fault)
    integrity,
    integrity_spendable,
    integrity_get_prevouts,
    integrity_block_confirmable1,
    integrity_block_confirmable2,

    /// memory map
    create_open,
    open_open,
    size_failure,
    close_loaded,
    load_loaded,
    load_locked,
    load_failure,
    reload_unloaded,
    flush_unloaded,
    flush_failure,
    unload_locked,
    unload_failure,
    shrink_unloaded,
    shrink_unload_failure,
    shrink_load_failure,
    shrink_locked,

    /// mmap
    disk_full,
    mmap_failure,
    mremap_failure,
    munmap_failure,
    madvise_failure,
    sysconf_failure,
    ftruncate_failure,
    fsync_failure,

    /// locks
    transactor_lock,
    process_lock,
    fault_lock,
    flush_lock,
    flush_unlock,
    fault_unlock,
    process_unlock,

    /// filesystem
    missing_directory,
    clear_directory,
    rename_directory,
    copy_directory,

    /// store
    not_coalesced,
    schema_version,
    missing_snapshot,
    unloaded_file,

    /// tables
    create_table,
    close_table,
    trim_table,
    backup_table,
    restore_table,
    verify_table,

    /// validation/confirmation
    block_unconfirmable,
    unvalidated,
    pool_limit,

    /// tx archive
    tx_empty,
    tx_tx_allocate,
    tx_input_put,
    tx_ins_put,
    tx_output_put,
    tx_outs_put,
    tx_point_allocate,
    tx_point_put,
    tx_null_point_put,
    tx_duplicate_put,
    tx_tx_set,
    tx_address_allocate,
    tx_address_put,
    tx_tx_commit,

    /// header archive
    header_put,
    header_work,
    header_state_put,

    /// txs archive
    txs_header,
    txs_empty,
    txs_height,
    txs_confirm,
    txs_txs_put,
    txs_state_put,
    txs_size,

    /// prevouts cache
    prevouts_put,

    /// services
    not_found,
    empty_block,
    depth_limited,
    invalid_cursor,
    query_canceled,
    branch_inactive,
    invalid_argument,
    missing_prevouts,
    merkle_proof,
    merkle_interval,
    merkle_hashes,
    table_disabled,

    /// memory map restage
    restage_unloaded,
    restage_unload_failure,
    restage_load_failure,
    restage_locked,

    /// pool compaction
    compact_retain,
    compact_clear,
    compact_spends,
    compact_pool,
    compact_truncate,
    compact_wtxid,
    compact_index,
    compact_count,
    compact_rig,

    /// fork reconfiguration
    reconfigure_witness,
    reconfigure_evaluate,
    reconfigure_pop,
    reconfigure_pool,
    reconfigure_write
};

// No current need for error_code equivalence mapping.
DECLARE_ERROR_T_CODE_CATEGORY(error, BCD_API);

} // namespace error
} // namespace database
} // namespace libbitcoin

DECLARE_STD_ERROR_REGISTRATION(bc::database::error::error)

#endif
