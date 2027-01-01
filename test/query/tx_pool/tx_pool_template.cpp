/**
 * Copyright (c) 2011-2027 libbitcoin developers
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
using test::block_limit;
using test::pool_totals;
using test::pool_projection;
using test::pool_resolution;
using test::to_spend;
using test::to_brood;
using test::genesis_coinbase;
using test::pool_populated;
using test::pool_children;

// get_pool_template
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__empty__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    pool_template out{ { 42 } };
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, block_limit));

    BC_REQUIRE(out.links.empty());
    BC_REQUIRE(out.witness_leaves == system::hashes{ system::null_hash });
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__chain_outbids_rival__chain_ascending)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();

    // The parent and child pay 2,000 together, and the rival of the parent 1,500.
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'998'000);
    const auto rival = to_spend(genesis_coinbase(), 4'999'998'500);
    const auto pooled_parent = pool_populated(query, parent);
    const auto pooled_child = pool_populated(query, child);
    const auto pooled_rival = pool_populated(query, rival);
    pool_template out{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, block_limit));

    BC_REQUIRE(pooled_parent);
    BC_REQUIRE(pooled_child);
    BC_REQUIRE(pooled_rival);
    BC_REQUIRE_EQUAL(out.links.size(), 2u);
    BC_REQUIRE_EQUAL(out.links[0], query.to_tx(parent.hash(false)));
    BC_REQUIRE_EQUAL(out.links[1], query.to_tx(child.hash(false)));
    BC_REQUIRE_EQUAL(out.witness_leaves.size(), 3u);
    BC_REQUIRE(out.witness_leaves[0] == system::null_hash);
    BC_REQUIRE(out.witness_leaves[1] == parent.hash(true));
    BC_REQUIRE(out.witness_leaves[2] == child.hash(true));
    BC_REQUIRE_EQUAL(out.fees, 2'000u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__rival_outbids_chain__rival_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();

    // The parent and child pay 2,000 together, and the rival of the parent 2,500.
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'998'000);
    const auto rival = to_spend(genesis_coinbase(), 4'999'997'500);
    const auto pooled_parent = pool_populated(query, parent);
    const auto pooled_child = pool_populated(query, child);
    const auto pooled_rival = pool_populated(query, rival);
    pool_template out{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, block_limit));

    BC_REQUIRE(pooled_parent);
    BC_REQUIRE(pooled_child);
    BC_REQUIRE(pooled_rival);
    BC_REQUIRE_EQUAL(out.links.size(), 1u);
    BC_REQUIRE_EQUAL(out.links[0], query.to_tx(rival.hash(false)));
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__kept__component_kept_and_same)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'998'000);
    const auto rival = to_spend(genesis_coinbase(), 4'999'997'500);
    const auto pooled = pool_populated(query, parent) && pool_populated(query, child) && pool_populated(query, rival);
    pool_template made{};
    pool_template out{};
    pool_projection projection{};
    pool_resolution kept{};
    BC_REQUIRE(query.pool.get_pool_template(made, projection, kept, block_limit));
    BC_REQUIRE(query.pool.get_pool_template(out, projection, kept, block_limit));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(kept.components.size(), 1u);
    BC_REQUIRE_EQUAL(made.links.size(), 1u);
    BC_REQUIRE_EQUAL(made.links[0], query.to_tx(rival.hash(false)));
    BC_REQUIRE_EQUAL(out.links.size(), 1u);
    BC_REQUIRE_EQUAL(out.links[0], query.to_tx(rival.hash(false)));
}

// Later rival of 10,000 joins the component of the rival of 2,500.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__kept_component_joined__outcomes_remade)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'998'000);
    const auto rival = to_spend(genesis_coinbase(), 4'999'997'500);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    const auto pooled = pool_populated(query, parent) && pool_populated(query, child) && pool_populated(query, rival);
    pool_template out{};
    pool_projection projection{};
    pool_resolution kept{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, kept, block_limit));
    BC_REQUIRE(pool_populated(query, dear));
    BC_REQUIRE(query.pool.get_pool_template(out, projection, kept, block_limit));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(kept.components.size(), 1u);
    BC_REQUIRE_EQUAL(out.links.size(), 1u);
    BC_REQUIRE_EQUAL(out.links[0], query.to_tx(dear.hash(false)));
}

// Parent (1,010) and its 70 children (1,000 each) outbid the rival (10,000).
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__children_over_members_outbid_rival__parent_and_children)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'990'000);
    const auto pooled = pool_populated(query, parent) && pool_populated(query, rival) && pool_children(query, parent.hash(false), 70, 71'427'557);
    pool_template out{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, block_limit));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(out.links.size(), 71u);
    BC_REQUIRE_EQUAL(out.links[0], query.to_tx(parent.hash(false)));
    BC_REQUIRE_EQUAL(out.fees, 71'010u);
}

// Rival (80,000) outbids the parent (1,010) and its 70 children (1,000 each).
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__rival_outbids_children_over_members__rival_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'920'000);
    const auto pooled = pool_populated(query, parent) && pool_populated(query, rival) && pool_children(query, parent.hash(false), 70, 71'427'557);
    pool_template out{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, block_limit));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(out.links.size(), 1u);
    BC_REQUIRE_EQUAL(out.links[0], query.to_tx(rival.hash(false)));
    BC_REQUIRE_EQUAL(out.fees, 80'000u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__kept_over_members__component_kept_and_same)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'990'000);
    const auto pooled = pool_populated(query, parent) && pool_populated(query, rival) && pool_children(query, parent.hash(false), 70, 71'427'557);
    pool_template made{};
    pool_template out{};
    pool_projection projection{};
    pool_resolution kept{};
    BC_REQUIRE(query.pool.get_pool_template(made, projection, kept, block_limit));
    BC_REQUIRE(query.pool.get_pool_template(out, projection, kept, block_limit));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(kept.components.size(), 1u);
    BC_REQUIRE_EQUAL(kept.components.begin()->second.entries.size(), 72u);
    BC_REQUIRE_EQUAL(made.links.size(), 71u);
    BC_REQUIRE_EQUAL(made.fees, 71'010u);
    BC_REQUIRE_EQUAL(out.links, made.links);
    BC_REQUIRE_EQUAL(out.fees, 71'010u);
}

// Chain outbids its rival on fee, but space it takes costs cutoff rate, at
// which rival is worth more.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__chain_outbids_rival_at_cutoff__rival_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.cutoff_rate = 0.0001;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'998'000);
    const auto rival = to_spend(genesis_coinbase(), 4'999'998'500);
    const auto pooled_parent = pool_populated(query, parent);
    const auto pooled_child = pool_populated(query, child);
    const auto pooled_rival = pool_populated(query, rival);
    pool_template out{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, block_limit));

    BC_REQUIRE(pooled_parent);
    BC_REQUIRE(pooled_child);
    BC_REQUIRE(pooled_rival);
    BC_REQUIRE_EQUAL(out.links.size(), 1u);
    BC_REQUIRE_EQUAL(out.links[0], query.to_tx(rival.hash(false)));
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__chain_over_budget__leading_tx)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'990'000);
    const auto weight = system::possible_narrow_cast<uint32_t>(parent.weight());
    const auto pooled = pool_populated(query, parent) && pool_populated(query, child);
    pool_template out{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, { 0, weight, 80'000 }));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(out.links.size(), 1u);
    BC_REQUIRE_EQUAL(out.links[0], query.to_tx(parent.hash(false)));
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_template__chain_over_budget__first_block_projected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'990'000);
    const auto weight = system::possible_narrow_cast<uint32_t>(parent.weight());
    const auto pooled = pool_populated(query, parent) && pool_populated(query, child);
    pool_template out{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(out, projection, { 0, weight, 80'000 }));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(projection.marks.size(), 2u);
    BC_REQUIRE_EQUAL(projection.blocks.size(), 1u);
    BC_REQUIRE(!projection.exhausted);
}

// get_template_txs
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_template_txs__parent_and_child__child_depends_on_parent)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'998'000);
    const auto pooled = pool_populated(query, parent) && pool_populated(query, child);
    const tx_links links{ query.to_tx(parent.hash(false)), query.to_tx(child.hash(false)) };
    template_txs out{};
    BC_REQUIRE(query.pool.get_template_txs(out, links));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE(out[0].wtxid == parent.hash(true));
    BC_REQUIRE_EQUAL(out[0].fee, 1'000u);
    BC_REQUIRE(out[0].parents.empty());
    BC_REQUIRE(out[1].wtxid == child.hash(true));
    BC_REQUIRE_EQUAL(out[1].fee, 1'000u);
    BC_REQUIRE_EQUAL(out[1].parents.size(), 1u);
    BC_REQUIRE_EQUAL(out[1].parents[0], 0u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_template_txs__not_pooled__integrity)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    template_txs out{};
    BC_REQUIRE(!query.pool.get_template_txs(out, { 0 }));
}

// get_pool_successors
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_successors__chain_over_budget__child_block)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'990'000);
    const auto weight = system::possible_narrow_cast<uint32_t>(parent.weight());
    const auto pooled = pool_populated(query, parent) && pool_populated(query, child);
    const pool_totals budget{ 0, weight, 80'000 };
    pool_template held{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(held, projection, budget));
    pool_templates out{};
    BC_REQUIRE(query.pool.get_pool_successors(out, projection, 3, budget));

    BC_REQUIRE(pooled);
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out[0].links.size(), 1u);
    BC_REQUIRE_EQUAL(out[0].links[0], query.to_tx(child.hash(false)));
    BC_REQUIRE_EQUAL(out[0].fees, 9'000u);
    BC_REQUIRE(out[0].witness_leaves.empty());
    BC_REQUIRE_EQUAL(projection.blocks.size(), 2u);
    BC_REQUIRE(projection.exhausted);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_successors__later_row__left_out)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto child = to_spend(parent.hash(false), 4'999'990'000);
    const auto weight = system::possible_narrow_cast<uint32_t>(parent.weight());
    const pool_totals budget{ 0, weight, 80'000 };
    const auto pooled_parent = pool_populated(query, parent);
    pool_template held{};
    pool_projection projection{};
    BC_REQUIRE(query.pool.get_pool_template(held, projection, budget));
    const auto pooled_child = pool_populated(query, child);
    pool_templates out{};
    BC_REQUIRE(query.pool.get_pool_successors(out, projection, 2, budget));

    BC_REQUIRE(pooled_parent);
    BC_REQUIRE(pooled_child);
    BC_REQUIRE(out.empty());
    BC_REQUIRE_EQUAL(projection.marks.size(), 1u);
    BC_REQUIRE(projection.exhausted);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_successors__exhausted__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    pool_projection projection{};
    projection.marks.resize(42);
    projection.exhausted = true;
    pool_templates out(1);
    BC_REQUIRE(query.pool.get_pool_successors(out, projection, 1, block_limit));
    BC_REQUIRE(out.empty());
    BC_REQUIRE_EQUAL(projection.marks.size(), 42u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_successors__marks_over_rows__integrity)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    pool_projection projection{};
    projection.marks.resize(42);
    pool_templates out{};
    BC_REQUIRE(!query.pool.get_pool_successors(out, projection, 1, block_limit));
}

BC_AUTO_TEST_SUITE_END()
