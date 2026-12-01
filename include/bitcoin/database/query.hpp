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
#ifndef LIBBITCOIN_DATABASE_QUERY_HPP
#define LIBBITCOIN_DATABASE_QUERY_HPP

#include <mutex>
#include <semaphore>
#include <span>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/settings.hpp>
#include <bitcoin/database/types/types.hpp>
#include <bitcoin/database/unspent/unspent.hpp>

namespace libbitcoin {
namespace database {

// Writers (non-const) are only: push_, pop_, set_ and initialize.
template <typename Store>
class query
{
public:
    DELETE_COPY_MOVE_DESTRUCT(query);
    using transactor = typename Store::transactor;

    /// Chain type aliases.
    using block = system::chain::block;
    using block_view = system::chain::view::block;
    using point = system::chain::point;
    using input = system::chain::input;
    using output = system::chain::output;
    using header = system::chain::header;
    using script = system::chain::script;
    using witness = system::chain::witness;
    using headers = system::chain::header_cptrs;
    using transaction = system::chain::transaction;
    using transaction_view = system::chain::view::transaction;
    using transactions = system::chain::transaction_cptrs;
    using inputs_ptr = system::chain::inputs_ptr;
    using outputs_ptr = system::chain::outputs_ptr;
    using transactions_ptr = system::chain::transactions_ptr;
    using chain_state = system::chain::chain_state;
    using chain_state_cptr = system::chain::chain_state::cptr;
    using chain_context = system::chain::context;
    using prevout_spends = table::prevout::spends;
    using short_id = system::chain::short_id::integer;
    using pool_totals = system::pool::algorithm::totals_t;
    using pool_projection = system::pool::algorithm::projection_t;
    using pool_links = std::vector<system::pool::algorithm::link_t>;
    using pool_arrivals = std::vector<system::pool::algorithm::takes_t>;
    using ec_compresseds = system::ec_compresseds;
    using ec_compressed = system::ec_compressed;
    using ec_signatures = system::ec_signatures;
    using ec_signature = system::ec_signature;
    using ec_secret = system::ec_secret;
    using ec_xonly = system::ec_xonly;

    query(Store& store) NOEXCEPT;

    /// Store management from query-holder (not store owner) context.
    /// -----------------------------------------------------------------------

    /// Get a transactor object.
    transactor get_transactor() const NOEXCEPT;

    /// The store.

    /// Get first fault code, or disk_full if none and full, or success.
    code get_code() const NOEXCEPT;

    /// Get first fault code.
    code get_fault() const NOEXCEPT;

    /// True if there is a fault condition (disk full is not a fault).
    bool is_fault() const NOEXCEPT;

    /// True if there is a disk full condition.
    bool is_full() const NOEXCEPT;

    /// A fault locked store does not open or restore.
    bool is_fault_locked() const NOEXCEPT;
    bool set_fault_lock() NOEXCEPT;

    /// True if candidate top is fork point header.
    bool is_coalesced() const NOEXCEPT;

    /// Get the space required to clear the disk full condition.
    size_t get_space() const NOEXCEPT;

    /// Resume from disk full condition.
    code reload(const typename Store::event_handler& handler) const NOEXCEPT;

    /// Trim the store while running.
    code trim(const typename Store::event_handler& handler) const NOEXCEPT;

    /// Snapshot the store while running.
    code snapshot(const typename Store::event_handler& handler) const NOEXCEPT;

    /// Count of puts resulting in table body search to detect duplication.
    size_t positive_search_count() const NOEXCEPT;

    /// Count of puts not resulting in table body search to detect duplication.
    size_t negative_search_count() const NOEXCEPT;

    /// Settings envelope stored at store creation.
    const database::envelope& envelope() const NOEXCEPT;

    /// Dynamic envelope state.
    /// -----------------------------------------------------------------------

    /// Transaction pooling is enabled (one way latch).
    bool is_pooling() const NOEXCEPT;
    void set_pooling() NOEXCEPT;

    /// Scan table row count and tx table count when pooling was latched.
    size_t get_scan_frontier() const NOEXCEPT;
    size_t get_latch_tx() const NOEXCEPT;

    /// Last block applied to pool, terminal if none.
    header_link get_pool_top() const NOEXCEPT;
    bool set_pool_top(const header_link& link) NOEXCEPT;

    /// Height at which forks of flag activated, if confirmed active.
    bool get_activation(size_t& out, uint32_t flag) const NOEXCEPT;

    /// Candidate chain header at which the set of forks activated.
    bool set_activation(uint32_t flags, const header_link& link) NOEXCEPT;
    bool clear_activation(uint32_t flags) NOEXCEPT;

    /// Store extent.
    /// -----------------------------------------------------------------------

    /// Full store (all data) logical byte sizes.
    size_t store_size() const NOEXCEPT;
    size_t store_head_size() const NOEXCEPT;
    size_t store_body_size() const NOEXCEPT;

    /// Full archive (primary data) logical byte sizes.
    size_t archive_size() const NOEXCEPT;
    size_t archive_head_size() const NOEXCEPT;
    size_t archive_body_size() const NOEXCEPT;

    /// Table head logical byte sizes.
    size_t header_head_size() const NOEXCEPT;
    size_t output_head_size() const NOEXCEPT;
    size_t input_head_size() const NOEXCEPT;
    size_t ins_head_size() const NOEXCEPT;
    size_t outs_head_size() const NOEXCEPT;
    size_t txs_head_size() const NOEXCEPT;
    size_t tx_head_size() const NOEXCEPT;

    size_t candidate_head_size() const NOEXCEPT;
    size_t confirmed_head_size() const NOEXCEPT;
    size_t strong_head_size() const NOEXCEPT;
    size_t scan_head_size() const NOEXCEPT;
    size_t scan_prefix_head_size() const NOEXCEPT;
    size_t ecdsa0_head_size() const NOEXCEPT;
    size_t ecdsa1_head_size() const NOEXCEPT;
    size_t schnorr0_head_size() const NOEXCEPT;
    size_t schnorr1_head_size() const NOEXCEPT;
    size_t silent0_head_size() const NOEXCEPT;
    size_t silent1_head_size() const NOEXCEPT;
    size_t silent0_prefix_head_size() const NOEXCEPT;
    size_t silent1_prefix_head_size() const NOEXCEPT;
    size_t duplicate_head_size() const NOEXCEPT;
    size_t prevalid0_head_size() const NOEXCEPT;
    size_t prevalid1_head_size() const NOEXCEPT;
    size_t presilent0_head_size() const NOEXCEPT;
    size_t presilent1_head_size() const NOEXCEPT;
    size_t prevout_head_size() const NOEXCEPT;
    size_t state_head_size() const NOEXCEPT;
    size_t pool_head_size() const NOEXCEPT;
    size_t spends_head_size() const NOEXCEPT;
    size_t wtxid_head_size() const NOEXCEPT;
    size_t filter_bk_head_size() const NOEXCEPT;
    size_t filter_tx_head_size() const NOEXCEPT;

    /// Table body logical byte sizes.
    size_t header_body_size() const NOEXCEPT;
    size_t output_body_size() const NOEXCEPT;
    size_t input_body_size() const NOEXCEPT;
    size_t ins_body_size() const NOEXCEPT;
    size_t outs_body_size() const NOEXCEPT;
    size_t txs_body_size() const NOEXCEPT;
    size_t tx_body_size() const NOEXCEPT;

    size_t candidate_body_size() const NOEXCEPT;
    size_t confirmed_body_size() const NOEXCEPT;
    size_t strong_body_size() const NOEXCEPT;
    size_t scan_body_size() const NOEXCEPT;
    size_t scan_prefix_body_size() const NOEXCEPT;
    size_t ecdsa0_body_size() const NOEXCEPT;
    size_t ecdsa1_body_size() const NOEXCEPT;
    size_t schnorr0_body_size() const NOEXCEPT;
    size_t schnorr1_body_size() const NOEXCEPT;
    size_t silent0_body_size() const NOEXCEPT;
    size_t silent1_body_size() const NOEXCEPT;
    size_t silent0_prefix_body_size() const NOEXCEPT;
    size_t silent1_prefix_body_size() const NOEXCEPT;
    size_t duplicate_body_size() const NOEXCEPT;
    size_t prevalid0_body_size() const NOEXCEPT;
    size_t prevalid1_body_size() const NOEXCEPT;
    size_t presilent0_body_size() const NOEXCEPT;
    size_t presilent1_body_size() const NOEXCEPT;
    size_t prevout_body_size() const NOEXCEPT;
    size_t state_body_size() const NOEXCEPT;
    size_t pool_body_size() const NOEXCEPT;
    size_t spends_body_size() const NOEXCEPT;
    size_t wtxid_body_size() const NOEXCEPT;
    size_t filter_bk_body_size() const NOEXCEPT;
    size_t filter_tx_body_size() const NOEXCEPT;

    /// Table (head + body) logical byte sizes.
    size_t header_size() const NOEXCEPT;
    size_t output_size() const NOEXCEPT;
    size_t input_size() const NOEXCEPT;
    size_t ins_size() const NOEXCEPT;
    size_t outs_size() const NOEXCEPT;
    size_t txs_size() const NOEXCEPT;
    size_t tx_size() const NOEXCEPT;

    size_t candidate_size() const NOEXCEPT;
    size_t confirmed_size() const NOEXCEPT;
    size_t strong_size() const NOEXCEPT;
    size_t scan_size() const NOEXCEPT;
    size_t scan_prefix_size() const NOEXCEPT;
    size_t ecdsa0_size() const NOEXCEPT;
    size_t ecdsa1_size() const NOEXCEPT;
    size_t schnorr0_size() const NOEXCEPT;
    size_t schnorr1_size() const NOEXCEPT;
    size_t silent0_size() const NOEXCEPT;
    size_t silent1_size() const NOEXCEPT;
    size_t silent0_prefix_size() const NOEXCEPT;
    size_t silent1_prefix_size() const NOEXCEPT;
    size_t duplicate_size() const NOEXCEPT;
    size_t prevalid0_size() const NOEXCEPT;
    size_t prevalid1_size() const NOEXCEPT;
    size_t presilent0_size() const NOEXCEPT;
    size_t presilent1_size() const NOEXCEPT;
    size_t prevout_size() const NOEXCEPT;
    size_t state_size() const NOEXCEPT;
    size_t pool_size() const NOEXCEPT;
    size_t spends_size() const NOEXCEPT;
    size_t wtxid_size() const NOEXCEPT;
    size_t filter_bk_size() const NOEXCEPT;
    size_t filter_tx_size() const NOEXCEPT;

    /// Buckets (hashmap + arraymap + headmap).
    size_t header_buckets() const NOEXCEPT;
    size_t ins_buckets() const NOEXCEPT;
    size_t outs_buckets() const NOEXCEPT;
    size_t txs_buckets() const NOEXCEPT;
    size_t tx_buckets() const NOEXCEPT;

    size_t candidate_buckets() const NOEXCEPT;
    size_t confirmed_buckets() const NOEXCEPT;
    size_t strong_buckets() const NOEXCEPT;
    size_t scan_buckets() const NOEXCEPT;
    size_t state_buckets() const NOEXCEPT;
    size_t duplicate_buckets() const NOEXCEPT;
    size_t prevout_buckets() const NOEXCEPT;
    size_t pool_buckets() const NOEXCEPT;
    size_t wtxid_buckets() const NOEXCEPT;
    size_t filter_bk_buckets() const NOEXCEPT;
    size_t filter_tx_buckets() const NOEXCEPT;

    /// Records.
    size_t header_records() const NOEXCEPT;
    size_t ins_records() const NOEXCEPT;
    size_t outs_records() const NOEXCEPT;
    size_t tx_records() const NOEXCEPT;

    size_t scan_records() const NOEXCEPT;
    size_t scan_prefix_records() const NOEXCEPT;
    size_t ecdsa0_records() const NOEXCEPT;
    size_t ecdsa1_records() const NOEXCEPT;
    size_t schnorr0_records() const NOEXCEPT;
    size_t schnorr1_records() const NOEXCEPT;
    size_t silent0_records() const NOEXCEPT;
    size_t silent1_records() const NOEXCEPT;
    size_t silent0_prefix_records() const NOEXCEPT;
    size_t silent1_prefix_records() const NOEXCEPT;
    size_t duplicate_records() const NOEXCEPT;
    size_t prevalid0_records() const NOEXCEPT;
    size_t prevalid1_records() const NOEXCEPT;
    size_t presilent0_records() const NOEXCEPT;
    size_t presilent1_records() const NOEXCEPT;
    size_t pool_records() const NOEXCEPT;
    size_t spends_records() const NOEXCEPT;
    size_t wtxid_records() const NOEXCEPT;
    size_t filter_bk_records() const NOEXCEPT;

    /// Counters (archive slabs - txs/puts/filter_tx can be derived).
    size_t input_count(const tx_link& link) const NOEXCEPT;
    size_t output_count(const tx_link& link) const NOEXCEPT;
    counts put_counts(const tx_link& link) const NOEXCEPT;
    size_t input_count(const tx_links& txs) const NOEXCEPT;
    size_t output_count(const tx_links& txs) const NOEXCEPT;
    counts put_counts(const tx_links& txs) const NOEXCEPT;

    /// Optional/configured table state.
    bool address_enabled() const NOEXCEPT;
    bool filter_enabled() const NOEXCEPT;
    bool silent_enabled() const NOEXCEPT;
    size_t silent_start_height() const NOEXCEPT;
    bool is_silent(const context& ctx) const NOEXCEPT;
    bool is_silent(const header_link& link, size_t height) const NOEXCEPT;
    size_t interval_span() const NOEXCEPT;

    /// Initialization (natural-keyed).
    /// -----------------------------------------------------------------------
    /// Not reliable during organization.

    inline bool is_initialized() const NOEXCEPT;
    inline size_t get_top_candidate() const NOEXCEPT;
    inline size_t get_top_confirmed() const NOEXCEPT;
    size_t get_fork() const NOEXCEPT;
    header_links get_branch_tops() const NOEXCEPT;
    size_t get_top_associated() const NOEXCEPT;
    size_t get_top_associated_from(size_t height) const NOEXCEPT;
    associations get_all_unassociated() const NOEXCEPT;
    associations get_unassociated_above(size_t height) const NOEXCEPT;
    associations get_unassociated_above(size_t height,
        size_t count) const NOEXCEPT;
    associations get_unassociated_above(size_t height, size_t count,
        size_t last) const NOEXCEPT;
    size_t get_unassociated_count() const NOEXCEPT;
    size_t get_unassociated_count_above(size_t height) const NOEXCEPT;
    size_t get_unassociated_count_above(size_t height,
        size_t last) const NOEXCEPT;

    /// Translation (key/link to link/s).
    /// -----------------------------------------------------------------------
    /// to_input not provided as input_link cannot produce chain::input.

    /// search key (entry)
    inline header_link to_candidate(size_t height) const NOEXCEPT;
    inline header_link to_confirmed(size_t height) const NOEXCEPT;
    inline header_link to_top_candidate() const NOEXCEPT;
    inline header_link to_top_confirmed() const NOEXCEPT;
    inline header_link to_header(const hash_digest& key) const NOEXCEPT;
    inline tx_link to_tx(const hash_digest& key) const NOEXCEPT;
    inline tx_link to_witness_tx(const hash_digest& key) const NOEXCEPT;
    inline filter_link to_filter(const header_link& key) const NOEXCEPT;
    inline output_link to_output(const point& prevout) const NOEXCEPT;
    inline output_link to_output(const hash_digest& key,
        uint32_t output_index) const NOEXCEPT;

    /// put to tx (reverse navigation)
    tx_link to_output_tx(const output_link& link) const NOEXCEPT;
    tx_link to_prevout_tx(const ins_link& link) const NOEXCEPT;
    tx_link to_input_tx(const ins_link& link) const NOEXCEPT;

    /// point to put (forward navigation)
    ins_link to_point(const tx_link& link,
        uint32_t input_index) const NOEXCEPT;
    output_link to_output(const tx_link& link,
        uint32_t output_index) const NOEXCEPT;
    output_link to_previous_output(const ins_link& link) const NOEXCEPT;

    /// block/tx to block (reverse navigation)
    tx_link find_strong_tx(const tx_link& link) const NOEXCEPT;
    tx_link find_strong_tx(const hash_digest& tx_hash) const NOEXCEPT;
    header_link find_strong(const tx_link& link) const NOEXCEPT;
    header_link find_strong(const hash_digest& tx_hash) const NOEXCEPT;
    header_link find_strong(tx_link& out, const tx_link& link) const NOEXCEPT;
    header_link find_strong(tx_link& out,
        const hash_digest& tx_hash) const NOEXCEPT;
    height_link find_strong_spender_height(const point& point) const NOEXCEPT;

    header_link to_parent(const header_link& link) const NOEXCEPT;
    header_link to_candidate_child(const header_link& link) const NOEXCEPT;
    header_link to_confirmed_child(const header_link& link) const NOEXCEPT;
    tx_links to_duplicates(const hash_digest& tx_hash) const NOEXCEPT;

    /// find confirmed objects (reverse navigation)
    header_link find_confirmed_block(const hash_digest& tx_hash) const NOEXCEPT;
    header_link find_confirmed_block(const tx_link& link) const NOEXCEPT;
    ins_link find_confirmed_spender(const point& prevout) const NOEXCEPT;

    /// output to spenders (reverse navigation)
    ins_links to_spenders(const point& prevout) const NOEXCEPT;
    ins_links to_spenders(const output_link& link) const NOEXCEPT;
    ins_links to_spenders(const hash_digest& point_hash,
        uint32_t output_index) const NOEXCEPT;
    ins_links to_spenders(const tx_link& output_tx,
        uint32_t output_index) const NOEXCEPT;
    ins_links to_spenders(const tx_link& output_tx,
        const output_link& link) const NOEXCEPT;

    /// tx to puts (forward navigation)
    ins_links to_points(const tx_link& link) const NOEXCEPT;
    output_links to_outputs(const tx_link& link) const NOEXCEPT;
    output_links to_prevouts(const tx_link& link) const NOEXCEPT;

    /// txs to puts (forward navigation)
    ins_links to_points(const tx_links& txs) const NOEXCEPT;
    output_links to_outputs(const tx_links& txs) const NOEXCEPT;
    output_links to_prevouts(const tx_links& txs) const NOEXCEPT;

    /// block to puts (forward navigation)
    ins_links to_block_points(const header_link& link) const NOEXCEPT;
    output_links to_block_outputs(const header_link& link) const NOEXCEPT;
    output_links to_block_prevouts(const header_link& link) const NOEXCEPT;

    /// block to txs (forward navigation)
    tx_links to_transactions(const header_link& link) const NOEXCEPT;
    tx_links to_spending_txs(const header_link& link) const NOEXCEPT;
    tx_link to_coinbase(const header_link& link) const NOEXCEPT;
    tx_link to_transaction(const header_link& link,
        size_t position) const NOEXCEPT;

    /// header to arraymap tables (guard domain transitions)
    constexpr size_t to_state(const header_link& link) const NOEXCEPT;
    constexpr size_t to_scan_start(const header_link& link) const NOEXCEPT;
    constexpr size_t to_filter_bk(const header_link& link) const NOEXCEPT;
    constexpr size_t to_filter_tx(const header_link& link) const NOEXCEPT;
    constexpr size_t to_prevout(const header_link& link) const NOEXCEPT;
    constexpr size_t to_txs(const header_link& link) const NOEXCEPT;

    /// hashmap enumeration
    header_link top_header(size_t bucket) const NOEXCEPT;
    ins_link top_point(size_t bucket) const NOEXCEPT;
    tx_link top_tx(size_t bucket) const NOEXCEPT;

    /// address outputs enumeration (reverse navigation)
    code to_touched_txs(tx_links& out,
        const output_links& outputs) const NOEXCEPT;
    code to_touched_txs(const stopper& cancel, tx_links& out,
        const output_links& outputs) const NOEXCEPT;
    code to_touched_txs(const stopper& cancel, tx_links& out,
        const output_links& outputs, const tx_links& parents,
        bool turbo) const NOEXCEPT;

    code to_address_outputs(const stopper& cancel, outs_link& cursor,
        output_links& out, const hash_digest& key,
        size_t limit) const NOEXCEPT;
    code to_address_outputs(const stopper& cancel, outs_link& cursor,
        output_links& out, tx_links& parents, const hash_digest& key,
        size_t limit) const NOEXCEPT;

    /// Archive reads.
    /// -----------------------------------------------------------------------

    // Bools.
    inline bool is_header(const hash_digest& key) const NOEXCEPT;
    inline bool is_block(const hash_digest& key) const NOEXCEPT;
    inline bool is_tx(const hash_digest& key) const NOEXCEPT;
    inline bool is_coinbase(const tx_link& link) const NOEXCEPT;
    inline bool is_pruned(const tx_link& link) const NOEXCEPT;
    inline bool is_pruned(const header_link& link) const NOEXCEPT;
    inline bool is_pruned_input(const ins_link& link) const NOEXCEPT;
    inline bool is_tx_segregated(const tx_link& link) const NOEXCEPT;
    inline bool is_block_segregated(const header_link& link) const NOEXCEPT;
    inline bool is_milestone(const header_link& link) const NOEXCEPT;
    inline bool is_bypass(const header_link& link) const NOEXCEPT;
    inline bool is_compact(const header_link& link) const NOEXCEPT;
    inline bool is_associated(const header_link& link) const NOEXCEPT;
    inline bool is_confirmable(const header_link& link) const NOEXCEPT;
    inline bool is_validated(const header_link& link) const NOEXCEPT;

    /// Empty/null_hash implies fault, zero count implies unassociated.
    hash_digest get_top_confirmed_hash() const NOEXCEPT;
    hash_digest get_top_candidate_hash() const NOEXCEPT;
    hashes get_tx_keys(const header_link& link) const NOEXCEPT;
    hashes get_wtxids(const header_link& link) const NOEXCEPT;
    bool is_witness_committed(const hash_digest& witness_root,
        const header_link& link) const NOEXCEPT;
    size_t get_tx_count(const header_link& link) const NOEXCEPT;
    size_t get_branch_tx_count(const header_link& link) const NOEXCEPT;
    inline hash_digest get_header_key(const header_link& link) const NOEXCEPT;
    inline hash_digest get_tx_key(const tx_link& link) const NOEXCEPT;
    hash_digest get_wtxid(const tx_link& link) const NOEXCEPT;
    inline ins_key get_point_key(const ins_link& link) const NOEXCEPT;
    inline hash_digest get_outs_key(const outs_link& link) const NOEXCEPT;
    inline hash_digest get_wtxid_key(const pool_link& link) const NOEXCEPT;
    inline hash_digest get_point_hash(const ins_link& link) const NOEXCEPT;

    /// False position implies not confirmed (or fault).
    bool get_tx_height(size_t& out, const tx_link& link) const NOEXCEPT;
    bool get_tx_position(size_t& out, const tx_link& link) const NOEXCEPT;
    bool get_tx_position(size_t& out, const tx_link& link,
        const header_link& block) const NOEXCEPT;
    tx_link get_position_tx(const header_link& link,
        size_t position) const NOEXCEPT;

    /// Sizes.
    bool get_tx_size(size_t& out, const tx_link& link, bool witness) const NOEXCEPT;
    bool get_block_size(size_t& out, const header_link& link, bool witness) const NOEXCEPT;
    bool get_block_sizes(size_t& light, size_t& heavy, const header_link& link) const NOEXCEPT;
    bool get_tx_sizes(size_t& light, size_t& heavy, const tx_link& link) const NOEXCEPT;

    /// Heights.
    height_link get_height(const hash_digest& key) const NOEXCEPT;
    height_link get_height(const header_link& link) const NOEXCEPT;
    bool get_height(size_t& out, const hash_digest& key) const NOEXCEPT;
    bool get_height(size_t& out, const header_link& link) const NOEXCEPT;

    /// Values (value, spend, fees).
    bool get_value(uint64_t& out, const output_link& link) const NOEXCEPT;
    bool get_tx_value(uint64_t& out, const tx_link& link) const NOEXCEPT;
    bool get_tx_spend(uint64_t& out, const tx_link& link) const NOEXCEPT;
    bool get_tx_fee(uint64_t& out, const tx_link& link) const NOEXCEPT;
    bool get_block_value(uint64_t& out, const header_link& link) const NOEXCEPT;
    bool get_block_spend(uint64_t& out, const header_link& link) const NOEXCEPT;
    bool get_block_fee(uint64_t& out, const header_link& link) const NOEXCEPT;

    /// Wire.
    /// -----------------------------------------------------------------------

    bool is_witness_match(const tx_link& link,
        const transaction& tx) const NOEXCEPT;
    bool is_witness_match(const tx_link& link,
        const transaction_view& tx) const NOEXCEPT;
    bool get_wire_input(bytewriter& sink, const ins_link& link) const NOEXCEPT;
    bool get_wire_output(bytewriter& sink, const output_link& link) const NOEXCEPT;
    bool get_wire_witness(bytewriter& sink, const ins_link& link) const NOEXCEPT;
    bool get_wire_header(bytewriter& sink, const header_link& link) const NOEXCEPT;
    bool get_wire_tx(bytewriter& sink, const tx_link& link,
        bool witness) const NOEXCEPT;
    bool get_wire_block(bytewriter& sink, const header_link& link,
        bool witness) const NOEXCEPT;

    data_chunk get_wire_header(const header_link& link) const NOEXCEPT;
    data_chunk get_wire_tx(const tx_link& link, bool witness) const NOEXCEPT;
    data_chunk get_wire_block(const header_link& link, bool witness,
        bool turbo=false) const NOEXCEPT;

    /// Write to a target sized to the encoding.
    template <typename Writer = system::write::bytes::fast>
    bool get_wire_block(const system::data_slab& out, const header_link& link,
        bool witness, bool turbo=false) const NOEXCEPT;

    /// Objects.
    /// -----------------------------------------------------------------------

    inputs_ptr get_inputs(const tx_link& link, bool witness) const NOEXCEPT;
    outputs_ptr get_outputs(const tx_link& link) const NOEXCEPT;
    transactions_ptr get_transactions(const header_link& link,
        bool witness) const NOEXCEPT;

    header::cptr get_header(const header_link& link) const NOEXCEPT;
    block::cptr get_block(const header_link& link, bool witness) const NOEXCEPT;
    transaction::cptr get_transaction(const tx_link& link,
        bool witness) const NOEXCEPT;

    point get_point(const ins_link& link) const NOEXCEPT;
    bool get_input_sequence(uint32_t& out, const ins_link& link) const NOEXCEPT;
    witness::cptr get_witness(const ins_link& link) const NOEXCEPT;
    script::cptr get_input_script(const ins_link& link) const NOEXCEPT;
    input::cptr get_input(const ins_link& link, bool witness) const NOEXCEPT;
    input::cptr get_input(const tx_link& link, uint32_t index,
        bool witness) const NOEXCEPT;

    script::cptr get_output_script(const output_link& link) const NOEXCEPT;
    output::cptr get_output(const output_link& link) const NOEXCEPT;
    output::cptr get_output(const tx_link& link, uint32_t index) const NOEXCEPT;
    inputs_ptr get_spenders(const output_link& link,
        bool witness) const NOEXCEPT;

    /// Inpoint and outpoint result sets.
    outpoint get_outpoint(const output_link& link) const NOEXCEPT;
    inpoint get_spender(const ins_link& link) const NOEXCEPT;
    inpoints get_spenders(const point& point) const NOEXCEPT;

    /// False implies missing prevouts, input.metadata is not populated.
    bool populate_without_metadata(const input& input) const NOEXCEPT;
    bool populate_without_metadata(const block& block) const NOEXCEPT;
    bool populate_without_metadata(const transaction& tx) const NOEXCEPT;

    /// False implies missing prevouts, node input.metadata is populated.
    /// Pool implies free tx, where any conflict implies is spent at height 0.
    bool populate_with_metadata(const input& input, bool chain=false,
        bool pool=false) const NOEXCEPT;
    bool populate_with_metadata(const block& block, bool chain=false) const NOEXCEPT;
    bool populate_with_metadata(const transaction& tx, bool chain=false,
        bool pool=false) const NOEXCEPT;

    /// Success implies tx pooled under sufficient context, input.metadata
    /// populated for each input not populated by its block (internal spend).
    code populate_pooled(pooled_tx& out, const transaction& tx,
        const tx_link& link, const context& ctx) const NOEXCEPT;

    /// Fees.
    /// -----------------------------------------------------------------------

    /// Virtual size incorporates witnesses if archived.
    bool get_tx_virtual_size(size_t& out, const tx_link& link) const NOEXCEPT;
    bool get_block_virtual_size(size_t& out, const header_link& link) const NOEXCEPT;

    /// Fee rate tuples by tx or block.
    bool get_tx_fees(fee_rate& out, const tx_link& link) const NOEXCEPT;
    bool get_block_fees(fee_rates& out, const header_link& link) const NOEXCEPT;

    /// Merkle.
    /// -----------------------------------------------------------------------

    /// Merkle computations over the index of confirmed headers.
    hash_digest get_merkle_root(size_t height) const NOEXCEPT;
    code get_merkle_root_and_proof(hash_digest& root, hashes& proof,
        size_t target, size_t checkpoint) const NOEXCEPT;

    /// Archive writes.
    /// -----------------------------------------------------------------------

    /// Bool returns.
    bool set(const header& header, const chain_context& ctx,
        const uint256_t& work, bool milestone) NOEXCEPT;
    bool set(const header& header, const context& ctx,
        const uint256_t& work, bool milestone) NOEXCEPT;
    bool set(const block& block, const chain_context& ctx,
        const uint256_t& work, bool milestone, bool strong) NOEXCEPT;
    bool set(const block& block, const context& ctx,
        const uint256_t& work, bool milestone, bool strong) NOEXCEPT;
    bool set(const transaction& tx) NOEXCEPT;
    bool set(const block& block, bool strong, bool bypass,
        bool prune=false) NOEXCEPT;

    /// Set transaction.
    code set_code(const transaction& tx) NOEXCEPT;
    code set_code(tx_link& out_fk, const transaction& tx) NOEXCEPT;
    code set_code(tx_link& out_fk, bool& pooled,
        const transaction& tx) NOEXCEPT;

    /// Set header (headers-first).
    code set_code(const header& header, const context& ctx,
        const uint256_t& work, bool milestone) NOEXCEPT;
    code set_code(const header& header, const chain_context& ctx,
        const uint256_t& work, bool milestone) NOEXCEPT;
    code set_code(header_link& out_fk, const header& header,
        const context& ctx, const uint256_t& work, bool milestone,
        bool compact=false) NOEXCEPT;
    code set_code(header_link& out_fk, const header& header,
        const chain_context& ctx, const uint256_t& work, bool milestone,
        bool compact=false) NOEXCEPT;

    /// Set full block (blocks-first).
    code set_code(const block& block, const context& ctx,
        const uint256_t& work, bool milestone, bool strong) NOEXCEPT;
    code set_code(const block& block, const chain_context& ctx,
        const uint256_t& work, bool milestone, bool strong) NOEXCEPT;
    code set_code(header_link& out_fk, const block& block, const context& ctx,
        const uint256_t& work, bool milestone, bool strong) NOEXCEPT;
    code set_code(header_link& out_fk, const block& block,
        const chain_context& ctx, const uint256_t& work, bool milestone,
        bool strong) NOEXCEPT;

    /// Set block.txs (headers-first). Prune strips input scripts/witnesses.
    code set_code(const block& block, bool strong, bool bypass,
        bool prune=false) NOEXCEPT;
    code set_code(header_link& out_fk, const block& block, bool strong,
        bool bypass, bool prune=false) NOEXCEPT;
    code set_code(const block& block, const header_link& key, bool strong,
        bool bypass, size_t height, bool prune=false) NOEXCEPT;

    /// Set block.txs from archived txs (e.g. compact block).
    code set_code(const header_link& key, const tx_links& links,
        bool strong) NOEXCEPT;

    /// Set block_view (wire). Prune strips input scripts/witnesses.
    code set_code(const block_view& block, bool strong, bool bypass,
        bool prune=false) NOEXCEPT;
    code set_code(header_link& out_fk, const block_view& block, bool strong,
        bool bypass, bool prune=false) NOEXCEPT;
    code set_code(const block_view& block, const header_link& key, bool strong,
        bool bypass, size_t height, bool prune=false) NOEXCEPT;

    /// Context.
    /// -----------------------------------------------------------------------

    chain_state_cptr get_confirmed_chain_state(const system::settings& settings,
        const hash_digest& hash) const NOEXCEPT;
    chain_state_cptr get_confirmed_chain_state(const system::settings& settings,
        const header_link& link, size_t height) const NOEXCEPT;
    chain_state_cptr get_candidate_chain_state(
        const system::settings& settings) const NOEXCEPT;
    chain_state_cptr get_candidate_chain_state(const system::settings& settings,
        size_t height) const NOEXCEPT;
    chain_state_cptr get_candidate_chain_state(const system::settings& settings,
        const header_link& link, size_t height) const NOEXCEPT;
    chain_state_cptr get_candidate_chain_state(const system::settings& settings,
        const header& header, const header_link& link,
        size_t height) const NOEXCEPT;

    /// Validation.
    /// -----------------------------------------------------------------------

    /// States.
    bool is_validateable(size_t height) const NOEXCEPT;
    inline block_state get_block_state(
        const header_link& link) const NOEXCEPT;

    /// Validate a block whose txs are pooled under a sufficient context.
    code validate_pooled(const header_link& link, const chain_context& ctx,
        size_t subsidy_interval, uint64_t initial_subsidy,
        const system::chain::script& challenge) NOEXCEPT;

    /// Pooled tx links by compact block short id (masked siphash of wtxid),
    /// terminal where not pooled or ambiguous.
    code get_compact_links(tx_links& out,
        const std::vector<short_id>& short_ids,
        const system::siphash_key& key) const NOEXCEPT;

    /// Header properties.
    uint32_t get_top_timestamp(bool confirmed) const NOEXCEPT;
    bool get_timestamp(uint32_t& timestamp, const header_link& link) const NOEXCEPT;
    bool get_version(uint32_t& version, const header_link& link) const NOEXCEPT;
    bool get_work(uint256_t& work, const header_link& link) const NOEXCEPT;
    bool get_branch_work(uint256_t& work, const header_link& link) const NOEXCEPT;
    bool get_bits(uint32_t& bits, const header_link& link) const NOEXCEPT;
    bool get_context(context& ctx, const header_link& link) const NOEXCEPT;
    bool get_context(chain_context& ctx,
        const header_link& link) const NOEXCEPT;

    /// Setters.
    bool set_block_valid(const header_link& link) NOEXCEPT;
    bool set_block_scanned(const header_link& link) NOEXCEPT;
    bool set_block_unconfirmable(const header_link& link) NOEXCEPT;
    bool set_block_confirmable(const header_link& link) NOEXCEPT;
    bool set_block_unknown(const header_link& link) NOEXCEPT;

    /// Pool (thread safe).
    /// -----------------------------------------------------------------------
    /// Each reads a pool record or one cell of pool index, as of the read.

    inline bool is_sufficient(const context& current,
        const context& evaluated) const NOEXCEPT;

    bool is_pooled(const tx_link& link) const NOEXCEPT;
    pool_link to_pool_row(const tx_link& link) const NOEXCEPT;
    bool get_pooled_time(uint32_t& out, const tx_link& link) const NOEXCEPT;
    bool get_pooled_totals(pool_totals& out, const tx_link& link) const NOEXCEPT;
    code get_pooled(pooled_tx& out, const tx_link& link,
        const context& ctx) const NOEXCEPT;

    /// Confirmed (block), confirmable or unconfirmable (pool), else unknown.
    tx_state get_tx_state(const tx_link& link) const NOEXCEPT;

    /// Pooled, not confirmed, and able to confirm.
    bool is_confirmable_tx(const tx_link& link) const NOEXCEPT;

    /// Spent by a confirmable tx.
    bool is_confirmable_spent(const output_link& link) const NOEXCEPT;

    /// Spender of prevout in a confirmable tx, terminal if none.
    ins_link find_confirmable_spender(const point& prevout) const NOEXCEPT;

    /// Confirmable txs spent by, and spending, tx (direct only).
    tx_links to_confirmable_parents(const tx_link& link) const NOEXCEPT;
    tx_links to_confirmable_children(const tx_link& link) const NOEXCEPT;

    /// Confirmable ancestors, or descendants, of tx (excluding tx).
    tx_links to_confirmable_ancestors(const tx_link& link) const NOEXCEPT;
    tx_links to_confirmable_descendants(const tx_link& link) const NOEXCEPT;

    /// Totals of tx with its confirmable ancestors, or descendants.
    bool get_ancestor_totals(fee_totals& out,
        const tx_link& link) const NOEXCEPT;
    bool get_descendant_totals(fee_totals& out,
        const tx_link& link) const NOEXCEPT;

    /// Ids, totals and parent positions of each pooled tx of template.
    code get_template_txs(template_txs& out,
        const tx_links& links) const NOEXCEPT;

    /// Pool (not thread safe).
    /// -----------------------------------------------------------------------
    /// Each walks or writes pool index, so caller serializes them, with those
    /// of coverage, template and estimate.

    /// Confirmable tx links, in pool order (requires pool).
    code get_confirmable_txs(tx_links& out) const NOEXCEPT;

    /// Rows of pooled txs and of their unconfirmed pooled ancestors, by row.
    code get_pooled_ancestry(pooled_rows& out,
        const tx_links& links) const NOEXCEPT;

    /// Confirmable fee rate tuples, in pool order (requires pool).
    code get_confirmable_fees(fee_rates& out) const NOEXCEPT;

    /// Totals of receipts, in conflict outcomes of least and greatest value.
    code get_unconfirmed_totals(address_totals& worst, address_totals& best,
        const pool_receipts& receipts, size_t maximum_outcomes) const NOEXCEPT;

    /// Get txs not validated under context, in pool order (requires pool).
    code get_pool_revalidation(tx_links& out,
        const context& ctx) const NOEXCEPT;

    /// Pooled txs out as not validated, in pool order (requires pool).
    code get_pool_unvalidated(tx_links& out) const NOEXCEPT;

    /// Setters.
    bool set_pooled(const tx_link& link, const transaction& tx,
        const context& ctx, uint32_t time) NOEXCEPT;
    bool set_pooled(const tx_link& link, const transaction& tx,
        const chain_context& ctx, uint32_t time) NOEXCEPT;

    /// Pool tx, out count of its pooled descendants pooled again after it.
    bool set_pooled(size_t& repooled, const tx_link& link,
        const transaction& tx, const context& ctx, uint32_t time) NOEXCEPT;

    /// As above with sigops counted, descendants only if archived before.
    bool set_pooled(size_t& repooled, const tx_link& link,
        const transaction& tx, const context& ctx, uint32_t time,
        size_t sigops, bool archived) NOEXCEPT;

    /// Rebuild pool index heads from pool (after compaction).
    bool set_pool_index() NOEXCEPT;

    /// Apply confirmation (pool top) or reorganization of block to index.
    bool set_pool_block(const header_link& link, bool confirmed) NOEXCEPT;

    /// Apply pool context to index, out rows it does not satisfy.
    bool set_pool_context(size_t& out, const context& ctx) NOEXCEPT;

    /// Set context of pooled tx, as validated under it.
    bool set_pooled_context(const tx_link& link, const context& ctx,
        size_t sigops) NOEXCEPT;

    /// Set context of pooled txs with sigops of each, as validated under it.
    bool set_pooled_contexts(const tx_links& links,
        const std::vector<size_t>& sigops, const context& ctx) NOEXCEPT;

    /// Set pooled spenders of block's txs not validated, parent pool top.
    bool set_pool_unvalidated(size_t& out, const header_link& link) NOEXCEPT;

    /// Coverage.
    /// -----------------------------------------------------------------------

    /// Pool columns with txs appended as candidates.
    struct pool_graph
    {
        using algorithm = system::pool::algorithm;
        using link_t = algorithm::link_t;
        link_t table_rows{};
        link_t table_inputs{};
        pool_links cells{};
        pool_links children{};
        std::vector<algorithm::edges_t> edges{};
        std::vector<algorithm::totals_t> totals{};
        pool_links rows{};
        pool_links siblings{};
        pool_links rivals{};
        std::vector<algorithm::bridge_t> child_bridges{};
        std::vector<algorithm::bridge_t> rival_bridges{};
        pool_links candidates{};
        std::unordered_map<hash_digest, link_t> positions{};
        std::unordered_map<point, link_t> points{};
        algorithm::graph_t graph{};
        bool conflicted{};
    };

    /// True if fee the package adds to pool covers it at rate.
    code get_pool_coverage(bool& out,
        const system::chain::transaction_cptrs& txs,
        const std::vector<bool>& stored, const context& ctx, uint64_t rate,
        uint32_t bytes_per_sigop, const pool_totals& limit,
        size_t maximum_outcomes) const NOEXCEPT;

    /// Append tx to graph as a candidate (parents berfore children).
    code get_pool_candidate(pool_graph& out, const transaction& tx,
        const context& ctx) const NOEXCEPT;

    /// True if fee candidates from first add to pool, given those before it,
    /// covers them at rate.
    code get_pool_coverage(bool& out, const pool_graph& graph, size_t first,
        uint64_t rate, uint32_t bytes_per_sigop, const pool_totals& limit,
        size_t maximum_outcomes) const NOEXCEPT;

    /// Component over a limit, with wtxid of each pooled member.
    struct pool_limit
    {
        enum class check : uint8_t
        {
            none,
            collect,
            relate,
            ancestry,
            outcomes
        };

        check failed{};
        size_t candidate{};
        size_t outcomes{};
        pool_totals sum{};
        system::pool::algorithm::component_t component{};
        hashes wtxids{};
    };

    /// First component of candidates from first that is over a limit.
    code get_pool_limit(pool_limit& out, const pool_graph& graph, size_t first,
        const pool_totals& limit, size_t maximum_outcomes) const NOEXCEPT;

    /// Template.
    /// -----------------------------------------------------------------------

    /// Pooled txs of a block template within budget, parents first, leaves
    /// chosen at cutoff rate.
    code get_pool_template(tx_links& out, pool_projection& projection,
        const pool_totals& budget, size_t depth, uint64_t cutoff,
        uint32_t bytes_per_sigop, size_t maximum_outcomes) const NOEXCEPT;

    /// Estimate.
    /// -----------------------------------------------------------------------

    /// Projection extended to count of blocks, or to exhaustion.
    code get_pool_projection(pool_projection& projection, size_t count,
        const pool_totals& budget, size_t depth, uint64_t cutoff,
        uint32_t bytes_per_sigop, size_t maximum_outcomes) const NOEXCEPT;

    /// Projection extended over rows it holds, later rows left out.
    code get_pool_continuation(pool_projection& projection, size_t count,
        const pool_totals& budget, size_t depth,
        uint32_t bytes_per_sigop) const NOEXCEPT;

    /// Rate and weight of rows pooled at each height below top, top first.
    code get_pool_arrivals(pool_arrivals& out, size_t top, size_t count,
        uint32_t bytes_per_sigop) const NOEXCEPT;

    /// Batching.
    /// -----------------------------------------------------------------------

    /// Set silent payment records.
    bool set_silent(const tx_link& link, const transaction& tx) NOEXCEPT;
    bool set_silent(const tx_link& link, const transaction_view& tx) NOEXCEPT;
    bool set_silent(const header_link& link, const block& block) NOEXCEPT;
    bool set_silent(const header_link& link, const block_view& block) NOEXCEPT;

    /// Commit block's silent payment batch rows and presilent link, with rows
    /// number committed (block with no rows set scanned).
    bool set_silents(size_t& rows, const header_link& link,
        const block& block, bool bank) NOEXCEPT;
    bool set_silents(size_t& rows, const header_link& link,
        const block_view& block, bool bank) NOEXCEPT;

    /// Wire prevouts of spends of block's silent payment eligible txs in block
    /// order, with selection of those txs.
    bool get_silent_prevouts(data_chunk& prevouts, std::vector<bool>& selected,
        const header_link& link, const block_view& block) const NOEXCEPT;

    /// Wire prevouts of spends of all of block's txs in block order, with
    /// selection of those txs (all but coinbase).
    bool get_block_prevouts(data_chunk& prevouts, std::vector<bool>& selected,
        const header_link& link, const block_view& block) const NOEXCEPT;

    /// Compute a bank's silent payment batch, then set its scan records.
    /// Sets used_gpu true if computed on gpu.
    code compute_silents(const stopper& cancel, bool& used_gpu,
        bool bank) NOEXCEPT;

    /// Commit a block's captured ecdsa signature groups (band-expanded).
    bool set_signatures(const system::chain::ecdsa_signatures& sigs,
        const header_link& link, bool bank) NOEXCEPT;

    /// Commit a block's captured schnorr signature rows.
    bool set_signatures(const system::chain::schnorr_signatures& sigs,
        const header_link& link, bool bank) NOEXCEPT;

    /// Invoke callback for each matched tx, false implies cancel.
    bool scan_silent(const stopper& cancel,
        const system::scan::batch::receiver& keys,
        const silent_handler& callback) const NOEXCEPT;
    bool scan_silent(const stopper& cancel,
        const system::scan::batch::receiver& keys, size_t first,
        size_t last, const silent_handler& callback) const NOEXCEPT;

    /// Invoke callback for each matched tx of rows [first, last),
    /// confirmed at heights [start, stop] or linked at or above pool latch.
    /// False implies cancel.
    bool scan_silent(const stopper& cancel,
        const system::scan::batch::receiver& keys, size_t first,
        size_t last, size_t start, size_t stop,
        const silent_handler& callback) const NOEXCEPT;

    /// Matches (height, tx hash, tweak) of rows [first, last) confirmed at
    /// heights (or mtps if time) [start, stop], ordered by height, then
    /// confirmable (zero height), false implies cancel. Short height cut
    /// scanned from its floor scans only rows of its confirmed blocks.
    bool get_silent_matches(silent_matches& out, const stopper& cancel,
        const system::scan::batch::receiver& keys, size_t first,
        size_t last, size_t start, size_t stop, bool time) NOEXCEPT;

    /// Scan fk from which a scan covers all blocks at or above start
    /// (height, or mtp if time).
    size_t get_silent_floor(size_t start, bool time) const NOEXCEPT;

    /// First silent row at or above first that is not fully written.
    size_t get_silent_frontier(size_t first) const NOEXCEPT;

    /// Scan fk that starts header's scan range, terminal if unmapped.
    scan_link get_scan_start(const header_link& link) const NOEXCEPT;

    /// Map header to scan fk that starts its scan range.
    bool set_scan_start(const header_link& link,
        const scan_link& start) NOEXCEPT;

    /// Map headers from top down to first mapped ancestor, or to genesis if
    ///remap, over rows below bound, false if canceled or unarchived.
    bool set_scan_starts(const stopper& cancel, const header_link& top,
        size_t bound, bool remap) NOEXCEPT;

    /// Scan fk that starts confirmed header at or below height (zero if none
    /// mapped), a scan from it covers all blocks at or above height.
    scan_link get_scan_floor(size_t height) const NOEXCEPT;

    /// Verify all signatures in table, false implies cancel.
    /// Sets used_gpu true if verified on gpu.
    bool verify_ecdsa_signatures(const stopper& cancel, bool& used_gpu,
        header_links& links, bool bank) NOEXCEPT;
    bool verify_schnorr_signatures(const stopper& cancel, bool& used_gpu,
        header_links& links, bool bank) NOEXCEPT;

    /// Purge all entries in table.
    bool purge_prevalids(bool bank) NOEXCEPT;
    bool purge_ecdsa_signatures(bool bank) NOEXCEPT;
    bool purge_schnorr_signatures(bool bank) NOEXCEPT;
    bool purge_silents(bool bank) NOEXCEPT;
    bool purge_presilents(bool bank) NOEXCEPT;

    /// Cache all prevalids.
    header_links get_prevalids(bool bank) const NOEXCEPT;
    bool set_prevalid(const header_link& link, bool bank) NOEXCEPT;
    bool set_prevalids(const header_links& links, bool bank) NOEXCEPT;

    /// Cache all presilents.
    header_links get_presilents(bool bank) const NOEXCEPT;
    bool set_presilent(const header_link& link, bool bank) NOEXCEPT;
    bool set_presilents(const header_links& links, bool bank) NOEXCEPT;

    /// Records of a batch table bank.
    size_t ecdsa_records(bool bank) const NOEXCEPT;
    size_t schnorr_records(bool bank) const NOEXCEPT;
    size_t silent_records(bool bank) const NOEXCEPT;
    size_t prevalid_records(bool bank) const NOEXCEPT;
    size_t presilent_records(bool bank) const NOEXCEPT;

    /// Confirmation.
    /// -----------------------------------------------------------------------
    /// Not used in consensus confirmation.

    /// These compare strong with height index.
    bool is_candidate_header(const header_link& link) const NOEXCEPT;
    bool is_candidate_extension(const header_link& link) const NOEXCEPT;
    bool is_confirmed_block(const header_link& link) const NOEXCEPT;
    bool is_confirmed_tx(const tx_link& link) const NOEXCEPT;
    bool is_confirmed_input(const ins_link& link) const NOEXCEPT;
    bool is_confirmed_output(const output_link& link) const NOEXCEPT;
    bool is_confirmed_all_prevouts(const tx_link& link) const NOEXCEPT;
    bool is_confirmed_spent(const output_link& link) const NOEXCEPT;

    /// Spent by a confirmed or confirmable tx.
    bool is_spent(const output_link& link) const NOEXCEPT;
    bool is_spent(const point& prevout) const NOEXCEPT;

    /// Height index not used by these.
    bool is_strong_tx(const tx_link& link) const NOEXCEPT;
    bool is_strong_block(const header_link& link) const NOEXCEPT;
    bool is_unconfirmable(const header_link& link) const NOEXCEPT;

    /// Consensus.
    /// -----------------------------------------------------------------------
    /// Used in consensus confirmation.

    code block_confirmable(const header_link& link) const NOEXCEPT;

    bool set_strong(const header_link& link) NOEXCEPT;
    bool set_unstrong(const header_link& link) NOEXCEPT;
    bool set_prevouts(const header_link& link, const block& block) NOEXCEPT;
    bool set_prevouts(const header_link& link, const prevout_spends& spends,
        const tx_links& conflicts) NOEXCEPT;
    bool is_cached_prevouts(const header_link& link) const NOEXCEPT;

    bool get_branch(header_states& branch, const hash_digest& hash) const NOEXCEPT;
    bool get_work(uint256_t& work, const header_states& states) const NOEXCEPT;
    bool get_strong_branch(bool& strong, const uint256_t& branch_work,
        size_t branch_point, bool tie=false) const NOEXCEPT;
    bool get_strong_fork(bool& strong, const uint256_t& fork_work,
        size_t fork_point, bool tie=false) const NOEXCEPT;

    /// Wire-encoded prevouts of each spend of block (in block order), with
    /// spends and conflicts for set_prevouts. False if any missing.
    bool get_block_prevouts(data_chunk& prevouts, prevout_spends& spends,
        tx_links& conflicts, const header_link& link) const NOEXCEPT;

    /// Height indexation.
    /// -----------------------------------------------------------------------

    size_t get_candidate_size() const NOEXCEPT;
    size_t get_candidate_size(size_t top) const NOEXCEPT;
    size_t get_confirmed_size() const NOEXCEPT;
    size_t get_confirmed_size(size_t top) const NOEXCEPT;

    hashes get_candidate_hashes(const heights& heights) const NOEXCEPT;
    hashes get_confirmed_hashes(const heights& heights) const NOEXCEPT;
    hashes get_confirmed_hashes(size_t first, size_t count) const NOEXCEPT;
    header_links get_confirmed_headers(size_t first,
        size_t limit) const NOEXCEPT;

    height_link get_confirmed_height(const header_link& link) const NOEXCEPT;
    header_links get_confirmed_fork(const header_link& fork) const NOEXCEPT;
    header_links get_candidate_fork(size_t& fork_point) const NOEXCEPT;
    header_states get_validated_fork(size_t& fork_point) const NOEXCEPT;

    bool initialize(const block& genesis) NOEXCEPT;
    bool push_candidate(const header_link& link) NOEXCEPT;
    bool push_confirmed(const header_link& link, bool strong) NOEXCEPT;
    bool pop_candidate() NOEXCEPT;
    bool pop_confirmed() NOEXCEPT;

    /// Populate message payloads from locator.
    headers get_headers(const hashes& locator, const hash_digest& stop,
        size_t limit) const NOEXCEPT;
    hashes get_blocks(const hashes& locator, const hash_digest& stop,
        size_t limit) const NOEXCEPT;

    /// Get descending list of ancestry starting with descendant (inclusive).
    bool get_ancestry(header_links& ancestry, const header_link& descendant,
        size_t count) const NOEXCEPT;

    /// Ascending height of lowest tx link for block at or above each height.
    bool get_thresholds(thresholds& out, const header_link& top) const NOEXCEPT;

    /// Lowest tx link for block at or above start (height, or median time
    /// past at or above locktime threshold), terminal if above thresholds.
    tx_link get_threshold(const thresholds& table, size_t start) const NOEXCEPT;

    /// Lowest confirmed height with median time past at or above time.
    bool get_mtp_height(size_t& out, size_t time) const NOEXCEPT;

    /// Address.
    /// -----------------------------------------------------------------------

    /// Native queries (outpoints, deduped, arbitrary sort).
    code get_unconfirmed_unspent_outpoints(const stopper& cancel,
        outpoints& out, const hash_digest& key, size_t limit,
        bool turbo=false) const NOEXCEPT;
    code get_confirmed_unspent_outpoints(const stopper& cancel, outpoints& out,
        const hash_digest& key, size_t limit, bool turbo=false) const NOEXCEPT;
    code get_minimum_unspent_outpoints(const stopper& cancel, outpoints& out,
        const hash_digest& key, uint64_t value, size_t limit,
        bool turbo=false) const NOEXCEPT;
    code get_address_outpoints(const stopper& cancel, outpoints& out,
        const hash_digest& key, size_t limit, bool turbo=false) const NOEXCEPT;

    /// Electrum queries (histories, deduped, electrum sort).
    code get_unconfirmed_history(const stopper& cancel, histories& out,
        const hash_digest& key, size_t limit=max_size_t,
        bool turbo=false) const NOEXCEPT;
    code get_confirmed_history(const stopper& cancel, height_link& cursor,
        histories& out, const hash_digest& key, size_t limit=max_size_t,
        bool turbo=false) const NOEXCEPT;
    code get_history(const stopper& cancel, height_link& cursor,
        histories& out, const hash_digest& key, size_t limit=max_size_t,
        bool turbo=false) const NOEXCEPT;

    /// Electrum queries (unspent_outputs, deduped, electrum sort).
    code get_unconfirmed_unspent(const stopper& cancel, unspent_outputs& out,
        const hash_digest& key, size_t limit, bool turbo=false) const NOEXCEPT;
    code get_confirmed_unspent(const stopper& cancel, unspent_outputs& out,
        const hash_digest& key, size_t limit, bool turbo=false) const NOEXCEPT;
    code get_unspent(const stopper& cancel, unspent_outputs& out,
        const hash_digest& key, size_t limit, bool turbo=false) const NOEXCEPT;

    /// Value of confirmed outputs not spent by a confirmed tx.
    code get_confirmed_balance(const stopper& cancel, uint64_t& out,
        const hash_digest& key, size_t limit, bool turbo=false) const NOEXCEPT;

    /// Confirmed totals, and receipts with a confirmable tx or spender.
    code get_address_totals(const stopper& cancel, address_totals& confirmed,
        pool_receipts& unconfirmed, const hash_digest& key,
        size_t limit) const NOEXCEPT;

    /// History queries.
    history get_tx_history(const tx_link& link, size_t start=zero,
        size_t end=max_size_t) const NOEXCEPT;
    history get_tx_confirmed_history(const tx_link& link, size_t start=zero,
        size_t end=max_size_t) const NOEXCEPT;
    history get_tx_unconfirmed_history(const tx_link& link) const NOEXCEPT;

    histories get_spenders_history(const point& prevout) const NOEXCEPT;
    histories get_spenders_history(const hash_digest& key,
        uint32_t index) const NOEXCEPT;

    /// Confirmed txs at heights [start, end] that fund or spend key's outputs.
    code get_confirmed_touches(const stopper& cancel, touches& out,
        const hash_digest& key, size_t start=zero, size_t end=max_size_t,
        size_t limit=max_size_t, bool turbo=false) const NOEXCEPT;

    /// Confirmed txs at heights [start, end] that spend the prevout.
    code get_confirmed_touches(touches& out, const point& prevout,
        size_t start=zero, size_t end=max_size_t) const NOEXCEPT;

    /// Unspent queries.
    unspent_output get_tx_unspent(const output_link& link) const NOEXCEPT;
    unspent_output get_tx_confirmed_unspent(const output_link& link) const NOEXCEPT;
    unspent_output get_tx_unconfirmed_unspent(const output_link& link) const NOEXCEPT;

    /// Filters.
    /// -----------------------------------------------------------------------

    bool is_filtered_body(const header_link& link) const NOEXCEPT;
    bool get_filter_body(filter& out, const header_link& link) const NOEXCEPT;

    bool is_filtered_head(const header_link& link) const NOEXCEPT;
    bool get_filter_head(hash_digest& out, const header_link& link) const NOEXCEPT;
    bool get_filter_hash(hash_digest& out, const header_link& link) const NOEXCEPT;
    bool get_filter_hashes(hashes& filter_hashes, hash_digest& previous_header,
        const header_link& stop_link, size_t count) const NOEXCEPT;
    bool get_filter_heads(hashes& filter_heads, size_t stop_height,
        size_t interval) const NOEXCEPT;

    bool set_filter_body(const header_link& link, const block& block) NOEXCEPT;
    bool set_filter_body(const header_link& link, const block_view& block) NOEXCEPT;
    bool set_filter_body(const header_link& link, const filter& body) NOEXCEPT;
    bool set_filter_head(const header_link& link) NOEXCEPT;
    bool set_filter_head(const header_link& link, const hash_digest& head,
        const hash_digest& hash) NOEXCEPT;

    /// Unspent.
    /// -----------------------------------------------------------------------

    /// Coin amounts moved by block.
    code get_block_amounts(block_amounts& out,
        const header_link& link) const NOEXCEPT;

    /// Unspent output totals over branch (administrative scan).
    code get_unspent_totals(const stopper& cancel, unspent_totals& out,
        const header_links& branch, bool turbo=false) const NOEXCEPT;

    /// Unspent totals and bitcoind muhash set commitment (order invariant).
    code get_unspent_muhash(const stopper& cancel, unspent_totals& out,
        hash_digest& digest, const header_links& branch,
        bool turbo=false) const NOEXCEPT;

    /// Unspent totals and bitcoind serialized set commitment (canonical
    /// (txid, index) order, a serial stream).
    code get_unspent_serialized(const stopper& cancel, unspent_totals& out,
        hash_digest& digest, const header_links& branch,
        bool turbo=false) const NOEXCEPT;

    /// Unspent coins with scripts hashing to keys, and set size.
    code get_unspent_matches(const stopper& cancel, unspent_coins& out,
        size_t& txouts, const std::unordered_set<hash_digest>& keys,
        const header_links& branch, bool turbo=false) const NOEXCEPT;

    /// Block is a bip30 exception (duplicated coinbase, if configured).
    bool is_bip30_exception(bool& out,
        const header_link& link) const NOEXCEPT;

protected:
    /// Network
    /// -----------------------------------------------------------------------

    /// Height of highest confirmed block (assumes locator descending).
    size_t get_locator_start(const hashes& locator) const NOEXCEPT;

    /// Height of highest confirmed block (assumes locator descending).
    span get_locator_span(const hashes& locator, const hash_digest& stop,
        size_t limit, bool inclusive) const NOEXCEPT;

    /// Support unassociated gathering.
    bool get_unassociated(association& out,
        const header_link& link) const NOEXCEPT;

    /// Translate.
    /// -----------------------------------------------------------------------
    header_link to_block(const tx_link& link) const NOEXCEPT;
    header_link to_block(const memory& strong,
        const tx_link& link) const NOEXCEPT;
    header_link find_strong(const memory& strong,
        const tx_link& link) const NOEXCEPT;
    uint32_t to_input_index(const tx_link& parent_fk,
        const ins_link& point_fk) const NOEXCEPT;
    uint32_t to_output_index(const tx_link& parent_fk,
        const output_link& output_fk) const NOEXCEPT;

    /// Objects.
    /// -----------------------------------------------------------------------

    bool get_outputs_total_value(uint64_t& out,
        const output_links& links) const NOEXCEPT;

    /// Pool.
    /// -----------------------------------------------------------------------

    /// Accessors held across spans over pool columns and index heads.
    struct pool_guards
    {
        memory pool{};
        memory pool_index{};
        memory spends_index{};
    };

    /// Archived spender of a point and offset of its spending input.
    struct point_spender
    {
        tx_link::integer tx{};
        system::pool::algorithm::link_t offset{};
    };
    using point_spenders = std::vector<point_spender>;

    tx_link to_pool_tx(const memory& pool,
        const pool_link& link) const NOEXCEPT;
    tx_link to_pool_tx(const pool_link& link) const NOEXCEPT;
    bool get_pooled_fee(uint64_t& out, const tx_link& link) const NOEXCEPT;
    bool get_pooled_fee(uint64_t& fee, size_t& height,
        const tx_link& link) const NOEXCEPT;
    bool get_pooled_fee(uint64_t& fee, size_t& weight, size_t& height,
        const tx_link& link) const NOEXCEPT;
    hash_digest get_pooled_wtxid(const table::pool::link& link) const NOEXCEPT;

    /// Table columns and heads as spans (guards held).
    bool get_pool_columns(system::pool::algorithm::columns_t& out,
        pool_guards& guards) const NOEXCEPT;

    /// A new projection, its leaves chosen at cutoff rate.
    void set_pool_resolution(pool_projection& projection,
        const system::pool::algorithm::columns_t& columns, uint64_t cutoff,
        uint32_t bytes_per_sigop, size_t maximum_outcomes) const NOEXCEPT;

    /// Index of each pooled row in range (cell and children head).
    bool set_pool_rows(system::pool::algorithm::link_t begin,
        system::pool::algorithm::link_t end) NOEXCEPT;

    /// Index of a pooled row's inputs (parent rows and ring mates).
    bool set_pool_links(system::pool::algorithm::link_t start,
        const pool_links& parents, const pool_links& mates) NOEXCEPT;

    /// Pool tx at a new row, its spenders not yet considered.
    bool set_pool_row(const tx_link& link, const transaction& tx,
        const context& ctx, uint32_t time, size_t sigops) NOEXCEPT;

    /// Purge pooled spenders of txs and theirs, and txs if inclusive, by row.
    bool set_pool_purged(tx_links& out, const tx_links& links,
        bool inclusive) NOEXCEPT;

    /// Context, time and sigops stored for pooled tx.
    bool get_pool_stored(context& ctx, uint32_t& time, size_t& sigops,
        const tx_link& link) const NOEXCEPT;

    /// Pool again each purged tx, in order, stored context and sigops amended.
    using pool_amender = std::function<void(context&, size_t&,
        const tx_link&)>;
    bool set_pool_repooled(const tx_links& purged,
        const pool_amender& amend) NOEXCEPT;

    /// Archived spenders of point other than self, and if confirmed spent.
    void get_point_spenders(point_spenders& out, bool& conflicted,
        const point& point, const tx_link& self, bool archived) const NOEXCEPT;

    /// Input of a pooled spender below bound.
    bool get_pooled_spender(system::pool::algorithm::link_t& out,
        const memory& pool, const point_spenders& spenders,
        system::pool::algorithm::link_t bound=system::pool::algorithm::none)
        const NOEXCEPT;

    /// Archived spenders of points spent by txs (txs among them).
    bool get_pool_conflicts(tx_links& out, const tx_links& txs) const NOEXCEPT;

    /// A point of tx is spent by a confirmed tx other than itself.
    bool is_pool_conflicted(bool& out, const tx_link& link) const NOEXCEPT;

    /// Confirmable ancestors or descendants of tx (excluding tx).
    tx_links to_confirmable_relatives(const tx_link& link,
        bool ancestors) const NOEXCEPT;

    /// Totals of tx with its confirmable ancestors or descendants.
    bool get_confirmable_totals(fee_totals& out, const tx_link& link,
        bool ancestors) const NOEXCEPT;

    /// Setters.
    /// -----------------------------------------------------------------------
    bool set_block_state(const header_link& link,
        block_state flags) NOEXCEPT;

    /// Confirm.
    /// -----------------------------------------------------------------------
    bool is_confirmed_unspent(const output_link& link) const NOEXCEPT;
    bool is_unconfirmed_unspent(const output_link& link) const NOEXCEPT;

    /// Consensus.
    /// -----------------------------------------------------------------------

    /// Called by block_confirmable (populate and check double spends).
    system::error::transaction_error_t spendable(const memory& strong,
        const point_set::point& point, uint32_t version,
        const context& ctx) const NOEXCEPT;

    /// Called by block_confirmable (populate and check double spends).
    code get_prevouts(point_sets& sets, size_t points,
        const header_link& link) const NOEXCEPT;

    /// Called by validate_pooled.
    code get_pooled_block(pooled_block& out, const header_link& link,
        const context& ctx) const NOEXCEPT;
    code check_pooled_block(pooled_block& block) const NOEXCEPT;
    code accept_pooled_block(const pooled_block& block,
        const header_link& link, const chain_context& ctx,
        size_t subsidy_interval, uint64_t initial_subsidy,
        const system::chain::script& challenge) const NOEXCEPT;

    /// Called by get_compact_links.
    bool get_compact_matches(compact_matches& out,
        const std::unordered_map<short_id, size_t>& positions,
        const system::siphash_key& key) const NOEXCEPT;

    /// Support set_strong and set_unstrong writers.
    bool set_strong(const header_link& link, const tx_links& fks,
        bool positive) NOEXCEPT;

    /// Get all tx links for any point of block that is also in duplicate table.
    bool get_doubles(tx_links& out, const block& block) const NOEXCEPT;
    bool get_doubles(tx_links& out, const point& point) const NOEXCEPT;

    /// Context.
    /// -----------------------------------------------------------------------

    /// any blocks
    bool populate_bits(chain_state::data& data,
        const chain_state::map& map, header_link link) const NOEXCEPT;
    bool populate_versions(chain_state::data& data,
        const chain_state::map& map, header_link link) const NOEXCEPT;
    bool populate_timestamps(chain_state::data& data,
        const chain_state::map& map, header_link link) const NOEXCEPT;
    bool populate_retarget(chain_state::data& data,
        const chain_state::map& map, header_link link) const NOEXCEPT;
    bool populate_signal(chain_state::data::signal& signal,
        const chain_state::map::signal& map, size_t height,
        const header_links& branch) const NOEXCEPT;
    bool populate_signals(chain_state::data& data,
        const chain_state::map& map, header_link link) const NOEXCEPT;
    bool populate_work(chain_state::data& data,
        header_link link) const NOEXCEPT;
    bool populate_all(chain_state::data& data,
        const system::settings& settings, const header_link& link,
        size_t height) const NOEXCEPT;

    /// candidate blocks
    bool populate_candidate_bits(chain_state::data& data,
        const chain_state::map& map, const header& header) const NOEXCEPT;
    bool populate_candidate_versions(chain_state::data& data,
        const chain_state::map& map, const header& header) const NOEXCEPT;
    bool populate_candidate_timestamps(chain_state::data& data,
        const chain_state::map& map, const header& header) const NOEXCEPT;
    bool populate_candidate_retarget(chain_state::data& data,
        const chain_state::map& map, const header& header) const NOEXCEPT;
    bool populate_candidate_work(chain_state::data& data,
        const header& header) const NOEXCEPT;
    bool populate_candidate_all(chain_state::data& data,
        const system::settings& settings, const header& header,
        const header_link& link, size_t height) const NOEXCEPT;

    /// Bypasses and only asserts coinbase guard (internal use).
    bool populate_with_metadata_(const transaction& tx, bool chain,
        bool pool) const NOEXCEPT;

    /// Merkle
    /// -----------------------------------------------------------------------

    /// merkle related utilities
    static hash_digest partial_subroot(hashes&& tree, size_t span) NOEXCEPT;
    static void merge_merkle(hashes& path, hashes&& leaves, size_t first,
        size_t lift) NOEXCEPT;
    static positions merkle_branch(size_t leaf, size_t leaves,
        bool compress=false) NOEXCEPT;

    /// merkle related configuration
    size_t interval_depth() const NOEXCEPT;
    size_t initialize_span() const NOEXCEPT;

    hash_option get_confirmed_interval(size_t height) const NOEXCEPT;
    hash_option create_interval(header_link link, size_t height) const NOEXCEPT;
    code get_merkle_subroots(hashes& roots, size_t waypoint) const NOEXCEPT;
    code get_merkle_proof(hashes& proof, hashes roots, size_t target,
        size_t waypoint) const NOEXCEPT;

    /// Writers
    /// -----------------------------------------------------------------------

    /// Set tx into allocated tx row, caller must hold transactor.
    code set_code(const tx_link& tx_fk, const transaction& tx,
        bool bypass, bool prune) NOEXCEPT;

    /// Associate txs to header, caller must hold transactor.
    code set_txs(const header_link& key, tx_links&& links, size_t light,
        size_t heavy, hash_option&& interval, bool strong,
        bool pruned) NOEXCEPT;

    /// Advance row to first row linked above floor, an unpublished row
    /// lowering last to itself (row at or past which rows are unknown).
    void seek_scan_start(size_t& row, size_t& last,
        tx_link::integer floor) const NOEXCEPT;

    /// Set silent payment records of block's selected txs and its scanned
    /// state, or of tx.
    template <typename Block>
    bool set_silent_(const header_link& link, const Block& block,
        size_t count) NOEXCEPT;
    template <typename Transaction>
    bool set_silent_(const tx_link& link, const Transaction& tx) NOEXCEPT;

    /// Write scan records, caller must hold transactor.
    bool put_scan_(const system::wallet::silent_payment::rows& rows,
        const std::span<const tx_link::integer>& links) NOEXCEPT;

    /// Block's tx is indexed unless linked below its coinbase and pooled.
    bool is_silent_selected(const tx_link& link,
        const tx_link& coinbase) const NOEXCEPT;

    /// Tx confirmed at height is outside heights/mtps [start, stop].
    bool is_silent_cut(const tx_link& link, size_t height, size_t start,
        size_t stop, bool time) const NOEXCEPT;

    /// Wire prevouts of spends of block's selected txs, where silent selects
    /// silent payment eligible txs, otherwise all.
    bool get_prevouts_(data_chunk& prevouts, std::vector<bool>& selected,
        const header_link& link, const block_view& block,
        bool silent) const NOEXCEPT;

    /// Mark blocks of bank's presilent table scanned.
    bool set_scanned_(bool bank) NOEXCEPT;

    /// Commit silent payment batch rows of a block's selected txs.
    template <typename Block>
    bool set_silents_(size_t& count, const header_link& link,
        const Block& block, size_t txs, bool bank) NOEXCEPT;

    /// Pooling.
    /// -----------------------------------------------------------------------
    /// Archived link of pooled duplicate of tx, or terminal.
    tx_link to_pooled(const transaction& tx) const NOEXCEPT;
    tx_link to_pooled(const transaction_view& tx) const NOEXCEPT;
    bool is_size_match(table::transaction::record& out, const tx_link& link,
        size_t inputs, size_t light, size_t heavy) const NOEXCEPT;

    /// Block write batching (all rows preallocated, all accessors held).
    /// -----------------------------------------------------------------------

    /// Per-table accessors, each holds a shared lock on its storage remap.
    struct accessors
    {
        memory input;
        memory output;
        memory ins;
        memory outs;
        memory tx;
    };

    /// Per-tx allocated table links (bases advanced by block writer).
    struct allocation
    {
        tx_link tx_fk;
        input_link in_fk;
        output_link out_fk;
        ins_link ins_fk;
        outs_link outs_fk;
    };

    code set_code(std::vector<point>& twins, const accessors& ptrs,
        const allocation& fks,const transaction_view& tx, bool bypass,
        bool prune) NOEXCEPT;

    /// Wire reading (all accessors held across txs read).
    /// -----------------------------------------------------------------------

    /// Per-table accessors, each holds a shared lock on its storage remap.
    struct wire_accessors
    {
        memory tx;
        memory ins;
        memory puts;
        memory input;
        memory output;
    };

    wire_accessors get_wire_accessors() const NOEXCEPT;
    bool get_wire_input(bytewriter& sink, const memory& ins,
        const memory& input, const ins_link& link) const NOEXCEPT;
    bool get_wire_output(bytewriter& sink, const memory& output,
        const output_link& link) const NOEXCEPT;
    bool get_wire_witness(bytewriter& sink, const memory& input,
        const ins_link& link) const NOEXCEPT;
    bool get_wire_tx(bytewriter& sink, const wire_accessors& ptrs,
        const tx_link& link, bool witness) const NOEXCEPT;
    bool get_wire_block(bytewriter& sink, const wire_accessors& ptrs,
        const header_link& link, const tx_links& txs,
        bool witness) const NOEXCEPT;
    bool page_in(bool& admitted,
        const std::span<const system::data_slab>& regions) const NOEXCEPT;
    void page_wire_regions(bool& admitted, const wire_accessors& ptrs,
        const tx_links& txs) const NOEXCEPT;
    void page_wire_block(const wire_accessors& ptrs,
        const tx_links& txs) const NOEXCEPT;

    /// History.
    /// -----------------------------------------------------------------------

    history get_tx_history(hash_digest&& key, const tx_link& link,
        size_t start, size_t end) const NOEXCEPT;
    history get_tx_confirmed_history(hash_digest&& key, const tx_link& link,
        size_t start, size_t end) const NOEXCEPT;
    history get_tx_unconfirmed_history(hash_digest&& key,
        const tx_link& link) const NOEXCEPT;
    code get_address_txs(const stopper& cancel, tx_links& out,
        const hash_digest& key, size_t limit, bool turbo) const NOEXCEPT;
    bool push_confirmed_touch(touches& out, const tx_link& link, size_t start,
        size_t end, bool funds) const NOEXCEPT;

private:
    // This value should never be read, but may be useful in debugging.
    static constexpr uint32_t unspecified_timestamp = max_uint32;

    // Minimum elements per parallel task for single-read transforms.
    static constexpr size_t parallel_floor = 32;

    // Fewest pool records hashed by one task of compact short id scan.
    static constexpr size_t short_id_minimum_records = system::power2(10u);

    // Chain objects.
    template <typename Bool>
    static bool push_bool(std::vector<Bool>& stack,
        const Bool& element) NOEXCEPT;
    template <typename Functor>
    static code parallel_outpoint_transform(const stopper& cancel, bool turbo,
        outpoints& out, const output_links& links, Functor&& functor) NOEXCEPT;
    template <typename Functor>
    static code parallel_history_transform(const stopper& cancel, bool turbo,
        histories& out, const tx_links& links, Functor&& functor) NOEXCEPT;
    template <typename Functor>
    static code parallel_unspent_transform(const stopper& cancel, bool turbo,
        unspent_outputs& out, const output_links& outs, Functor&& functor) NOEXCEPT;

    static point::cptr make_point(hash_digest&& hash,
        uint32_t index) NOEXCEPT;


    // Not thread safe.
    size_t get_fork_() const NOEXCEPT;

    // These are thread safe.
    mutable std::shared_mutex candidate_reorganization_mutex_{};
    mutable std::shared_mutex confirmed_reorganization_mutex_{};
    mutable std::atomic<size_t> span_{};
    mutable std::counting_semaphore<> cold_reads_;
    Store& store_;
};

} // namespace database
} // namespace libbitcoin

#define TEMPLATE template <typename Store>
#define CLASS query<Store>

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

#include <bitcoin/database/impl/query/address/address_balance.ipp>
#include <bitcoin/database/impl/query/address/address_history.ipp>
#include <bitcoin/database/impl/query/address/address_outpoints.ipp>
#include <bitcoin/database/impl/query/address/address_unspent.ipp>

#include <bitcoin/database/impl/query/archive/chain_reader.ipp>
#include <bitcoin/database/impl/query/archive/chain_writer.ipp>
#include <bitcoin/database/impl/query/archive/wire_reader.ipp>
#include <bitcoin/database/impl/query/archive/wire_writer.ipp>

#include <bitcoin/database/impl/query/batch/ecdsa.ipp>
#include <bitcoin/database/impl/query/batch/prevalid.ipp>
#include <bitcoin/database/impl/query/batch/schnorr.ipp>
#include <bitcoin/database/impl/query/batch/silent.ipp>

#include <bitcoin/database/impl/query/consensus/consensus_block.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_chain_state.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_compact.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_forks.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_populate.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_prevouts.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_states.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_strong.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_transaction.ipp>
#include <bitcoin/database/impl/query/consensus/consensus_work.ipp>

#include <bitcoin/database/impl/query/navigate/navigate_arraymap.ipp>
#include <bitcoin/database/impl/query/navigate/navigate_forward.ipp>
#include <bitcoin/database/impl/query/navigate/navigate_hashmap.ipp>
#include <bitcoin/database/impl/query/navigate/navigate_natural.ipp>
#include <bitcoin/database/impl/query/navigate/navigate_reverse.ipp>

#include <bitcoin/database/impl/query/pool/pool_confirmable.ipp>
#include <bitcoin/database/impl/query/pool/pool_coverage.ipp>
#include <bitcoin/database/impl/query/pool/pool_estimate.ipp>
#include <bitcoin/database/impl/query/pool/pool_index.ipp>
#include <bitcoin/database/impl/query/pool/pool_reader.ipp>
#include <bitcoin/database/impl/query/pool/pool_suffice.ipp>
#include <bitcoin/database/impl/query/pool/pool_template.ipp>
#include <bitcoin/database/impl/query/pool/pool_writer.ipp>

#include <bitcoin/database/impl/query/amounts.ipp>
#include <bitcoin/database/impl/query/confirmed.ipp>
#include <bitcoin/database/impl/query/envelope_state.ipp>
#include <bitcoin/database/impl/query/extent.ipp>
#include <bitcoin/database/impl/query/fee_rate.ipp>
#include <bitcoin/database/impl/query/filters.ipp>
#include <bitcoin/database/impl/query/height.ipp>
#include <bitcoin/database/impl/query/initialize.ipp>
#include <bitcoin/database/impl/query/locator.ipp>
#include <bitcoin/database/impl/query/merkle.ipp>
#include <bitcoin/database/impl/query/properties_block.ipp>
#include <bitcoin/database/impl/query/properties_tx.ipp>
#include <bitcoin/database/impl/query/query.ipp>
#include <bitcoin/database/impl/query/sequences.ipp>
#include <bitcoin/database/impl/query/sizes.ipp>
#include <bitcoin/database/impl/query/unspent.ipp>

BC_POP_WARNING()

#undef CLASS
#undef TEMPLATE

#endif
