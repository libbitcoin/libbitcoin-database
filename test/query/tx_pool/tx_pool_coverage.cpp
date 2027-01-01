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

// Spend of the output of each parent at index.
static transaction to_join(const system::hashes& parents, uint32_t index,
    const outputs& outs) NOEXCEPT
{
    inputs ins{};
    for (const auto& parent: parents)
        ins.emplace_back(point{ parent, index }, script{}, max_uint32);

    return { 1u, ins, outs, 0u };
}

// Txs of each template of each slot.
using relayed = std::vector<std::pair<size_t,
    std::vector<database::tx_links>>>;
static relayed to_relayed(const database::pool_relays& relays) NOEXCEPT
{
    relayed out{};
    for (const auto& relay: relays)
    {
        out.emplace_back(relay.slot, std::vector<database::tx_links>{});
        for (const auto& rows: relay.templates)
        {
            out.back().second.emplace_back();
            for (const auto& row: rows)
                out.back().second.back().push_back(row.tx);
        }
    }

    return out;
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

// get_pool_change
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_lack__no_lack__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(genesis_coinbase(), 5'000'000'000));
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx);
    algorithm::lack_t lack{};
    std::vector<size_t> parents{ 42 };
    const auto lacks = query.pool.get_pool_lack(lack, parents, graph, 1'000);

    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE(!lacks);
    BC_REQUIRE(parents.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_lack__unpaid_child_of_candidate__true_parent_position_and_lack_of_cost_added)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 5'000'000'000);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, parent);
    pool_candidate(txs, query, to_spend(parent.hash(false), 5'000'000'000));
    txs.back()->inputs_ptr()->front()->prevout = parent.outputs_ptr()->front();
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx) && query.pool.get_pool_candidate(graph, *txs.back(), ctx);
    algorithm::lack_t lack{ 1, 1 };
    std::vector<size_t> parents{};
    const auto lacks = query.pool.get_pool_lack(lack, parents, graph, 1'000);

    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE(lacks);
    BC_REQUIRE_EQUAL(parents.size(), one);
    BC_REQUIRE_EQUAL(parents.front(), zero);
    BC_REQUIRE(lack.in > one);
    BC_REQUIRE_EQUAL(lack.out, lack.in);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_lack__paying_child_of_candidate__false_lack_not_changed)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 5'000'000'000);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, parent);
    pool_candidate(txs, query, to_spend(parent.hash(false), 4'000'000'000));
    txs.back()->inputs_ptr()->front()->prevout = parent.outputs_ptr()->front();
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx) && query.pool.get_pool_candidate(graph, *txs.back(), ctx);
    algorithm::lack_t lack{ 1, 1 };
    std::vector<size_t> parents{};
    const auto lacks = query.pool.get_pool_lack(lack, parents, graph, 1'000);

    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE(!lacks);
    BC_REQUIRE_EQUAL(lack.in, one);
    BC_REQUIRE_EQUAL(lack.out, one);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_lack__unpaid_child_of_pooled__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 5'000'000'000);
    const auto pooled = pool_populated(query, parent);
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(parent.hash(false), 5'000'000'000));
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx);
    algorithm::lack_t lack{ 1, 1 };
    std::vector<size_t> parents{};
    const auto lacks = query.pool.get_pool_lack(lack, parents, graph, 1'000);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE(!lacks);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_lack__unpaid_rival_of_candidate__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    transaction_cptrs txs{};
    const auto populated = pool_candidate(txs, query, to_spend(genesis_coinbase(), 5'000'000'000)) && pool_candidate(txs, query, to_spend(genesis_coinbase(), 4'999'999'999));
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx) && query.pool.get_pool_candidate(graph, *txs.back(), ctx);
    algorithm::lack_t lack{ max_uint64, max_uint64 };
    std::vector<size_t> parents{};
    const auto lacks = query.pool.get_pool_lack(lack, parents, graph, 1'000);

    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE(!lacks);
}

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

// A kept parent's surplus pays for a child of no fee.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_change__unpaid_child_of_kept__paid_by_parent)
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
    database::pool_graph graph{};
    const context ctx{ bip113, 8, 9 };
    const auto built = query.pool.get_pool_candidate(graph, *txs.front(), ctx);
    const auto rate = 1'000'000_u64 / (parent.virtual_size() + child.virtual_size());
    size_t lacking{}, lacking_above{};
    algorithm::kept_t kept{}, above{};
    const auto renewed = query.pool.get_pool_kept(lacking, kept, rate, block_limit);
    const auto renewed_above = query.pool.get_pool_kept(lacking_above, above, add1(rate), block_limit);
    bool at_rate{}, above_rate{};
    algorithm::change_t change{}, unchanged{};
    const auto at_rate_ec = query.pool.get_pool_change(at_rate, change, kept, graph, { 0 }, rate, block_limit);
    const auto above_rate_ec = query.pool.get_pool_change(above_rate, unchanged, above, graph, { 0 }, add1(rate), block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(populated);
    BC_REQUIRE(built);
    BC_REQUIRE(renewed);
    BC_REQUIRE_EQUAL(lacking, zero);
    BC_REQUIRE(renewed_above);
    BC_REQUIRE_EQUAL(lacking_above, zero);
    BC_REQUIRE_EQUAL(at_rate_ec, error::success);
    BC_REQUIRE(at_rate);
    BC_REQUIRE_EQUAL(above_rate_ec, error::success);
    BC_REQUIRE(!above_rate);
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
    const auto rate = 2'000'000_u64 / (fan.virtual_size() + child.virtual_size());
    const std::vector<uint64_t> at_rate{ rate }, above_rate{ add1(rate) };
    std::vector<algorithm::kept_t> kept(1), above(1);
    database::pool_relays held{}, held_above{}, rows{}, rows_above{};
    const auto holds = query.pool.get_pool_relay(held, kept, { fan_link }, 1, at_rate, block_limit);
    const auto holds_above = query.pool.get_pool_relay(held_above, above, { fan_link }, 1, above_rate, block_limit);
    const auto at = query.pool.get_pool_relay(rows, kept, { child_link }, 1, at_rate, block_limit);
    const auto over = query.pool.get_pool_relay(rows_above, above, { child_link }, 1, above_rate, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(holds);
    BC_REQUIRE(holds_above);
    BC_REQUIRE(to_relayed(held) == relayed({ { 0, { { fan_link.value } } } }));
    BC_REQUIRE_EQUAL(held_above.size(), 1u);
    BC_REQUIRE(at);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 0, { { child_link.value } } } }));
    BC_REQUIRE(over);
    BC_REQUIRE(rows_above.empty());
}

// The slot holds neither, so the child is pooled for it with the parent.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__parent_not_held__parent_out_with_child)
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
    const auto rate = 2'000'000_u64 / (fan.virtual_size() + child.virtual_size());
    std::vector<algorithm::kept_t> kept(1);
    database::pool_relays rows{}, again{};
    const auto relays = query.pool.get_pool_relay(rows, kept, { child_link }, 1, std::vector<uint64_t>{ rate }, block_limit);
    const auto repeated = query.pool.get_pool_relay(again, kept, { fan_link, child_link }, 1, std::vector<uint64_t>{ rate }, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 0, { { fan_link.value, child_link.value } } } }));
    BC_REQUIRE(repeated);
    BC_REQUIRE(again.empty());
}

// The last of the chain pays for all three at the rate of slot 0 and not at that of slot 1.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__chain_asked_in_turn_last_pays__all_out_for_slot_of_rate)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto low = to_spend(genesis_coinbase(), 5'000'000'000);
    const auto mid = to_spend(low.hash(false), 5'000'000'000);
    const auto high = to_spend(mid.hash(false), 4'999'997'000);
    const auto pooled = pool_populated(query, low) && pool_populated(query, mid) && pool_populated(query, high);
    const auto low_link = query.to_tx(low.hash(false));
    const auto mid_link = query.to_tx(mid.hash(false));
    const auto high_link = query.to_tx(high.hash(false));
    const auto rate = 3'000'000_u64 / (low.virtual_size() + mid.virtual_size() + high.virtual_size());
    const std::vector<uint64_t> rates{ rate, add1(rate) };
    std::vector<algorithm::kept_t> kept(2);
    database::pool_relays rows{};
    const auto relays = query.pool.get_pool_relay(rows, kept, { low_link, mid_link, high_link }, 0b11, rates, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 0, { { low_link.value, mid_link.value, high_link.value } } } }));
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
    const auto fan_link = query.to_tx(fan.hash(false));
    const auto sibling_link = query.to_tx(sibling.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    const auto rate = 2'000'000_u64 / (fan.virtual_size() + child.virtual_size());
    const std::vector<uint64_t> rates{ rate, rate };
    std::vector<algorithm::kept_t> kept(2);
    database::pool_relays held{}, rows{};
    const auto holds_fan = query.pool.get_pool_relay(held, kept, { fan_link }, 0b11, rates, block_limit);
    const auto holds_sibling = query.pool.get_pool_relay(held, kept, { sibling_link }, 0b01, rates, block_limit);
    const auto relays = query.pool.get_pool_relay(rows, kept, { child_link }, 0b11, rates, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(holds_fan);
    BC_REQUIRE(holds_sibling);
    BC_REQUIRE(to_relayed(held) == relayed({ { 0, { { sibling_link.value } } } }));
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 1, { { child_link.value } } } }));
}

// Slot 0 holds the rival, which the tx of fee 1,500 cannot pay for with itself; slot 1 lacks it.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__rival_held_not_paid__other_slot_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto rival = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto tx = to_spend(genesis_coinbase(), 4'999'998'500);
    const auto pooled = pool_populated(query, rival) && pool_populated(query, tx);
    const auto rival_link = query.to_tx(rival.hash(false));
    const auto link = query.to_tx(tx.hash(false));
    const auto rate = 1'000'000_u64 / rival.virtual_size();
    const std::vector<uint64_t> rates{ rate, rate };
    std::vector<algorithm::kept_t> kept(2);
    database::pool_relays held{}, rows{};
    const auto holds = query.pool.get_pool_relay(held, kept, { rival_link }, 0b01, rates, block_limit);
    const auto relays = query.pool.get_pool_relay(rows, kept, { link }, 0b11, rates, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(holds);
    BC_REQUIRE_EQUAL(held.size(), 1u);
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 1, { { link.value } } } }));
}

// Slot 0 holds the rival, which the tx of fee 2,000 pays for with itself; slot 1 lacks it.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__rival_held_paid__both_slots)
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
    const auto rival_link = query.to_tx(rival.hash(false));
    const auto link = query.to_tx(tx.hash(false));
    const auto rate = 1'000'000_u64 / rival.virtual_size();
    const std::vector<uint64_t> rates{ rate, rate };
    std::vector<algorithm::kept_t> kept(2);
    database::pool_relays held{}, rows{};
    const auto holds = query.pool.get_pool_relay(held, kept, { rival_link }, 0b01, rates, block_limit);
    const auto relays = query.pool.get_pool_relay(rows, kept, { link }, 0b11, rates, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(holds);
    BC_REQUIRE_EQUAL(held.size(), 1u);
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 0, { { link.value } } }, { 1, { { link.value } } } }));
}

// The relay decision is not bounded by the outcomes setting.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__rival_held_paid_no_outcomes__both_slots)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.maximum_outcomes = 0;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto rival = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto tx = to_spend(genesis_coinbase(), 4'999'998'000);
    const auto pooled = pool_populated(query, rival) && pool_populated(query, tx);
    const auto rival_link = query.to_tx(rival.hash(false));
    const auto link = query.to_tx(tx.hash(false));
    const auto rate = 1'000'000_u64 / rival.virtual_size();
    const std::vector<uint64_t> rates{ rate, rate };
    std::vector<algorithm::kept_t> kept(2);
    database::pool_relays held{}, rows{};
    const auto holds = query.pool.get_pool_relay(held, kept, { rival_link }, 0b01, rates, block_limit);
    const auto relays = query.pool.get_pool_relay(rows, kept, { link }, 0b11, rates, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(holds);
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 0, { { link.value } } }, { 1, { { link.value } } } }));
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
    std::vector<algorithm::kept_t> kept(1);
    database::pool_relays rows{};
    BC_REQUIRE(!query.pool.get_pool_relay(rows, kept, { 0 }, 1, std::vector<uint64_t>{ 0 }, block_limit));
}

// Each tx of the chain pays for itself, so a template may end at any.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__chain_over_limit__templates_within_limit)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto first = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto second = to_spend(first.hash(false), 4'999'998'000);
    const auto third = to_spend(second.hash(false), 4'999'997'000);
    const auto pooled = pool_populated(query, first) && pool_populated(query, second) && pool_populated(query, third);
    const auto first_link = query.to_tx(first.hash(false));
    const auto second_link = query.to_tx(second.hash(false));
    const auto third_link = query.to_tx(third.hash(false));
    auto limit = block_limit;
    limit.weight = system::possible_narrow_cast<uint32_t>(first.weight() + second.weight());
    std::vector<algorithm::kept_t> kept(1);
    database::pool_relays rows{};
    const auto relays = query.pool.get_pool_relay(rows, kept, { third_link }, 1, std::vector<uint64_t>{ 1'000 }, limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 0, { { first_link.value, second_link.value }, { third_link.value } } } }));
}

// The unpaid parent does not end the template, so is moved to that of the child that pays.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__payer_over_limit__payee_moved_with_payer)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto first = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto low = to_spend(first.hash(false), 4'999'999'000);
    const auto high = to_spend(low.hash(false), 4'999'997'000);
    const auto pooled = pool_populated(query, first) && pool_populated(query, low) && pool_populated(query, high);
    const auto first_link = query.to_tx(first.hash(false));
    const auto low_link = query.to_tx(low.hash(false));
    const auto high_link = query.to_tx(high.hash(false));
    const auto rate = 1'000'000_u64 / first.virtual_size();
    auto limit = block_limit;
    limit.weight = system::possible_narrow_cast<uint32_t>(low.weight() + high.weight());
    std::vector<algorithm::kept_t> kept(1);
    database::pool_relays rows{};
    const auto relays = query.pool.get_pool_relay(rows, kept, { first_link, low_link, high_link }, 1, std::vector<uint64_t>{ rate }, limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 0, { { first_link.value }, { low_link.value, high_link.value } } } }));
}

// At 1,000 the fan, left and right cost 69 each, and the others 101 each.
// First and second pay 200 each, so cover left and right only together.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_relay__payers_spend_both_payees__one_template)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const outputs two_outputs{ output{ 1'000'000'000, script{} }, output{ 1'499'999'965, script{} } };
    const auto fan = to_fan(genesis_coinbase(), 2'499'999'965);
    const auto left = to_join({ fan.hash(false) }, 0, two_outputs);
    const auto right = to_join({ fan.hash(false) }, 1, two_outputs);
    const auto first = to_join({ left.hash(false), right.hash(false) }, 0, { output{ 1'999'999'800, script{} } });
    const auto second = to_join({ left.hash(false), right.hash(false) }, 1, { output{ 2'999'999'730, script{} } });
    const auto last = to_join({ first.hash(false), second.hash(false) }, 0, { output{ 4'999'999'428, script{} } });
    const auto pooled = pool_populated(query, fan) && pool_populated(query, left) && pool_populated(query, right) && pool_populated(query, first) && pool_populated(query, second) && pool_populated(query, last);
    const auto fan_link = query.to_tx(fan.hash(false));
    const auto left_link = query.to_tx(left.hash(false));
    const auto right_link = query.to_tx(right.hash(false));
    const auto first_link = query.to_tx(first.hash(false));
    const auto second_link = query.to_tx(second.hash(false));
    const auto last_link = query.to_tx(last.hash(false));
    auto limit = block_limit;
    limit.weight = system::possible_narrow_cast<uint32_t>(left.weight() + right.weight() + first.weight() + second.weight());
    std::vector<algorithm::kept_t> kept(1);
    database::pool_relays rows{};
    const auto relays = query.pool.get_pool_relay(rows, kept, { fan_link, last_link }, 1, std::vector<uint64_t>{ 1'000 }, limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(relays);
    BC_REQUIRE(to_relayed(rows) == relayed({ { 0, { { fan_link.value }, { left_link.value, right_link.value, first_link.value, second_link.value }, { last_link.value } } } }));
}

// get_pool_kept (marked)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_kept__row_marked_for_slot__other_row_not_asked)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto fan = to_fan(genesis_coinbase(), 2'499'999'000);
    const auto child = to_spend_at(fan.hash(false), 0, 2'499'998'000);
    const auto pooled = pool_populated(query, fan) && pool_populated(query, child);
    const auto fan_row = query.pool.to_pool_row(query.to_tx(fan.hash(false))).value;
    std::vector<uint64_t> marks(2);
    marks.at(fan_row) = 0b10;
    size_t lacking{}, lacking_other{};
    algorithm::kept_t kept{}, other{};
    const auto renewed = query.pool.get_pool_kept(lacking, kept, marks, 0b10, 0, block_limit);
    const auto renewed_other = query.pool.get_pool_kept(lacking_other, other, marks, 0b01, 0, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(renewed);
    BC_REQUIRE_EQUAL(lacking, zero);
    BC_REQUIRE_EQUAL(fan_row, 0u);
    BC_REQUIRE_EQUAL(kept.templates.size(), one);
    BC_REQUIRE(kept.templates.front() > algorithm::left_out);
    BC_REQUIRE(renewed_other);
    BC_REQUIRE_EQUAL(lacking_other, zero);
    BC_REQUIRE(other.templates.empty());
}

// The row kept for the slot leaves once confirmed, whether or not marked.
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_kept__no_slots_row_kept_confirmed__leaves)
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
    const std::vector<uint64_t> marks{ 1 };
    size_t before{}, after{};
    algorithm::kept_t kept{};
    const auto renewed_before = query.pool.get_pool_kept(before, kept, marks, 1, 0, block_limit);
    const auto placed = kept.templates.front() > algorithm::left_out;
    const auto confirmed = !archive_confirm(query, tx).is_terminal();
    const auto renewed_after = query.pool.get_pool_kept(after, kept, marks, 0, 0, block_limit);

    BC_REQUIRE(pooled);
    BC_REQUIRE(renewed_before);
    BC_REQUIRE_EQUAL(before, zero);
    BC_REQUIRE(placed);
    BC_REQUIRE(confirmed);
    BC_REQUIRE(renewed_after);
    BC_REQUIRE_EQUAL(after, zero);
    BC_REQUIRE_EQUAL(kept.templates.front(), algorithm::unpooled);
}

BC_AUTO_TEST_SUITE_END()
