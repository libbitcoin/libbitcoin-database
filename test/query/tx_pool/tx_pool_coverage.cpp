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
    settings.maximum_outcomes = 1;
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

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_coverage__contested_over_limit__pool_limit)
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
    BC_REQUIRE_EQUAL(ec, error::pool_limit);
    BC_REQUIRE(!covered);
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

BC_AUTO_TEST_SUITE_END()
