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
#include "../../test.hpp"
#include "../../mocks/blocks.hpp"
#include "../../mocks/chunk_store.hpp"
#include "../../mocks/pooling.hpp"

BC_FIXTURE_TEST_SUITE(query_tx_pool_tests, test::directory_setup_fixture)

using namespace system::chain;
using context = database::context;
using test::bip113;
using test::block_limit;
using test::tight_limit;
using test::to_spend;
using test::genesis_coinbase;
using test::archive_confirm;
using test::pool_populated;
using test::pool_candidate;
using algorithm = system::pool::algorithm;

static transaction to_spend_at(const system::hash_digest& hash, uint32_t index,
    uint64_t value) NOEXCEPT
{
    const input input{ point{ hash, index }, script{}, max_uint32 };
    return { 1u, inputs{ input }, outputs{ output{ value, script{} } }, 0u };
}

static transaction to_fan(const system::hash_digest& hash,
    uint64_t value) NOEXCEPT
{
    const input input{ point{ hash, 0 }, script{}, max_uint32 };
    const output output{ value, script{} };
    return { 1u, inputs{ input }, outputs{ output, output }, 0u };
}

// get_pool_coverage
// ----------------------------------------------------------------------------


BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__no_conflict__rate_bound)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();

    // Genesis coinbase is 5,000,000,000 satoshis, so the fee is 1,000.
    const auto tx = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto rate = 1'000'000_u64 / tx.virtual_size();
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, tx);
    bool at_rate{}, above_rate{};
    const context ctx{ bip113, 8, 9 };
    const auto at_rate_ec = query.pool.get_pool_coverage(at_rate, txs, { false }, ctx, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_coverage(above_rate, txs, { false }, ctx, add1(rate), block_limit);

    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__stored__not_counted)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(genesis_coinbase(), 4'999'999'000));
    bool covered{};
    const context ctx{ bip113, 8, 9 };
    const auto ec = query.pool.get_pool_coverage(covered, txs, { true }, ctx, max_uint64, block_limit);

    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(covered);
}

// Pooled fee of 1,000 covers both rivals, as chargeable size includes conflict.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__lower_fee_conflict__covered_by_surplus)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto pooled = pool_populated(query, tx);
    transaction_cptrs txs{};
    const auto rival = to_spend(genesis_coinbase(), 4'999'999'500);
    const auto populated = pool_candidate(txs, query, rival);
    const auto rate = 1'000'000_u64 / (tx.virtual_size() + rival.virtual_size());
    bool at_rate{}, above_rate{};
    const context ctx{ bip113, 8, 9 };
    const auto at_rate_ec = query.pool.get_pool_coverage(at_rate, txs, { false }, ctx, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_coverage(above_rate, txs, { false }, ctx, add1(rate), block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
}

// The higher fee rival is the best outcome, which covers both rivals.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__higher_fee_conflict__best_covers_both)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto pooled = pool_populated(query, tx);
    transaction_cptrs txs{};
    const auto rival = to_spend(genesis_coinbase(), 4'999'998'000);
    const auto populated = pool_candidate(txs, query, rival);
    const auto rate = 2'000'000_u64 / (tx.virtual_size() + rival.virtual_size());
    bool at_rate{}, above_rate{};
    const context ctx{ bip113, 8, 9 };
    const auto at_rate_ec = query.pool.get_pool_coverage(at_rate, txs, { false }, ctx, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_coverage(above_rate, txs, { false }, ctx, add1(rate), block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
}

// A pooled parent's surplus covers a child of no fee (parent pays for child).
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__unpaid_child__covered_by_parent)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'999'000);
    const auto pooled = pool_populated(query, parent);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, child);
    const auto rate = 1'000'000_u64 / (parent.virtual_size() + child.virtual_size());
    bool at_rate{}, above_rate{};
    const context ctx{ bip113, 8, 9 };
    const auto at_rate_ec = query.pool.get_pool_coverage(at_rate, txs, { false }, ctx, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_coverage(above_rate, txs, { false }, ctx, add1(rate), block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__conflicted_child__best_outcome_counted)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();

    // Fees: parent 1,000, child 2,000, candidate (conflicts the child) 2,500.
    // Best outcome (parent and candidate, 3,500) covers all three.
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'997'000);
    const auto tx = to_spend(parent.hash(false), 4'999'996'500);
    const auto bytes = parent.virtual_size() + child.virtual_size() + tx.virtual_size();
    const auto rate = 3'500'000_u64 / bytes;
    const auto pooled = pool_populated(query, parent) && pool_populated(query, child);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, tx);
    bool at_rate{}, above_rate{};
    const context ctx{ bip113, 8, 9 };
    const auto at_rate_ec = query.pool.get_pool_coverage(at_rate, txs, { false }, ctx, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_coverage(above_rate, txs, { false }, ctx, add1(rate), block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__confirmed_spender__not_covered)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto spender = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto confirmed = !archive_confirm(query, spender).is_terminal();
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(genesis_coinbase(), 4'999'999'500));
    bool covered{};
    const context ctx{ bip113, 8, 9 };
    const auto ec = query.pool.get_pool_coverage(covered, txs, { false }, ctx, 0, block_limit);

    BC_REQUIRE(confirmed);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(!covered);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__outcomes_over_limit__covered)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.maximum_outcomes = 2;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto pooled = pool_populated(query, to_spend(genesis_coinbase(), 4'999'999'000));
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(genesis_coinbase(), 4'999'999'500));
    bool covered{};
    const context ctx{ bip113, 8, 9 };
    const auto ec = query.pool.get_pool_coverage(covered, txs, { false }, ctx, 0, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(covered);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__no_outcomes__pool_limit)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.maximum_outcomes = 0;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto pooled = pool_populated(query, to_spend(genesis_coinbase(), 4'999'999'000));
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(genesis_coinbase(), 4'999'999'500));
    bool covered{};
    const context ctx{ bip113, 8, 9 };
    const auto ec = query.pool.get_pool_coverage(covered, txs, { false }, ctx, 0, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(ec, error::pool_limit);
    BC_REQUIRE(!covered);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__contested_over_limit__covered)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto pooled = pool_populated(query, to_spend(genesis_coinbase(), 4'999'999'000));
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(genesis_coinbase(), 4'999'998'500));
    bool covered{};
    const context ctx{ bip113, 8, 9 };
    const auto ec = query.pool.get_pool_coverage(covered, txs, { false }, ctx, 0, tight_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(covered);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__uncontested_child__not_limited)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();

    // The child fee is 1,000 and its parent is pooled, with no conflict.
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto tx = to_spend(parent.hash(false), 4'999'998'000);
    const auto rate = 2'000'000_u64 / (parent.virtual_size() + tx.virtual_size());
    const auto pooled = pool_populated(query, parent);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, tx);
    bool at_rate{}, above_rate{};
    const context ctx{ bip113, 8, 9 };
    const auto at_rate_ec = query.pool.get_pool_coverage(at_rate, txs, { false }, ctx, rate, tight_limit);
    const auto above_rate_ec = query.pool.get_pool_coverage(above_rate, txs, { false }, ctx, add1(rate), tight_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
}

// get_pool_related
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_related__siblings__unrelated)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto fan = to_fan(genesis_coinbase(), 2'500'000'000);
    const auto pooled = pool_populated(query, fan);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend_at(fan.hash(false), 0, 2'500'000'000)) && pool_candidate(txs, query, to_spend_at(fan.hash(false), 1, 2'499'999'000));
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx) && query.pool.get_pool_candidate(graph, *txs.back(), ctx);
    std::vector<size_t> related{ 42 };
    const auto ec = query.pool.get_pool_related(related, graph, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(related.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_related__rivals__related)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto fan = to_fan(genesis_coinbase(), 2'500'000'000);
    const auto pooled = pool_populated(query, fan);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend_at(fan.hash(false), 0, 2'500'000'000)) && pool_candidate(txs, query, to_spend_at(fan.hash(false), 0, 2'499'999'000));
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx) && query.pool.get_pool_candidate(graph, *txs.back(), ctx);
    std::vector<size_t> related{};
    const auto ec = query.pool.get_pool_related(related, graph, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(related.size(), one);
    BC_REQUIRE_EQUAL(related.front(), zero);
}

// The unpaid sibling neither pays for nor is paid by the measured sibling.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__measured_sibling__other_absent)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto fan = to_fan(genesis_coinbase(), 2'500'000'000);
    const auto paid = to_spend_at(fan.hash(false), 1, 2'499'999'000);
    const auto pooled = pool_populated(query, fan);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend_at(fan.hash(false), 0, 2'500'000'000)) && pool_candidate(txs, query, paid);
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx) && query.pool.get_pool_candidate(graph, *txs.back(), ctx);
    const auto rate = 1'000'000_u64 / (fan.virtual_size() + paid.virtual_size());
    bool at_rate{}, above_rate{}, unpaid{};
    const auto at_rate_ec = query.pool.get_pool_coverage(at_rate, graph, {}, { 1 }, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_coverage(above_rate, graph, {}, { 1 }, add1(rate), block_limit);
    const auto unpaid_ec = query.pool.get_pool_coverage(unpaid, graph, {}, { 0 }, 1, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
    BC_REQUIRE_EQUAL(unpaid_ec, error::success);
    BC_REQUIRE(!unpaid);
}

// get_pool_change
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_change__no_conflict__rate_bound)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();

    // Genesis coinbase is 5,000,000,000 satoshis, so the fee is 1,000.
    const auto tx = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto rate = 1'000'000_u64 / tx.virtual_size();
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, tx);
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx);
    bool at_rate{}, above_rate{};
    const algorithm::kept_t kept{};
    algorithm::change_t change{}, unchanged{};
    const auto at_rate_ec = query.pool.get_pool_change(at_rate, change, kept, graph, { 0 }, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_change(above_rate, unchanged, kept, graph, { 0 }, add1(rate), block_limit);

    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(change.rows.size(), one);
    BC_REQUIRE_EQUAL(change.rows.front(), graph.candidates.front());
    BC_REQUIRE(change.templates.front() > algorithm::left_out);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
    BC_REQUIRE(unchanged.rows.empty());
}

// Kept fee of 1,000 pays for the rival whole, which is then in no template.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_change__lower_fee_conflict_of_kept__paid_whole_by_surplus)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto pooled = pool_populated(query, tx);
    transaction_cptrs txs{};
    const auto rival = to_spend(genesis_coinbase(), 4'999'999'500);
    const auto populated = pool_candidate(txs, query, rival);
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx);
    const auto rate = 1'000'000_u64 / (tx.virtual_size() + rival.virtual_size());
    size_t lacking{};
    algorithm::kept_t kept{};
    const auto renewed = query.pool.get_pool_kept(lacking, kept, add1(rate), block_limit);
    bool at_rate{}, above_rate{};
    algorithm::change_t change{}, unchanged{};
    const auto at_rate_ec = query.pool.get_pool_change(at_rate, change, kept, graph, { 0 }, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_change(above_rate, unchanged, kept, graph, { 0 }, add1(rate), block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE(renewed);
    BC_REQUIRE_EQUAL(lacking, zero);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(change.rows.size(), two);
    BC_REQUIRE_EQUAL(change.rows.back(), graph.candidates.front());
    BC_REQUIRE_EQUAL(change.templates.back(), algorithm::left_out);
    BC_REQUIRE_EQUAL(change.payments.back().front().payer, 0u);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
}

// The rival is asked of rows kept, and the pooled tx is not kept.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_change__conflict_of_pooled_not_kept__covered_alone)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto pooled = pool_populated(query, tx);
    transaction_cptrs txs{};
    const auto rival = to_spend(genesis_coinbase(), 4'999'999'500);
    const auto populated = pool_candidate(txs, query, rival);
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx);
    const auto rate = 500'000_u64 / rival.virtual_size();
    bool covered{};
    const algorithm::kept_t kept{};
    algorithm::change_t change{};
    const auto ec = query.pool.get_pool_change(covered, change, kept, graph, { 0 }, rate, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(covered);
    BC_REQUIRE_EQUAL(change.rows.size(), one);
    BC_REQUIRE(change.templates.front() > algorithm::left_out);
}

// A pooled parent of no fee that is not kept arrives with the child.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_change__child_of_pooled_not_kept__parent_paid_by_child)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 5'000'000'000);
    const auto child = to_spend(parent.hash(false), 4'999'998'000);
    const auto pooled = pool_populated(query, parent);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, child);
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx);
    const auto rate = 2'000'000_u64 / (parent.virtual_size() + child.virtual_size());
    bool at_rate{}, above_rate{};
    const algorithm::kept_t kept{};
    algorithm::change_t change{}, unchanged{};
    const auto at_rate_ec = query.pool.get_pool_change(at_rate, change, kept, graph, { 0 }, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_change(above_rate, unchanged, kept, graph, { 0 }, add1(rate), block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(change.rows.size(), two);
    BC_REQUIRE_EQUAL(change.rows.front(), 0u);
    BC_REQUIRE_EQUAL(change.templates.front(), change.templates.back());
    BC_REQUIRE_EQUAL(change.payments.front().front().payer, graph.candidates.front());
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_change__confirmed_spender__not_covered)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto spender = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto confirmed = !archive_confirm(query, spender).is_terminal();
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(genesis_coinbase(), 4'999'999'500));
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx);
    bool covered{};
    const algorithm::kept_t kept{};
    algorithm::change_t change{};
    const auto ec = query.pool.get_pool_change(covered, change, kept, graph, { 0 }, 0, block_limit);

    BC_REQUIRE(confirmed);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(!covered);
}

// get_pool_kept
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_kept__pooled__kept_at_rate_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto rate = 1'000'000_u64 / tx.virtual_size();
    const auto pooled = pool_populated(query, tx);
    size_t lacking{}, lacking_above{};
    algorithm::kept_t kept{}, above{};
    const auto renewed = query.pool.get_pool_kept(lacking, kept, rate, block_limit);
    const auto renewed_above = query.pool.get_pool_kept(lacking_above, above, add1(rate), block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(renewed);
    BC_REQUIRE_EQUAL(lacking, zero);
    BC_REQUIRE(kept.templates.front() > algorithm::left_out);
    BC_REQUIRE(renewed_above);
    BC_REQUIRE_EQUAL(lacking_above, one);
    BC_REQUIRE(above.templates.empty());
}

// The child of no fee is paid by the parent, and by none once it confirms.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_kept__payer_confirmed__row_paid_not_kept)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'998'000);
    const auto child = to_spend(parent.hash(false), 4'999'998'000);
    const auto pooled = pool_populated(query, parent) && pool_populated(query, child);
    const auto rate = 2'000'000_u64 / (parent.virtual_size() + child.virtual_size());
    size_t before{}, after{};
    algorithm::kept_t kept{};
    const auto renewed_before = query.pool.get_pool_kept(before, kept, rate, block_limit);
    const auto paid = kept.payments.size();
    const auto confirmed = !archive_confirm(query, parent).is_terminal();
    const auto renewed_after = query.pool.get_pool_kept(after, kept, rate, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(renewed_before);
    BC_REQUIRE_EQUAL(before, zero);
    BC_REQUIRE_EQUAL(paid, one);
    BC_REQUIRE(confirmed);
    BC_REQUIRE(renewed_after);
    BC_REQUIRE_EQUAL(after, one);
    BC_REQUIRE_EQUAL(kept.templates.at(0), algorithm::unpooled);
    BC_REQUIRE_EQUAL(kept.templates.at(1), algorithm::unpooled);
    BC_REQUIRE(kept.payments.empty());
}

// get_pool_relay
// ----------------------------------------------------------------------------

// The slot holds the parent, whose fee of 2,000 pays for itself and the child.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__parent_held__child_covered_by_surplus)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto fan = to_fan(genesis_coinbase(), 2'499'999'000);
    const auto child = to_spend_at(fan.hash(false), 0, 2'499'999'000);
    const auto pooled = pool_populated(query, fan) && pool_populated(query, child);
    const auto fan_link = query.to_tx(fan.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    std::vector<uint64_t> marks(2);
    marks.at(query.pool.to_pool_row(fan_link).value) = 1;
    const auto rate = 2'000'000_u64 / (fan.virtual_size() + child.virtual_size());
    uint64_t at_rate{}, above_rate{};
    database::pooled_rows rows{}, unused{};
    std::vector<uint64_t> lacking{}, ignored{};
    const auto at = query.pool.get_pool_relay(rows, lacking, at_rate, { child_link }, 1, marks, std::vector<uint64_t>{ rate }, block_limit);
    const auto above = query.pool.get_pool_relay(unused, ignored, above_rate, { child_link }, 1, marks, std::vector<uint64_t>{ add1(rate) }, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(at);
    BC_REQUIRE_EQUAL(at_rate, 1u);
    BC_REQUIRE(above);
    BC_REQUIRE_EQUAL(above_rate, 0u);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows.front().tx, child_link.value);
    BC_REQUIRE_EQUAL(lacking.front(), 1u);
}

// Slot 0 holds the unpaid sibling, which draws the parent's surplus; slot 1 does not.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__sibling_held__surplus_consumed)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto fan = to_fan(genesis_coinbase(), 2'499'999'000);
    const auto sibling = to_spend_at(fan.hash(false), 1, 2'499'999'000);
    const auto child = to_spend_at(fan.hash(false), 0, 2'499'999'000);
    const auto pooled = pool_populated(query, fan) && pool_populated(query, sibling) && pool_populated(query, child);
    const auto child_link = query.to_tx(child.hash(false));
    std::vector<uint64_t> marks(3);
    marks.at(query.pool.to_pool_row(query.to_tx(fan.hash(false))).value) = 0b11;
    marks.at(query.pool.to_pool_row(query.to_tx(sibling.hash(false))).value) = 0b01;
    const auto rate = 2'000'000_u64 / (fan.virtual_size() + child.virtual_size());
    uint64_t covered{};
    database::pooled_rows rows{};
    std::vector<uint64_t> lacking{};
    const auto relayed = query.pool.get_pool_relay(rows, lacking, covered, { child_link }, 0b11, marks, std::vector<uint64_t>{ rate, rate }, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(relayed);
    BC_REQUIRE_EQUAL(covered, 0b10u);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(lacking.front(), 0b11u);
}

// Slot 0 holds the rival, so its pool is charged for both; slot 1 lacks it.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__rival_held__charged_to_that_slot)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto rival = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto tx = to_spend(genesis_coinbase(), 4'999'998'000);
    const auto pooled = pool_populated(query, rival) && pool_populated(query, tx);
    const auto link = query.to_tx(tx.hash(false));
    std::vector<uint64_t> marks(2);
    marks.at(query.pool.to_pool_row(query.to_tx(rival.hash(false))).value) = 0b01;
    const auto rate = 2'000'000_u64 / (rival.virtual_size() + tx.virtual_size());
    uint64_t at_rate{}, above_rate{};
    database::pooled_rows rows{}, unused{};
    std::vector<uint64_t> lacking{}, ignored{};
    const auto at = query.pool.get_pool_relay(rows, lacking, at_rate, { link }, 0b11, marks, std::vector<uint64_t>{ rate, rate }, block_limit);
    const auto above = query.pool.get_pool_relay(unused, ignored, above_rate, { link }, 0b11, marks, std::vector<uint64_t>{ add1(rate), add1(rate) }, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(at);
    BC_REQUIRE_EQUAL(at_rate, 0b11u);
    BC_REQUIRE(above);
    BC_REQUIRE_EQUAL(above_rate, 0b10u);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__not_pooled__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    uint64_t covered{};
    database::pooled_rows rows{};
    std::vector<uint64_t> lacking{};
    BC_REQUIRE(!query.pool.get_pool_relay(rows, lacking, covered, { 0 }, 1, {}, std::vector<uint64_t>{ 0 }, block_limit));
}

BC_AUTO_TEST_SUITE_END()
