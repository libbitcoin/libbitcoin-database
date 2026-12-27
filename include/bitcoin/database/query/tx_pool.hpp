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
    using pool_columns = system::pool::algorithm::columns_t;
    using pool_totals = system::pool::algorithm::totals_t;
    using pool_kept = system::pool::algorithm::kept_t;
    using pool_change = system::pool::algorithm::change_t;
    using pool_projection = system::pool::algorithm::projection_t;
    using pool_resolution = system::pool::algorithm::resolution_t;
    using pool_arrivals = std::vector<system::pool::algorithm::takes_t>;

    static_assert(is_same_type<pool_link::integer,
        system::pool::algorithm::link_t>);
    static_assert(is_same_type<spends_link::integer,
        system::pool::algorithm::link_t>);

    tx_pool(Store& store, const query<Store>& query) NOEXCEPT;

    /// Sync (thread safe).
    /// -----------------------------------------------------------------------

    bool enabled() const NOEXCEPT;
    bool is_pooled(const tx_link& link) const NOEXCEPT;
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

    /// Witness hash of the pooled tx of the pool link.
    hash_digest get_pooled_wtxid(const pool_link& link) const NOEXCEPT;

    /// Pooled tx links by short id, terminal if not pooled or ambiguous.
    bool get_compact_links(tx_links& out,
        const std::vector<short_id>& short_ids,
        const system::siphash_key& key) const NOEXCEPT;

    /// Confirmed (block), confirmable or unconfirmable (pool), else unknown.
    tx_state get_tx_state(const tx_link& link) const NOEXCEPT;

    /// Rate and weight of txs of block and of its ancestors, block first.
    bool get_block_arrivals(pool_arrivals& out, const header_link& link,
        size_t count) const NOEXCEPT;

    /// Async (pool strand).
    /// -----------------------------------------------------------------------
    /// With conflicts each confirmable tx is presented, rivals together.
    /// Otherwise only the outcome the template chooses for each component, by
    /// fee less cutoff rate on its size, or one valued by receipts.

    /// State, fee and time of each pooled tx of links, by link, unconfirmable
    /// if not presented.
    bool get_pool_states(pool_states& out, const tx_links& links,
        bool conflicts) const NOEXCEPT;

    /// As get_pool_states, presented by outcome of receipts.
    bool get_unconfirmed_states(pool_states& out, const tx_links& links,
        const pool_receipts& receipts, pool_outcome outcome) const NOEXCEPT;

    /// Entry of each presented tx of links, in order.
    bool get_pool_entries(pool_entries& out, const tx_links& links,
        bool conflicts) const NOEXCEPT;

    /// Conflict component of each pooled tx or spender of receipts in one,
    /// each once, with its outcomes to the receipts.
    bool get_pool_components(pool_components& out,
        const pool_receipts& receipts) const NOEXCEPT;

    /// Presented relatives of tx (excluding tx), none if tx is not pooled.
    bool get_confirmable_parents(tx_links& out, const tx_link& link,
        bool conflicts) const NOEXCEPT;
    bool get_confirmable_children(tx_links& out, const tx_link& link,
        bool conflicts) const NOEXCEPT;
    bool get_confirmable_ancestors(tx_links& out, const tx_link& link,
        bool conflicts) const NOEXCEPT;
    bool get_confirmable_descendants(tx_links& out, const tx_link& link,
        bool conflicts) const NOEXCEPT;

    /// Totals of tx with its presented ancestors or descendants, zero if tx
    /// is not pooled.
    bool get_ancestor_totals(fee_totals& out, const tx_link& link,
        bool conflicts) const NOEXCEPT;
    bool get_descendant_totals(fee_totals& out, const tx_link& link,
        bool conflicts) const NOEXCEPT;

    /// Presented tx links, in pool order (requires pool).
    bool get_confirmable_txs(tx_links& out, bool conflicts) const NOEXCEPT;

    /// Presented tx links with times, in pool order (requires pool).
    bool get_confirmable_times(pool_times& out, bool conflicts) const NOEXCEPT;

    /// Presented fee rate tuples, in pool order (requires pool).
    bool get_confirmable_fees(fee_rates& out, bool conflicts) const NOEXCEPT;

    /// Totals of receipts by outcome, with count of its txs and count of
    /// confirmable txs, among the receipts and their spenders.
    bool get_unconfirmed_totals(address_totals& out, size_t& txs,
        size_t& confirmable, const pool_receipts& receipts,
        pool_outcome outcome) const NOEXCEPT;

    /// Pooled txs of block template within budget, leaves at cutoff rate.
    bool get_pool_template(pool_template& out, pool_projection& projection,
        const pool_totals& budget) const NOEXCEPT;

    /// As get_pool_template, component outcomes kept until rows renumbered.
    bool get_pool_template(pool_template& out, pool_projection& projection,
        pool_resolution& kept, const pool_totals& budget) const NOEXCEPT;

    /// Witness hash, totals and parent positions of each template tx.
    bool get_template_txs(template_txs& out,
        const tx_links& links) const NOEXCEPT;

    /// Projection extended to count of blocks, or to exhaustion.
    bool get_pool_projection(pool_projection& projection, size_t count,
        const pool_totals& budget) const NOEXCEPT;

    /// As get_pool_projection, component outcomes kept until rows renumbered.
    bool get_pool_projection(pool_projection& projection,
        pool_resolution& kept, size_t count,
        const pool_totals& budget) const NOEXCEPT;

    /// Projection extended over rows it holds, later rows left out.
    bool get_pool_continuation(pool_projection& projection, size_t count,
        const pool_totals& budget) const NOEXCEPT;

    /// Pooled txs of each block the projection is extended by, without
    /// witness leaves, later rows left out.
    bool get_pool_successors(pool_templates& out, pool_projection& projection,
        size_t count, const pool_totals& budget) const NOEXCEPT;

    /// Rate and weight of rows pooled at each height below top, top first.
    bool get_pool_arrivals(pool_arrivals& out, size_t top,
        size_t count) const NOEXCEPT;

    /// Internal (pool strand).
    /// -----------------------------------------------------------------------

    pool_link to_pool_row(const tx_link& link) const NOEXCEPT;

    /// Row tx of row held before it, terminal if none.
    pool_link to_pool_prior(const pool_link& link) const NOEXCEPT;

    /// Rows of pooled txs and of their unconfirmed pooled ancestors, by row.
    bool get_pooled_ancestry(pooled_rows& out,
        const tx_links& links) const NOEXCEPT;

    /// Rows slots lack of pooled txs and confirmable ancestry, by row with
    /// slots lacking each, and slots whose pools (marked rows) cover at rate.
    bool get_pool_relay(pooled_rows& out, std::vector<uint64_t>& lacking,
        uint64_t& covered, const tx_links& links, uint64_t slots,
        const std::span<const uint64_t>& marks,
        const std::span<const uint64_t>& rates,
        const pool_totals& limit) const NOEXCEPT;

    /// True if fee the package adds to pool covers it at rate.
    code get_pool_coverage(bool& out,
        const system::chain::transaction_cptrs& txs,
        const std::vector<bool>& stored, const context& ctx, uint64_t rate,
        const pool_totals& limit) const NOEXCEPT;

    /// Append tx to graph as a candidate (parents before children).
    bool get_pool_candidate(pool_graph& out, const transaction& tx,
        const context& ctx) const NOEXCEPT;

    /// Candidates other than the last in its package, all candidates present.
    code get_pool_related(std::vector<size_t>& out, const pool_graph& graph,
        const pool_totals& limit) const NOEXCEPT;

    /// True if fee added by measured candidates covers them at rate, given
    /// candidates present and all others absent.
    code get_pool_coverage(bool& out, const pool_graph& graph,
        const std::vector<size_t>& given, const std::vector<size_t>& measured,
        uint64_t rate, const pool_totals& limit) const NOEXCEPT;

    /// First component of measured candidates that is over a limit.
    bool get_pool_limit(pool_limit& out, const pool_graph& graph,
        const std::vector<size_t>& measured,
        const pool_totals& limit) const NOEXCEPT;

    /// Change by which measured candidates are pooled with rows kept, true
    /// if covered at rate.
    code get_pool_change(bool& out, pool_change& change, const pool_kept& kept,
        const pool_graph& graph, const std::vector<size_t>& measured,
        uint64_t rate, const pool_totals& limit) const NOEXCEPT;

    /// Kept of confirmable rows only, each one not kept asked at rate in row
    /// order (count of those left not kept).
    bool get_pool_kept(size_t& out, pool_kept& kept, uint64_t rate,
        const pool_totals& limit) const NOEXCEPT;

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
    bool get_pool_revalidation(tx_links& out,
        const context& ctx) const NOEXCEPT;

    /// Pooled txs out as not validated, in pool order (requires pool).
    bool get_pool_unvalidated(tx_links& out) const NOEXCEPT;

    /// Rebuild pool index heads from pool (after compaction).
    bool set_pool_index() NOEXCEPT;

    /// Compact pool of coalesced chain at ratio, out pass and old rows of kept.
    code compact(bool& compacted, pool_links& out,
        const typename Store::event_handler& handler) NOEXCEPT;

protected:
    /// Outcome chosen for a component (rows lost if yielded).
    struct pool_choice
    {
        system::pool::algorithm::component_t component{};
        system::pool::algorithm::mask_t outcome{};
        pool_links lost{};
        bool yielded{};
    };

    using pool_choices = std::unordered_map<pool_link::integer, pool_choice>;
    using pool_marks = std::vector<system::pool::algorithm::mark>;
    using pool_filter = std::function<bool(pool_link::integer)>;

    /// Row of the input.
    static pool_link::integer to_input_row(const pool_columns& columns,
        spends_link::integer input) NOEXCEPT;

    /// Rows of presented parents or children of row, or all of either line.
    static void get_related_rows(pool_links& out, const pool_columns& columns,
        pool_link::integer row, bool ancestors, bool all,
        const pool_filter& presented) NOEXCEPT;

    /// Totals of row with rows.
    static fee_totals get_row_totals(const pool_columns& columns,
        pool_link::integer row, const pool_links& rows) NOEXCEPT;

    /// Row is present, and in outcome of its component if in one, chosen as
    /// the template's if not among choices.
    bool is_chosen(pool_choices& choices, const pool_columns& columns,
        pool_link::integer row) const NOEXCEPT;

    /// Test of a row being presented.
    pool_filter to_pool_filter(pool_choices& choices,
        const pool_columns& columns, bool conflicts) const NOEXCEPT;

    /// Each presented row unmarked.
    pool_marks get_pool_marks(const pool_columns& columns,
        bool conflicts) const NOEXCEPT;

    /// Public readers of same name, without compact lock.
    tx_state get_tx_state_(const tx_link& link) const NOEXCEPT;
    hash_digest get_pooled_wtxid_(const pool_link& link) const NOEXCEPT;

    /// Confirmable or unconfirmable by index cell of row, else unknown.
    tx_state get_row_state(const pool_link& link) const NOEXCEPT;

    tx_link to_pool_tx(const memory& pool,
        const pool_link& link) const NOEXCEPT;
    tx_link to_pool_tx(const pool_link& link) const NOEXCEPT;

    bool get_compact_matches(compact_matches& out,
        const std::unordered_map<short_id, size_t>& positions,
        const system::siphash_key& key) const NOEXCEPT;

    /// Table columns and heads as spans (guards held).
    bool get_pool_columns(pool_columns& out,
        pool_guards& guards) const NOEXCEPT;

    /// New projection, its leaves chosen at cutoff rate of outcomes kept.
    void set_pool_resolution(pool_projection& projection,
        pool_resolution& kept, const pool_columns& columns) const NOEXCEPT;

    /// Index of each pooled row in range (cell and children head).
    bool set_pool_rows(pool_link::integer begin,
        pool_link::integer end) NOEXCEPT;

    /// Index of a pooled row's inputs (parent rows and ring mates).
    bool set_pool_links(spends_link::integer start, const pool_links& parents,
        const spends_links& mates) NOEXCEPT;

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
    bool get_pooled_spender(spends_link::integer& out, const memory& pool,
        const point_spenders& spenders,
        spends_link::integer bound=system::pool::algorithm::none)
        const NOEXCEPT;

    /// Archived spenders of points spent by txs (txs among them).
    bool get_pool_conflicts(tx_links& out, const tx_links& txs) const NOEXCEPT;

    /// A point of tx is spent by a confirmed tx other than itself.
    bool is_pool_conflicted(bool& out, const tx_link& link) const NOEXCEPT;

    tx_links to_pool_txs(const memory& pool,
        const pool_links& rows) const NOEXCEPT;
    bool get_confirmable_relatives(tx_links& out, const tx_link& link,
        bool ancestors, bool all, bool conflicts) const NOEXCEPT;
    bool get_confirmable_totals(fee_totals& out, const tx_link& link,
        bool ancestors, bool conflicts) const NOEXCEPT;

    /// State, fee and time of each pooled tx of links, by link.
    bool get_row_states(pool_states& out,
        const tx_links& links) const NOEXCEPT;

    /// Each confirmable state of a row not chosen made unconfirmable.
    bool get_chosen_states(pool_states& out,
        pool_choices& choices) const NOEXCEPT;

    /// As public, out outcome chosen for each component of the receipts.
    bool get_unconfirmed_totals(address_totals& out, size_t& txs,
        size_t& confirmable, pool_choices& choices,
        const pool_receipts& receipts, pool_outcome outcome) const NOEXCEPT;

    /// Totals in outcome of least or greatest value to the receipts.
    void get_valued_totals(address_totals& out, size_t& txs,
        size_t& confirmable, pool_choices& choices, const pool_columns& columns,
        const memory& pool, const pool_receipts& receipts,
        bool greatest) const NOEXCEPT;

    /// Totals in outcome chosen by template.
    void get_chosen_totals(address_totals& out, size_t& txs,
        size_t& confirmable, pool_choices& choices, const pool_columns& columns,
        const memory& pool, const pool_receipts& receipts) const NOEXCEPT;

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
