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
#ifndef LIBBITCOIN_DATABASE_STORE_HPP
#define LIBBITCOIN_DATABASE_STORE_HPP

#include <atomic>
#include <filesystem>
#include <shared_mutex>
#include <unordered_map>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/locks/locks.hpp>
#include <bitcoin/database/settings.hpp>
#include <bitcoin/database/tables/tables.hpp>
#include <bitcoin/database/types/types.hpp>

namespace libbitcoin {
namespace database {

/// Store and query interface are primary products of database.
/// Store provides implementation support for public query interface.
/// Query provides query interface implementation over store.
/// Event handlers invoked synchronously, providing progress.
template <template <size_t...> class Storage>
class store
{
public:
    DELETE_COPY_MOVE_DESTRUCT(store);

    typedef std::function<void(event_t, table_t)> event_handler;
    typedef std::function<void(const code&, table_t)> error_handler;
    typedef std::shared_lock<std::shared_timed_mutex> transactor;

    /// Event and table names, useful for internal logging.
    using event_map = std::unordered_map<event_t, std::string>;
    using table_map = std::unordered_map<table_t, std::string>;
    static const event_map events;
    static const table_map tables;

    /// Rows of a table processed between advance_table events of a long step.
    static constexpr size_t progress_interval = 100'000;

    /// Construct a store from settings.
    store(const settings& config) NOEXCEPT;

    /// Methods.
    /// -----------------------------------------------------------------------

    /// Create the set of empty files.
    code create(const event_handler& handler) NOEXCEPT;

    /// Open and load the set of tables, compact the pool, set locks.
    code open(const event_handler& handler) NOEXCEPT;

    /// Migrate to the compiled schema, returning the stored schema (closed).
    code migrate(system::config::version& original,
        const database::envelope& configured,
        const event_handler& handler) NOEXCEPT;

    /// Bring stored soft forks to those configured (from loaded, leaves loaded).
    code reconfigure(const system::settings& configured,
        const event_handler& handler) NOEXCEPT;

    /// Trim cache tables (from loaded, leaves loaded).
    code trim(const event_handler& handler) NOEXCEPT;

    /// Compact pool if its top lags confirmed (from loaded, leaves loaded).
    code compact(const event_handler& handler) NOEXCEPT;

    /// As above if ratio percent are dropped, out pass and old rows of kept.
    code compact(bool& compacted, pool_links& out, size_t ratio,
        const event_handler& handler) NOEXCEPT;

    /// Drop the rows of inactive rigs and all but the newest limit shares.
    code compact_rigs(bool& compacted, size_t limit,
        const event_handler& handler) NOEXCEPT;

    /// Snapshot the set of tables (from loaded, leaves loaded).
    code snapshot(const event_handler& handler, bool trim=false) NOEXCEPT;

    /// Restore the most recent snapshot (from closed, leaves loaded).
    code restore(const event_handler& handler) NOEXCEPT;

    /// Continue from a disk full condition (from unloaded, leaves loaded).
    code reload(const event_handler& handler) NOEXCEPT;

    /// Dump all error/full conditions to handler.
    void report(const error_handler& handler) const NOEXCEPT;

    /// Unload and close the set of tables, clear locks.
    code close(const event_handler& handler) NOEXCEPT;

    /// Context.
    /// -----------------------------------------------------------------------

    /// Allows full throttle concurrent query execution (may use 100% CPU).
    bool turbo() const NOEXCEPT;

    /// Minimum transactions for a silent payment scan on gpu.
    size_t gpu_scan_minimum() const NOEXCEPT;

    /// Mark blocks as unconfirmable (disorganize vs. stall), configuration.
    bool mark_unconfirmable() const NOEXCEPT;

    /// Depth of electrum merkle tree interval caching upon store creation.
    uint8_t interval_depth() const NOEXCEPT;

    /// Fee rate on space when resolving pool conflicts (satoshis per vkb).
    uint64_t cutoff_rate() const NOEXCEPT;

    /// Maximum pool conflict outcomes enumerated for a component.
    size_t maximum_outcomes() const NOEXCEPT;

    /// Virtual bytes charged per signature operation of a pooled tx.
    uint32_t bytes_per_sigop() const NOEXCEPT;

    /// Maximum ancestor depth of a block template chunk.
    size_t maximum_chunk_depth() const NOEXCEPT;

    /// Percentage of pool rows a compaction would drop that triggers it.
    size_t compactor_ratio() const NOEXCEPT;

    /// Settings envelope stored at store creation.
    const database::envelope& get_envelope() const NOEXCEPT;

    /// Read the stored envelope without opening the store.
    code read_envelope(database::envelope& stored) NOEXCEPT;

    /// Determine if the store is non-empty/initialized.
    bool is_dirty() const NOEXCEPT;
    void set_dirty() NOEXCEPT;

    /// Determine if the store pools unconfirmed transactions.
    bool is_pooling() const NOEXCEPT;
    void set_pooling() NOEXCEPT;

    /// Scan table row count and tx table count when pooling was latched.
    size_t get_scan_frontier() const NOEXCEPT;
    size_t get_latch_tx() const NOEXCEPT;

    /// Last block applied to pool, terminal if none (set under transactor).
    header_link get_pool_top() const NOEXCEPT;
    bool set_pool_top(const header_link& link) NOEXCEPT;

    /// Fork activation slot, flags activated together and their header.
    database::envelope::activation get_activation(size_t index) const NOEXCEPT;
    bool set_activation(size_t index, uint32_t flags,
        const header_link& link) NOEXCEPT;

    /// A fault locked store does not open or restore.
    bool is_fault_locked() const NOEXCEPT;
    bool set_fault_lock() NOEXCEPT;

    /// Get first fault code or error::success.
    code get_fault() const NOEXCEPT;

    /// Get the space required to clear the disk full condition.
    size_t get_space() const NOEXCEPT;

    /// Get a transactor object.
    transactor get_transactor() NOEXCEPT;

    /// Batch tables of a bank.
    table::ecdsa<Storage>& ecdsa_bank(bool bank) NOEXCEPT;
    table::schnorr<Storage>& schnorr_bank(bool bank) NOEXCEPT;
    table::silent<Storage>& silent_bank(bool bank) NOEXCEPT;
    table::silent_prefix& silent_prefix_bank(bool bank) NOEXCEPT;
    table::prevalid& prevalid_bank(bool bank) NOEXCEPT;
    table::presilent& presilent_bank(bool bank) NOEXCEPT;

    /// Reevaluate currency (called by chain writes).
    void evaluate_currency() NOEXCEPT;

protected:
    using path = std::filesystem::path;
    using activation_link = std::atomic<header_link::integer>;
    static constexpr auto activation_count =
        database::envelope::activation_count;

    /// Method helpers.
    code create_load(const event_handler& handler) NOEXCEPT;
    code open_load(const event_handler& handler) NOEXCEPT;
    code unload_close(const event_handler& handler) NOEXCEPT;

    /// Envelope helpers.
    bool get_schema(system::config::version& schema) const NOEXCEPT;
    code load_schema() NOEXCEPT;
    code load_envelope() NOEXCEPT;
    code read_snapshot(database::envelope& stored) NOEXCEPT;
    void store_envelope(code& ec) NOEXCEPT;
    code put_envelope(const database::envelope& stored) NOEXCEPT;

    /// Snapshot helpers.
    code backup(const event_handler& handler, bool trim=false) NOEXCEPT;
    code dump(const path& folder, const event_handler& handler) NOEXCEPT;
    code purge_snapshots() NOEXCEPT;

    /// Migration helpers (envelope loaded).
    bool read_migrated(database::envelope& out, system::data_chunk data,
        const database::envelope& configured) NOEXCEPT;
    code migrate_4_0_30_to_4_0_31(database::envelope& stored,
        const database::envelope& configured,
        const event_handler& handler) NOEXCEPT;
    code migrate_4_0_31_to_4_0_32(database::envelope& stored,
        const database::envelope& configured) NOEXCEPT;
    code migrate_4_0_32_to_4_0_33(const event_handler& handler) NOEXCEPT;
    code migrate_4_0_34_to_4_0_35(database::envelope& stored,
        const database::envelope& configured,
        const event_handler& handler) NOEXCEPT;
    code migrate_4_0_42_to_4_0_43(database::envelope& stored,
        const database::envelope& configured,
        const event_handler& handler) NOEXCEPT;
    code recreate_rig_tables(database::envelope& stored,
        const database::envelope& configured,
        const event_handler& handler) NOEXCEPT;
    code recreate_pool(database::envelope& stored,
        const database::envelope& configured,
        const event_handler& handler) NOEXCEPT;
    code get_pruned(bool& pruned,
        const table::transaction::record& record) const NOEXCEPT;

    /// A header by the rules it gains and loses, failed if it or an ancestor
    /// does not satisfy a rule gained.
    struct reflag
    {
        header_link::integer link;
        uint32_t gained;
        uint32_t lost;
        bool failed;
    };

    /// A candidate header by the rules activated and deactivated at it.
    struct reactivation
    {
        header_link::integer link;
        uint32_t gained;
        uint32_t lost;
    };

    using reflags = std::vector<reflag>;
    using activations = std::vector<reactivation>;

    /// Reconfigure helpers (store loaded).
    code evaluate_forks(reflags& out, activations& activated,
        const system::settings& bitcoin, uint32_t added, uint32_t removed,
        const event_handler& handler) NOEXCEPT;
    code apply_forks(const reflags& changes, const activations& activated,
        uint32_t added, uint32_t removed,
        const event_handler& handler) NOEXCEPT;

    /// A retained pool record, by its row and spends.
    struct retention
    {
        pool_link::integer row;
        table::spends::link::integer spends_fk;
        uint32_t inputs;
    };

    using retentions = std::vector<retention>;

    /// Move the rows kept (ascending) down to rows from zero (compact_rigs
    /// helpers), each rig and worker committed to its head under its key.
    bool move_rigs(const rig_links& rows) NOEXCEPT;
    bool move_workers(const worker_links& rows) NOEXCEPT;
    bool move_shares(const share_links& rows) NOEXCEPT;

    /// Retain the pool records of txs that can yet confirm (compact helpers).
    bool retain_pool(retentions& out) NOEXCEPT;
    bool retain_cells(retentions& out) NOEXCEPT;
    pool_link::integer unretained_cells() const NOEXCEPT;
    bool is_retained(bool& out, const tx_link& link,
        const retentions& kept) NOEXCEPT;
    bool move_spends(retentions& keep) NOEXCEPT;
    bool move_pool(const retentions& keep) NOEXCEPT;
    bool index_pool() NOEXCEPT;

    /// Currency (coalesced with a recent top), reported to head storage.
    bool is_current() const NOEXCEPT;
    void set_current(bool current) NOEXCEPT;

    // This is thread safe.
    const settings& configuration_;

    // This is set at create/open and read-only thereafter.
    database::envelope envelope_{};

    // Top header age within which the store is current (two block intervals).
    static constexpr uint32_t currency_seconds = 1200;

    // This is thread safe.
    std::atomic_bool current_{};

    /// Archives.
    /// -----------------------------------------------------------------------
    // These are thread safe.

    // record hashmap
    Storage<one> header_head_;
    Storage<one> header_body_;

    // slab hashmap
    Storage<one> input_head_;
    Storage<one> input_body_;

    // blob
    Storage<one> output_head_;
    Storage<one> output_body_;

    // aggregate (point spine + sequence satellite)
    Storage<one> ins_head_;
    table::ins_storage<Storage> ins_body_;

    // aggregate (address spine + outs column), spine unbacked when disabled
    Storage<one> outs_head_;
    const std::unique_ptr<storage> outs_body_;

    // record hashmap
    Storage<one> tx_head_;
    Storage<one> tx_body_;

    // slab hashmap
    Storage<one> txs_head_;
    Storage<one> txs_body_;

    /// Indexes.
    /// -----------------------------------------------------------------------

    // headmap
    Storage<one> candidate_head_;

    // headmap
    Storage<one> confirmed_head_;

    // record hashmap
    Storage<one> strong_head_;
    Storage<one> scan_head_;
    table::scan_storage<Storage> scan_body_;
    Storage<one> scan_prefix_head_;
    Storage<one> scan_prefix_body_;

    /// Caches.
    /// -----------------------------------------------------------------------

    // aggregate
    Storage<one> ecdsa0_head_;
    table::ecdsa_storage<Storage> ecdsa0_body_;
    Storage<one> ecdsa1_head_;
    table::ecdsa_storage<Storage> ecdsa1_body_;

    // aggregate
    Storage<one> schnorr0_head_;
    table::schnorr_storage<Storage> schnorr0_body_;
    Storage<one> schnorr1_head_;
    table::schnorr_storage<Storage> schnorr1_body_;

    // aggregate
    Storage<one> silent0_head_;
    table::silent_storage<Storage> silent0_body_;
    Storage<one> silent1_head_;
    table::silent_storage<Storage> silent1_body_;
    Storage<one> silent0_prefix_head_;
    Storage<one> silent0_prefix_body_;
    Storage<one> silent1_prefix_head_;
    Storage<one> silent1_prefix_body_;

    // headmap slab
    Storage<one> envelope_head_;

    // blob arraymap
    Storage<one> duplicate_head_;
    Storage<one> duplicate_body_;

    // array
    Storage<one> prevalid0_head_;
    Storage<one> prevalid0_body_;
    Storage<one> prevalid1_head_;
    Storage<one> prevalid1_body_;
    Storage<one> presilent0_head_;
    Storage<one> presilent0_body_;
    Storage<one> presilent1_head_;
    Storage<one> presilent1_body_;

    // blob arraymap
    Storage<one> prevout_head_;
    Storage<one> prevout_body_;

    // record hashmap
    Storage<one> state_head_;

    // record multimap
    Storage<one> pool_head_;
    table::pool_storage<Storage> pool_body_;
    Storage<one> spends_head_;
    Storage<one> spends_body_;

    // headmaps (pool index)
    table::pool_index_storage<Storage> pool_index_head_;
    table::spends_index_storage<Storage> spends_index_head_;
    Storage<one> wtxid_head_;
    Storage<one> wtxid_body_;

    // record hashmaps and nomap (rig and worker bodies map shared, rewritten
    // in place)
    Storage<one> rig_head_;
    Storage<one> rig_body_;
    Storage<one> worker_head_;
    Storage<one> worker_body_;
    Storage<one> share_head_;
    Storage<one> share_body_;

    /// Optionals.
    /// -----------------------------------------------------------------------

    // record arraymap
    Storage<one> filter_bk_head_;
    Storage<one> filter_bk_body_;

    // slab
    Storage<one> filter_tx_head_;
    Storage<one> filter_tx_body_;

    /// Locks.
    /// -----------------------------------------------------------------------

    // These are protected by mutex.
    flush_lock fault_lock_;
    flush_lock flush_lock_;
    interprocess_lock process_lock_;
    std::shared_timed_mutex transactor_mutex_{};

    // This is thread safe.
    stopper dirty_{ true };
    stopper pooling_{ false };
    std::atomic<uint32_t> scan_frontier_{};
    std::atomic<uint32_t> latch_tx_{};
    std::atomic<header_link::integer> pool_top_{ header_link::terminal };
    std::array<std::atomic<uint32_t>, activation_count> activation_flags_{};
    std::array<activation_link, activation_count> activation_links_{};

private:
    static constexpr bool random = true;
    static constexpr bool sequential = false;

    // Heads share the table growth rate and are filled (terminal for links).
    static constexpr storage_settings head_settings(
        const settings::simple_table& table, uint64_t minimum=one,
        advice access=advice::random,
        uint8_t fill=system::bit_all<uint8_t>) NOEXCEPT
    {
        return
        {
            .size = std::max<uint64_t>(one, minimum),
            .rate = table.rate,
            .access = access,
            .zeroed = false,
            .fill = fill
        };
    }

    template <size_t Cell>
    static constexpr storage_settings head_settings(
        const settings::bucket_table& table, advice access=advice::random,
        uint8_t fill=system::bit_all<uint8_t>) NOEXCEPT
    {
        return head_settings(table, system::ceilinged_multiply<uint64_t>(
            table.buckets, Cell), access, fill);
    }

    // The envelope is allocated whole, sized by its content.
    static constexpr storage_settings envelope_settings
    {
        .size = one,
        .rate = zero,
        .access = advice::random,
        .zeroed = false,
        .fill = system::bit_all<uint8_t>
    };

    // Bodies carry the store memory bounds.
    static constexpr storage_settings body_settings(const settings& config,
        const storage_settings& table) NOEXCEPT
    {
        auto out = table;
        out.reserve = config.memory_reserve;
        out.ceiling = config.memory_ceiling;
        return out;
    }

    // Bodies are append-only, so stage writes in anonymous memory where staging
    // backend is built (heads update in place and remain resident).
    static constexpr bool staged = true;

    // Head appended in link order goes cold behind its frontier, so it maps its
    // file (droppable pages) rather than holding its content in RAM.
    static constexpr bool shared = true;

    static inline path head(const path& folder, const std::string& name) NOEXCEPT
    {
        return folder / (name + schema::ext::head);
    }

    static inline path body(const path& folder, const std::string& name) NOEXCEPT
    {
        return folder / (name + schema::ext::data);
    }

    static inline path lock(const path& folder, const std::string& name) NOEXCEPT
    {
        return folder / (name + schema::ext::lock);
    }

    static std::unique_ptr<storage> to_outs(const settings& config) NOEXCEPT;

public:
    /// Tables.
    /// -----------------------------------------------------------------------

    /// Archives.
    table::header header;
    table::input input;
    table::output output;
    table::ins ins;
    table::outs outs;
    table::transaction tx;
    table::txs txs;

    /// Indexes.
    table::height candidate;
    table::height confirmed;
    table::strong strong;
    table::scan<Storage> scan;
    table::scan_prefix scan_prefix;

    /// Caches.
    table::ecdsa<Storage> ecdsa0;
    table::ecdsa<Storage> ecdsa1;
    table::schnorr<Storage> schnorr0;
    table::schnorr<Storage> schnorr1;
    table::silent<Storage> silent0;
    table::silent<Storage> silent1;
    table::silent_prefix silent0_prefix;
    table::silent_prefix silent1_prefix;
    table::envelope envelope;
    table::duplicate duplicate;
    table::prevalid prevalid0;
    table::prevalid prevalid1;
    table::presilent presilent0;
    table::presilent presilent1;
    table::prevout prevout;
    table::state state;
    table::pool pool;
    table::spends spends;
    table::pool_index pool_index;
    table::spends_index spends_index;
    table::wtxid wtxid;
    table::rig rig;
    table::worker worker;
    table::share share;

    /// Optionals.
    table::filter_bk filter_bk;
    table::filter_tx filter_tx;
};

} // namespace database
} // namespace libbitcoin

#define TEMPLATE template <template <size_t...> class Storage>
#define CLASS store<Storage>

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

#include <bitcoin/database/impl/store/store.ipp>

// Public enums.
#include <bitcoin/database/impl/store/store_events.ipp>
#include <bitcoin/database/impl/store/store_tables.ipp>

// Public methods.
#include <bitcoin/database/impl/store/store_create.ipp>
#include <bitcoin/database/impl/store/store_open.ipp>
#include <bitcoin/database/impl/store/store_reconfigure.ipp>
#include <bitcoin/database/impl/store/store_trim.ipp>
#include <bitcoin/database/impl/store/store_snapshot.ipp>
#include <bitcoin/database/impl/store/store_restore.ipp>
#include <bitcoin/database/impl/store/store_reload.ipp>
#include <bitcoin/database/impl/store/store_report.ipp>
#include <bitcoin/database/impl/store/store_close.ipp>

// Protected methods.
#include <bitcoin/database/impl/store/store_open_load.ipp>
#include <bitcoin/database/impl/store/store_compact.ipp>
#include <bitcoin/database/impl/store/store_unload_close.ipp>
#include <bitcoin/database/impl/store/store_backup.ipp>
#include <bitcoin/database/impl/store/store_dump.ipp>

BC_POP_WARNING()

#undef CLASS
#undef TEMPLATE

#endif
