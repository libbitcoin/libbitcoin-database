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
#ifndef LIBBITCOIN_DATABASE_QUERY_TX_POOL_HPP
#define LIBBITCOIN_DATABASE_QUERY_TX_POOL_HPP

#include <shared_mutex>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/types/types.hpp>

namespace libbitcoin {
namespace database {

template <typename Store>
class query;

/// Queries of pool tables.
template <typename Store>
class tx_pool
{
public:
    DELETE_COPY_MOVE_DESTRUCT(tx_pool);

    /// Chain type aliases.
    using block = system::chain::block;
    using point = system::chain::point;
    using input = system::chain::input;
    using output = system::chain::output;
    using transaction = system::chain::transaction;
    using chain_context = system::chain::context;
    using short_id = system::chain::short_id::integer;
    using pool_totals = system::pool::algorithm::totals_t;
    using pool_projection = system::pool::algorithm::projection_t;
    using pool_links = std::vector<system::pool::algorithm::link_t>;
    using pool_arrivals = std::vector<system::pool::algorithm::takes_t>;

    tx_pool(Store& store, const query<Store>& query) NOEXCEPT;

    /// Sync (thread safe).
    /// -----------------------------------------------------------------------

    bool enabled() const NOEXCEPT;
    bool is_pooled(const tx_link& link) const NOEXCEPT;
    bool get_pooled_time(uint32_t& out, const tx_link& link) const NOEXCEPT;
    bool get_pooled_totals(pool_totals& out, const tx_link& link) const NOEXCEPT;
    bool get_pooled_fee(uint64_t& out, const tx_link& link) const NOEXCEPT;
    bool get_pooled_fee(uint64_t& fee, size_t& height,
        const tx_link& link) const NOEXCEPT;
    bool get_pooled_fee(uint64_t& fee, size_t& weight, size_t& height,
        const tx_link& link) const NOEXCEPT;
    code get_pooled(pooled_tx& out, const tx_link& link,
        const context& ctx) const NOEXCEPT;

    /// Pooled tx of witness hash, terminal if none.
    tx_link to_witness_tx(const hash_digest& key) const NOEXCEPT;

    /// Witness hash of tx, false if not pooled.
    bool get_pooled_wtxid(hash_digest& out, const tx_link& link) const NOEXCEPT;

    /// Pooled tx links by short id, terminal if not pooled or ambiguous.
    code get_compact_links(tx_links& out,
        const std::vector<short_id>& short_ids,
        const system::siphash_key& key) const NOEXCEPT;

    /// Confirmed (block), confirmable or unconfirmable (pool), else unknown.
    tx_state get_tx_state(const tx_link& link) const NOEXCEPT;

    /// Pooled, not confirmed, and able to confirm.
    bool is_confirmable_tx(const tx_link& link) const NOEXCEPT;

    /// Async (pool strand).
    /// -----------------------------------------------------------------------

    /// State, fee and time of each pooled tx of links, by link.
    code get_pool_states(pool_states& out,
        const tx_links& links) const NOEXCEPT;

    /// Entry of each confirmable tx of links, in order.
    code get_pool_entries(pool_entries& out,
        const tx_links& links) const NOEXCEPT;

    /// An output or point has a confirmable spender.
    bool is_confirmable_spent(const output_link& link) const NOEXCEPT;
    ins_link find_confirmable_spender(const point& prevout) const NOEXCEPT;

    /// Confirmable relatives of tx (excluding tx).
    tx_links to_confirmable_parents(const tx_link& link) const NOEXCEPT;
    tx_links to_confirmable_children(const tx_link& link) const NOEXCEPT;
    tx_links to_confirmable_ancestors(const tx_link& link) const NOEXCEPT;
    tx_links to_confirmable_descendants(const tx_link& link) const NOEXCEPT;

    /// Totals of tx with its confirmable ancestors or descendants.
    bool get_ancestor_totals(fee_totals& out,
        const tx_link& link) const NOEXCEPT;
    bool get_descendant_totals(fee_totals& out,
        const tx_link& link) const NOEXCEPT;

    /// Confirmable tx links, in pool order (requires pool).
    code get_confirmable_txs(tx_links& out) const NOEXCEPT;

    /// Confirmable fee rate tuples, in pool order (requires pool).
    code get_confirmable_fees(fee_rates& out) const NOEXCEPT;

    /// Totals of receipts, in conflict outcomes of least and greatest value.
    code get_unconfirmed_totals(address_totals& worst, address_totals& best,
        const pool_receipts& receipts, size_t maximum_outcomes) const NOEXCEPT;

    /// Pooled txs of block template within budget, leaves at cutoff rate.
    code get_pool_template(pool_template& out, pool_projection& projection,
        const pool_totals& budget, size_t depth, uint64_t cutoff,
        uint32_t bytes_per_sigop, size_t maximum_outcomes) const NOEXCEPT;

    /// Witness hash, totals and parent positions of each template tx.
    code get_template_txs(template_txs& out,
        const tx_links& links) const NOEXCEPT;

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

    /// Internal (pool strand).
    /// -----------------------------------------------------------------------

    pool_link to_pool_row(const tx_link& link) const NOEXCEPT;

    /// Witness hash of the pooled tx of the pool link.
    hash_digest get_pooled_wtxid(const table::pool::link& link) const NOEXCEPT;

    /// Rows of pooled txs and of their unconfirmed pooled ancestors, by row.
    code get_pooled_ancestry(pooled_rows& out,
        const tx_links& links) const NOEXCEPT;

    /// True if fee the package adds to pool covers it at rate.
    code get_pool_coverage(bool& out,
        const system::chain::transaction_cptrs& txs,
        const std::vector<bool>& stored, const context& ctx, uint64_t rate,
        uint32_t bytes_per_sigop, const pool_totals& limit,
        size_t maximum_outcomes) const NOEXCEPT;

    /// Append tx to graph as a candidate (parents before children).
    code get_pool_candidate(pool_graph& out, const transaction& tx,
        const context& ctx) const NOEXCEPT;

    /// True if fee added by candidates from first covers them at rate.
    code get_pool_coverage(bool& out, const pool_graph& graph, size_t first,
        uint64_t rate, uint32_t bytes_per_sigop, const pool_totals& limit,
        size_t maximum_outcomes) const NOEXCEPT;

    /// First component of candidates from first that is over a limit.
    code get_pool_limit(pool_limit& out, const pool_graph& graph, size_t first,
        const pool_totals& limit, size_t maximum_outcomes) const NOEXCEPT;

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

    /// Apply confirmation (pool top) or reorganization of block to index.
    bool set_pool_block(const header_link& link, bool confirmed) NOEXCEPT;

    /// Apply pool context to index, out rows it does not satisfy.
    bool set_pool_context(size_t& out, const context& ctx) NOEXCEPT;

    /// Set context and sigops of pooled txs, as validated under it.
    bool set_pooled_context(const tx_link& link, const context& ctx,
        size_t sigops) NOEXCEPT;
    bool set_pooled_contexts(const tx_links& links,
        const std::vector<size_t>& sigops, const context& ctx) NOEXCEPT;

    /// Set pooled spenders of block's txs not validated, parent pool top.
    bool set_pool_unvalidated(size_t& out, const header_link& link) NOEXCEPT;

    /// Get txs not validated under context, in pool order (requires pool).
    code get_pool_revalidation(tx_links& out,
        const context& ctx) const NOEXCEPT;

    /// Pooled txs out as not validated, in pool order (requires pool).
    code get_pool_unvalidated(tx_links& out) const NOEXCEPT;

    /// Rebuild pool index heads from pool (after compaction).
    bool set_pool_index() NOEXCEPT;

    /// Compact pool tables, deferred if a pool table read is underway.
    code compact(bool& deferred,
        const typename Store::event_handler& handler) NOEXCEPT;

protected:
    /// Row of the input.
    static system::pool::algorithm::link_t to_input_row(
        const system::pool::algorithm::columns_t& columns,
        system::pool::algorithm::link_t input) NOEXCEPT;

    /// Rows of confirmable parents or children of row, or all of either line.
    static void get_related_rows(pool_links& out,
        const system::pool::algorithm::columns_t& columns,
        system::pool::algorithm::link_t row, bool ancestors,
        bool all) NOEXCEPT;

    /// Totals of row with rows.
    static fee_totals get_row_totals(
        const system::pool::algorithm::columns_t& columns,
        system::pool::algorithm::link_t row, const pool_links& rows) NOEXCEPT;

    /// Public readers of same name, without compact lock.
    tx_state get_tx_state_(const tx_link& link) const NOEXCEPT;
    bool is_confirmable_tx_(const tx_link& link) const NOEXCEPT;

    /// Confirmable or unconfirmable by index cell of row, else unknown.
    tx_state get_row_state(const pool_link& row) const NOEXCEPT;

    tx_link to_pool_tx(const memory& pool,
        const pool_link& link) const NOEXCEPT;
    tx_link to_pool_tx(const pool_link& link) const NOEXCEPT;

    bool get_compact_matches(compact_matches& out,
        const std::unordered_map<short_id, size_t>& positions,
        const system::siphash_key& key) const NOEXCEPT;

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
    using pool_amender = std::function<void(context&, size_t&, const tx_link&)>;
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

    tx_links to_pool_txs(const memory& pool,
        const pool_links& rows) const NOEXCEPT;
    tx_links to_confirmable_relatives(const tx_link& link, bool ancestors,
        bool all) const NOEXCEPT;
    bool get_confirmable_totals(fee_totals& out, const tx_link& link,
        bool ancestors) const NOEXCEPT;

private:
    // Fewest pool records hashed by one task of compact short id scan.
    static constexpr size_t short_id_minimum_records = system::power2(10u);

    // Shared by pool table reads off the pool strand, exclusive to compact.
    mutable std::shared_mutex compact_mutex_{};

    Store& store_;
    const query<Store>& query_;
};

} // namespace database
} // namespace libbitcoin

#define TEMPLATE template <typename Store>
#define CLASS tx_pool<Store>

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

#include <bitcoin/database/impl/query/tx_pool/tx_pool_compact.ipp>
#include <bitcoin/database/impl/query/tx_pool/tx_pool_confirmable.ipp>
#include <bitcoin/database/impl/query/tx_pool/tx_pool_coverage.ipp>
#include <bitcoin/database/impl/query/tx_pool/tx_pool_estimate.ipp>
#include <bitcoin/database/impl/query/tx_pool/tx_pool_index.ipp>
#include <bitcoin/database/impl/query/tx_pool/tx_pool_reader.ipp>
#include <bitcoin/database/impl/query/tx_pool/tx_pool_suffice.ipp>
#include <bitcoin/database/impl/query/tx_pool/tx_pool_template.ipp>
#include <bitcoin/database/impl/query/tx_pool/tx_pool_writer.ipp>

BC_POP_WARNING()

#undef CLASS
#undef TEMPLATE

#endif
