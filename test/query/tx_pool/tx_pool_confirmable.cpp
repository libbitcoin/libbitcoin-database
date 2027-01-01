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
using test::to_spend;
using test::genesis_coinbase;
using test::archive_pool;
using test::archive_confirm;
using test::pool_populated;

// get_tx_state

BC_AUTO_TEST_CASE(query_tx_pool__get_tx_state__unconflicted_chain__confirmable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(query.get_tx_state(query.to_tx(parent.hash(false))) == tx_state::confirmable);
    BC_REQUIRE(query.get_tx_state(query.to_tx(child.hash(false))) == tx_state::confirmable);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_tx_state__confirmed__not_confirmable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = to_spend(genesis_coinbase(), 1u);
    BC_REQUIRE(archive_pool(query, tx));
    BC_REQUIRE(!archive_confirm(query, tx).is_terminal());
    BC_REQUIRE(query.get_tx_state(query.to_tx(tx.hash(false))) != tx_state::confirmable);
    BC_REQUIRE(query.get_tx_state(tx_link{ 0 }) != tx_state::confirmable);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_tx_state__conflicted_and_child__not_confirmable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto conflicted = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(conflicted.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, conflicted));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, to_spend(genesis_coinbase(), 1u)).is_terminal());
    BC_REQUIRE(query.get_tx_state(query.to_tx(conflicted.hash(false))) != tx_state::confirmable);
    BC_REQUIRE(query.get_tx_state(query.to_tx(child.hash(false))) != tx_state::confirmable);
}

// get_confirmable_txs

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__empty__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    tx_links out{ 42 };
    BC_REQUIRE(query.pool.get_confirmable_txs(out, true));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__disabled__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.pool.buckets = 0;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    tx_links out{ 42 };
    BC_REQUIRE(query.pool.get_confirmable_txs(out, true));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__parent_and_child__pool_order)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_txs(out, true));
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out.front(), query.to_tx(parent.hash(false)).value);
    BC_REQUIRE_EQUAL(out.back(), query.to_tx(child.hash(false)).value);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__conflicted_and_child__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto conflicted = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(conflicted.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, conflicted));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, to_spend(genesis_coinbase(), 3u)).is_terminal());

    tx_links out{ 42 };
    BC_REQUIRE(query.pool.get_confirmable_txs(out, true));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__confirmed_parent__child_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, parent).is_terminal());

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_txs(out, true));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out.front(), query.to_tx(child.hash(false)).value);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__insufficient_context__excluded)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto other = to_spend(genesis_coinbase(), 4'999'997'000);
    const auto later = to_spend(genesis_coinbase(), 4'999'999'000);
    BC_REQUIRE(pool_populated(query, other, 7));
    BC_REQUIRE(pool_populated(query, later, 9));

    size_t count{};
    BC_REQUIRE(query.pool.set_pool_context(count, context{ bip113, 8, 9 }));
    BC_REQUIRE_EQUAL(count, 1u);

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_txs(out, true));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out.front(), query.to_tx(other.hash(false)).value);
}

// get_confirmable_times

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_times__disabled__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.pool.buckets = 0;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    pool_times out(1);
    BC_REQUIRE(query.pool.get_confirmable_times(out, true));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_times__parent_and_child__pool_order)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(query.set(parent));
    BC_REQUIRE(query.set(child));
    BC_REQUIRE(query.pool.set_pooled(query.to_tx(parent.hash(false)), parent, context{ bip113, 8, 9 }, 3));
    BC_REQUIRE(query.pool.set_pooled(query.to_tx(child.hash(false)), child, context{ bip113, 8, 9 }, 5));

    pool_times out{};
    BC_REQUIRE(query.pool.get_confirmable_times(out, true));
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out.front().tx, query.to_tx(parent.hash(false)).value);
    BC_REQUIRE_EQUAL(out.front().time, 3u);
    BC_REQUIRE_EQUAL(out.back().tx, query.to_tx(child.hash(false)).value);
    BC_REQUIRE_EQUAL(out.back().time, 5u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_times__conflicted_and_child__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto conflicted = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(conflicted.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, conflicted));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, to_spend(genesis_coinbase(), 3u)).is_terminal());

    pool_times out(1);
    BC_REQUIRE(query.pool.get_confirmable_times(out, true));
    BC_REQUIRE(out.empty());
}

// get_confirmable_fees

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_fees__empty__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    fee_rates out{ fee_rate{} };
    BC_REQUIRE(query.pool.get_confirmable_fees(out, true));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_fees__parent_and_child__totals)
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
    BC_REQUIRE(pool_populated(query, parent, 8));
    BC_REQUIRE(pool_populated(query, child, 9));

    fee_rates out{};
    BC_REQUIRE(query.pool.get_confirmable_fees(out, true));
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out.at(0).fee, 1'000u);
    BC_REQUIRE_EQUAL(out.at(0).bytes, parent.virtual_size());
    BC_REQUIRE_EQUAL(out.at(0).pooled_height, 8u);
    BC_REQUIRE_EQUAL(out.at(1).fee, 9'000u);
    BC_REQUIRE_EQUAL(out.at(1).bytes, child.virtual_size());
    BC_REQUIRE_EQUAL(out.at(1).pooled_height, 9u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_fees__conflicted_and_child__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto conflicted = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(conflicted.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, conflicted));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, to_spend(genesis_coinbase(), 3u)).is_terminal());

    fee_rates out{ fee_rate{} };
    BC_REQUIRE(query.pool.get_confirmable_fees(out, true));
    BC_REQUIRE(out.empty());
}

// get_confirmable_parents

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_parents__pooled_parent__parent)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));

    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    tx_links of_parent{};
    tx_links of_child{};
    BC_REQUIRE(query.pool.get_confirmable_parents(of_parent, parent_link, true));
    BC_REQUIRE(query.pool.get_confirmable_parents(of_child, child_link, true));
    BC_REQUIRE(of_parent.empty());
    BC_REQUIRE_EQUAL(of_child, tx_links{ parent_link.value });
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_parents__conflicted_parent__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, to_spend(genesis_coinbase(), 3u)).is_terminal());

    tx_links out{};
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_confirmable_parents(out, child_link, true));
    BC_REQUIRE(out.empty());
}

// get_confirmable_children

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_children__pooled_child__child)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));

    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    tx_links of_parent{};
    tx_links of_child{};
    BC_REQUIRE(query.pool.get_confirmable_children(of_parent, parent_link, true));
    BC_REQUIRE(query.pool.get_confirmable_children(of_child, child_link, true));
    BC_REQUIRE_EQUAL(of_parent, tx_links{ child_link.value });
    BC_REQUIRE(of_child.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_children__conflicted_child__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, to_spend(genesis_coinbase(), 3u)).is_terminal());

    tx_links out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    BC_REQUIRE(query.pool.get_confirmable_children(out, parent_link, true));
    BC_REQUIRE(out.empty());
}

// get_pooled_ancestry
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_tx_pool__get_pooled_ancestry__pooled_chain__rows_by_row)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 3u);
    const auto child = to_spend(parent.hash(false), 2u);
    const auto grandchild = to_spend(child.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(archive_pool(query, grandchild));

    pooled_rows out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    const auto grandchild_link = query.to_tx(grandchild.hash(false));
    BC_REQUIRE(query.pool.get_pooled_ancestry(out, { grandchild_link, child_link }));
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0].tx, parent_link.value);
    BC_REQUIRE_EQUAL(out[1].tx, child_link.value);
    BC_REQUIRE_EQUAL(out[2].tx, grandchild_link.value);
    BC_REQUIRE_EQUAL(out[0].link, query.pool.to_pool_row(parent_link).value);

    test::pool_totals totals{};
    BC_REQUIRE(query.get_pooled_totals(totals, grandchild_link));
    BC_REQUIRE_EQUAL(out[2].totals.fee, totals.fee);
    BC_REQUIRE_EQUAL(out[2].totals.weight, totals.weight);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pooled_ancestry__confirmed_parent__child_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, parent).is_terminal());

    pooled_rows out{};
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_pooled_ancestry(out, { child_link }));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out[0].tx, child_link.value);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pooled_ancestry__not_pooled__integrity)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    pooled_rows out{};
    BC_REQUIRE(!query.pool.get_pooled_ancestry(out, { 0 }));
}

// get_confirmable_ancestors

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_ancestors__pooled_chain__ancestors)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    const auto grandchild = to_spend(child.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(archive_pool(query, grandchild));

    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    const auto grandchild_link = query.to_tx(grandchild.hash(false));
    tx_links none{};
    tx_links ancestors{};
    BC_REQUIRE(query.pool.get_confirmable_ancestors(none, parent_link, true));
    BC_REQUIRE(query.pool.get_confirmable_ancestors(ancestors, grandchild_link, true));
    BC_REQUIRE(none.empty());
    BC_REQUIRE_EQUAL(ancestors.size(), two);
    BC_REQUIRE(system::contains(ancestors, parent_link.value));
    BC_REQUIRE(system::contains(ancestors, child_link.value));
}

// get_confirmable_descendants

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_descendants__pooled_chain__descendants)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    const auto grandchild = to_spend(child.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(archive_pool(query, grandchild));

    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    const auto grandchild_link = query.to_tx(grandchild.hash(false));
    tx_links none{};
    tx_links descendants{};
    BC_REQUIRE(query.pool.get_confirmable_descendants(none, grandchild_link, true));
    BC_REQUIRE(query.pool.get_confirmable_descendants(descendants, parent_link, true));
    BC_REQUIRE(none.empty());
    BC_REQUIRE_EQUAL(descendants.size(), two);
    BC_REQUIRE(system::contains(descendants, child_link.value));
    BC_REQUIRE(system::contains(descendants, grandchild_link.value));
}

// get_ancestor_totals

BC_AUTO_TEST_CASE(query_tx_pool__get_ancestor_totals__pooled_parent__both)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));

    fee_totals out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_ancestor_totals(out, parent_link, true));
    BC_REQUIRE_EQUAL(out.count, one);
    BC_REQUIRE_EQUAL(out.bytes, parent.virtual_size());

    BC_REQUIRE(query.pool.get_ancestor_totals(out, child_link, true));
    BC_REQUIRE_EQUAL(out.count, two);
    BC_REQUIRE_EQUAL(out.bytes, parent.virtual_size() + child.virtual_size());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_ancestor_totals__not_pooled__zero)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    BC_REQUIRE(archive_pool(query, to_spend(genesis_coinbase(), 2u)));

    fee_totals ancestor{};
    fee_totals descendant{};
    BC_REQUIRE(query.pool.get_ancestor_totals(ancestor, 0, true));
    BC_REQUIRE(query.pool.get_descendant_totals(descendant, 0, true));
    BC_REQUIRE_EQUAL(ancestor.count, 0u);
    BC_REQUIRE_EQUAL(descendant.count, 0u);
}

// get_descendant_totals

BC_AUTO_TEST_CASE(query_tx_pool__get_descendant_totals__pooled_child__both)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));

    fee_totals out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_descendant_totals(out, parent_link, true));
    BC_REQUIRE_EQUAL(out.count, two);
    BC_REQUIRE_EQUAL(out.bytes, parent.virtual_size() + child.virtual_size());

    BC_REQUIRE(query.pool.get_descendant_totals(out, child_link, true));
    BC_REQUIRE_EQUAL(out.count, one);
    BC_REQUIRE_EQUAL(out.bytes, child.virtual_size());
}

// get_pool_states

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_states__pooled_and_not__pooled_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));

    uint64_t fee{};
    pool_states out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_pooled_fee(fee, child_link));
    BC_REQUIRE(query.pool.get_pool_states(out, { 0u, parent_link.value, child_link.value }, true));
    BC_REQUIRE_EQUAL(out.size(), two);
    BC_REQUIRE(out.at(parent_link.value).state == tx_state::confirmable);
    BC_REQUIRE(out.at(child_link.value).state == tx_state::confirmable);
    BC_REQUIRE_EQUAL(out.at(child_link.value).fee, fee);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_states__conflicted_and_child__unconfirmable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, to_spend(genesis_coinbase(), 3u)).is_terminal());

    pool_states out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_pool_states(out, { parent_link.value, child_link.value }, true));
    BC_REQUIRE_EQUAL(out.size(), two);
    BC_REQUIRE(out.at(parent_link.value).state == tx_state::unconfirmable);
    BC_REQUIRE(out.at(child_link.value).state == tx_state::unconfirmable);
}

// get_pool_entries

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_entries__parent_and_child__relatives_and_totals)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));

    uint64_t fee{};
    pool_entries out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_pooled_fee(fee, child_link));
    BC_REQUIRE(query.pool.get_pool_entries(out, { 0u, parent_link.value, child_link.value }, true));
    BC_REQUIRE_EQUAL(out.size(), two);
    BC_REQUIRE_EQUAL(out.front().tx, parent_link.value);
    BC_REQUIRE_EQUAL(out.front().wtxid, parent.hash(true));
    BC_REQUIRE(out.front().parents.empty());
    BC_REQUIRE_EQUAL(out.front().children, tx_links{ child_link.value });
    BC_REQUIRE_EQUAL(out.front().ancestors.count, one);
    BC_REQUIRE_EQUAL(out.front().descendants.count, two);
    BC_REQUIRE_EQUAL(out.back().tx, child_link.value);
    BC_REQUIRE_EQUAL(out.back().totals.fee, fee);
    BC_REQUIRE_EQUAL(out.back().parents, tx_links{ parent_link.value });
    BC_REQUIRE(out.back().children.empty());
    BC_REQUIRE_EQUAL(out.back().ancestors.count, two);
    BC_REQUIRE_EQUAL(out.back().descendants.count, one);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_entries__conflicted_and_child__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));
    BC_REQUIRE(!archive_confirm(query, to_spend(genesis_coinbase(), 3u)).is_terminal());

    pool_entries out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_pool_entries(out, { parent_link.value, child_link.value }, true));
    BC_REQUIRE(out.empty());
}

// conflicts

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__rivals_with_conflicts__both)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_txs(out, true));
    BC_REQUIRE_EQUAL(out.size(), 2u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__rivals_without_conflicts__higher_fee)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_txs(out, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out.front(), query.to_tx(dear.hash(false)).value);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__rivals_without_conflicts_no_outcomes__higher_fee)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.maximum_outcomes = 0;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_txs(out, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out.front(), query.to_tx(dear.hash(false)).value);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_times__rivals_without_conflicts__higher_fee)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    pool_times out{};
    BC_REQUIRE(query.pool.get_confirmable_times(out, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out.front().tx, query.to_tx(dear.hash(false)).value);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_fees__rivals_without_conflicts__higher_fee)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    fee_rates out{};
    BC_REQUIRE(query.pool.get_confirmable_fees(out, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out.front().fee, 10'000u);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_states__rivals_without_conflicts__lower_fee_unconfirmable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    pool_states out{};
    const auto cheap_link = query.to_tx(cheap.hash(false));
    const auto dear_link = query.to_tx(dear.hash(false));
    BC_REQUIRE(query.pool.get_pool_states(out, { cheap_link.value, dear_link.value }, false));
    BC_REQUIRE(out.at(cheap_link.value).state == tx_state::unconfirmable);
    BC_REQUIRE(out.at(dear_link.value).state == tx_state::confirmable);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_states__rivals_with_conflicts__both_confirmable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    pool_states out{};
    const auto cheap_link = query.to_tx(cheap.hash(false));
    const auto dear_link = query.to_tx(dear.hash(false));
    BC_REQUIRE(query.pool.get_pool_states(out, { cheap_link.value, dear_link.value }, true));
    BC_REQUIRE(out.at(cheap_link.value).state == tx_state::confirmable);
    BC_REQUIRE(out.at(dear_link.value).state == tx_state::confirmable);
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_entries__rivals_without_conflicts__higher_fee_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    pool_entries out{};
    const auto cheap_link = query.to_tx(cheap.hash(false));
    const auto dear_link = query.to_tx(dear.hash(false));
    BC_REQUIRE(query.pool.get_pool_entries(out, { cheap_link.value, dear_link.value }, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out.front().tx, dear_link.value);
}

// Parent (1,010) and its 70 children (1,000 each) outbid the rival (10,000).
BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__children_over_members_outbid_rival__parent_and_children)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_txs(out, false));
    BC_REQUIRE_EQUAL(out.size(), 71u);
    BC_REQUIRE_EQUAL(out.front(), query.to_tx(parent.hash(false)).value);
}

// Rival (80,000) outbids the parent (1,010) and its 70 children (1,000 each).
BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_txs__rival_outbids_children_over_members__rival_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'920'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_txs(out, false));
    BC_REQUIRE_EQUAL(out, tx_links{ query.to_tx(rival.hash(false)).value });
}

// Parent (1,010) and its 70 children (1,000 each) outbid the rival (10,000).
BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_fees__children_over_members_outbid_rival__parent_and_children)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    fee_rates out{};
    BC_REQUIRE(query.pool.get_confirmable_fees(out, false));
    BC_REQUIRE_EQUAL(out.size(), 71u);
    BC_REQUIRE_EQUAL(out.front().fee, 1'010u);
    BC_REQUIRE_EQUAL(out.back().fee, 1'000u);
}

// Parent (1,010) and its 70 children (1,000 each) outbid the rival (10,000).
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_states__children_over_members_outbid_rival__rival_unconfirmable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    pool_states out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto rival_link = query.to_tx(rival.hash(false));
    BC_REQUIRE(query.pool.get_pool_states(out, { parent_link.value, rival_link.value }, false));
    BC_REQUIRE(out.at(parent_link.value).state == tx_state::confirmable);
    BC_REQUIRE(out.at(rival_link.value).state == tx_state::unconfirmable);
}

// Rival (80,000) outbids the parent (1,010) and its 70 children (1,000 each).
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_states__rival_outbids_children_over_members__parent_unconfirmable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'920'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    pool_states out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto rival_link = query.to_tx(rival.hash(false));
    BC_REQUIRE(query.pool.get_pool_states(out, { parent_link.value, rival_link.value }, false));
    BC_REQUIRE(out.at(parent_link.value).state == tx_state::unconfirmable);
    BC_REQUIRE(out.at(rival_link.value).state == tx_state::confirmable);
}

// Parent (1,010) and its 70 children (1,000 each) outbid the rival (10,000).
BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_children__children_over_members_outbid_rival__children)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_children(out, query.to_tx(parent.hash(false)), false));
    BC_REQUIRE_EQUAL(out.size(), 70u);
}

// Rival (80,000) outbids the parent (1,010) and its 70 children (1,000 each).
BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_children__rival_outbids_children_over_members__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'920'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    tx_links out{};
    BC_REQUIRE(query.pool.get_confirmable_children(out, query.to_tx(parent.hash(false)), false));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_confirmable_children__child_of_lower_fee_rival__by_conflicts)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));
    const auto child = to_spend(cheap.hash(false), 4'999'998'000);
    BC_REQUIRE(pool_populated(query, child));

    const auto cheap_link = query.to_tx(cheap.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    tx_links with{};
    tx_links without{};
    BC_REQUIRE(query.pool.get_confirmable_children(with, cheap_link, true));
    BC_REQUIRE(query.pool.get_confirmable_children(without, cheap_link, false));
    BC_REQUIRE_EQUAL(with, tx_links{ child_link.value });
    BC_REQUIRE(without.empty());
}

// get_pool_components

static transaction to_spend_at(const system::hash_digest& hash, uint32_t index,
    uint64_t value) NOEXCEPT
{
    const input input{ point{ hash, index }, script{}, max_uint32 };
    return { 1u, inputs{ input }, outputs{ output{ value, script{} } }, 0u };
}

static transaction to_fan(const system::hash_digest& hash) NOEXCEPT
{
    const input input{ point{ hash, 0 }, script{}, max_uint32 };
    const output output{ 2'000'000'000, script{} };
    return { 1u, inputs{ input }, outputs{ output, output }, 0u };
}

// Pool count rivals of the genesis coinbase, returning the first.
static bool pool_rivals(tx_link& first, test::query_accessor& query,
    size_t count) NOEXCEPT
{
    for (size_t rival{}; rival < count; ++rival)
    {
        const auto tx = to_spend(genesis_coinbase(), 4'999'990'000 - rival);
        if (!pool_populated(query, tx))
            return false;

        if (is_zero(rival))
            first = query.to_tx(tx.hash(false));
    }

    return true;
}

// Receipts of no value funded by each of the txs.
static pool_receipts to_receipts(const tx_links& links) NOEXCEPT
{
    pool_receipts out{};
    for (const auto link: links)
        out.push_back({ link, 0, {} });

    return out;
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__disabled__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(query.set(cheap));
    BC_REQUIRE(query.set(dear));

    pool_components out{ {} };
    const auto cheap_link = query.to_tx(cheap.hash(false));
    BC_REQUIRE(query.pool.get_pool_components(out, to_receipts({ cheap_link.value })));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__parent_and_child__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = to_spend(genesis_coinbase(), 2u);
    const auto child = to_spend(parent.hash(false), 1u);
    BC_REQUIRE(archive_pool(query, parent));
    BC_REQUIRE(archive_pool(query, child));

    pool_components out{ {} };
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_pool_components(out, to_receipts({ parent_link.value, child_link.value })));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__rivals__one_complete)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    pool_components out{};
    const auto cheap_link = query.to_tx(cheap.hash(false));
    const auto dear_link = query.to_tx(dear.hash(false));
    BC_REQUIRE(query.pool.get_pool_components(out, to_receipts({ cheap_link.value, dear_link.value })));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE(out.front().complete);
    BC_REQUIRE_EQUAL(out.front().txs, (tx_links{ cheap_link.value, dear_link.value }));
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__child_of_rival__rivals_included)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    const auto child = to_spend(cheap.hash(false), 4'999'998'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));
    BC_REQUIRE(pool_populated(query, child));

    pool_components out{};
    const auto cheap_link = query.to_tx(cheap.hash(false));
    const auto dear_link = query.to_tx(dear.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    BC_REQUIRE(query.pool.get_pool_components(out, to_receipts({ child_link.value })));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE(out.front().complete);
    BC_REQUIRE_EQUAL(out.front().txs, (tx_links{ cheap_link.value, dear_link.value, child_link.value }));
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__separate_rivals__two)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto fan = to_fan(genesis_coinbase());
    const auto first_cheap = to_spend_at(fan.hash(false), 0, 1'999'999'000);
    const auto first_dear = to_spend_at(fan.hash(false), 0, 1'999'990'000);
    const auto second_cheap = to_spend_at(fan.hash(false), 1, 1'999'999'000);
    const auto second_dear = to_spend_at(fan.hash(false), 1, 1'999'990'000);
    BC_REQUIRE(pool_populated(query, fan));
    BC_REQUIRE(pool_populated(query, first_cheap));
    BC_REQUIRE(pool_populated(query, first_dear));
    BC_REQUIRE(pool_populated(query, second_cheap));
    BC_REQUIRE(pool_populated(query, second_dear));

    pool_components out{};
    const auto fan_link = query.to_tx(fan.hash(false));
    const auto first_cheap_link = query.to_tx(first_cheap.hash(false));
    const auto first_dear_link = query.to_tx(first_dear.hash(false));
    const auto second_cheap_link = query.to_tx(second_cheap.hash(false));
    const auto second_dear_link = query.to_tx(second_dear.hash(false));
    BC_REQUIRE(query.pool.get_pool_components(out, to_receipts({ fan_link.value, second_dear_link.value, first_cheap_link.value })));
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE(out.front().complete);
    BC_REQUIRE(out.back().complete);
    BC_REQUIRE_EQUAL(out.front().txs, (tx_links{ first_cheap_link.value, first_dear_link.value }));
    BC_REQUIRE_EQUAL(out.back().txs, (tx_links{ second_cheap_link.value, second_dear_link.value }));
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__over_maximum_members__incomplete)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    tx_link first{};
    constexpr auto maximum = system::pool::algorithm::maximum_members;
    BC_REQUIRE(pool_rivals(first, query, add1(maximum)));

    pool_components out{};
    BC_REQUIRE(query.pool.get_pool_components(out, to_receipts({ first.value })));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE(!out.front().complete);
    BC_REQUIRE(!out.front().exact);
    BC_REQUIRE_EQUAL(out.front().txs.size(), maximum);
    BC_REQUIRE(out.front().pessimistic.empty());
    BC_REQUIRE(out.front().optimistic.empty());
    BC_REQUIRE(out.front().expected.empty());
}

// Parent (1,010) and its 70 children (1,000 each) outbid the rival (10,000).
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__children_over_members_outbid_rival__incomplete_expected_without_rival)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    pool_components out{};
    constexpr auto maximum = system::pool::algorithm::maximum_members;
    const auto parent_link = query.to_tx(parent.hash(false));
    BC_REQUIRE(query.pool.get_pool_components(out, to_receipts({ parent_link.value })));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE(!out.front().complete);
    BC_REQUIRE(!out.front().exact);
    BC_REQUIRE_EQUAL(out.front().txs.size(), maximum);
    BC_REQUIRE_EQUAL(out.front().expected.size(), sub1(maximum));
    BC_REQUIRE_EQUAL(out.front().expected.front(), parent_link.value);
}

// Rival (80,000) outbids the parent (1,010) and its 70 children (1,000 each).
BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__rival_outbids_children_over_members__incomplete_expected_rival)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto parent = test::to_brood(70, 71'428'557);
    const auto rival = to_spend(genesis_coinbase(), 4'999'920'000);
    BC_REQUIRE(pool_populated(query, parent));
    BC_REQUIRE(pool_populated(query, rival));
    BC_REQUIRE(test::pool_children(query, parent.hash(false), 70, 71'427'557));

    pool_components out{};
    const auto parent_link = query.to_tx(parent.hash(false));
    const auto rival_link = query.to_tx(rival.hash(false));
    BC_REQUIRE(query.pool.get_pool_components(out, to_receipts({ parent_link.value })));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE(!out.front().complete);
    BC_REQUIRE_EQUAL(out.front().expected, tx_links{ rival_link.value });
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__rival_receipts__least_most_and_expected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));

    pool_components out{};
    const auto cheap_link = query.to_tx(cheap.hash(false));
    const auto dear_link = query.to_tx(dear.hash(false));
    const pool_receipts receipts{ { cheap_link.value, 9, {} }, { dear_link.value, 7, {} } };
    BC_REQUIRE(query.pool.get_pool_components(out, receipts));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE(out.front().exact);
    BC_REQUIRE_EQUAL(out.front().pessimistic, tx_links{ dear_link.value });
    BC_REQUIRE_EQUAL(out.front().optimistic, tx_links{ cheap_link.value });
    BC_REQUIRE_EQUAL(out.front().expected, tx_links{ dear_link.value });
}

BC_AUTO_TEST_CASE(query_tx_pool__get_pool_components__spent_receipt__spend_least)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto cheap = to_spend(genesis_coinbase(), 4'999'999'000);
    const auto dear = to_spend(genesis_coinbase(), 4'999'990'000);
    const auto child = to_spend(cheap.hash(false), 4'999'998'000);
    BC_REQUIRE(pool_populated(query, cheap));
    BC_REQUIRE(pool_populated(query, dear));
    BC_REQUIRE(pool_populated(query, child));

    pool_components out{};
    const auto cheap_link = query.to_tx(cheap.hash(false));
    const auto dear_link = query.to_tx(dear.hash(false));
    const auto child_link = query.to_tx(child.hash(false));
    const pool_receipts receipts{ { cheap_link.value, 5, { child_link.value } }, { dear_link.value, 3, {} } };
    BC_REQUIRE(query.pool.get_pool_components(out, receipts));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE(out.front().exact);
    BC_REQUIRE_EQUAL(out.front().optimistic, tx_links{ dear_link.value });
    BC_REQUIRE_EQUAL(out.front().pessimistic, (tx_links{ cheap_link.value, child_link.value }));
}

BC_AUTO_TEST_SUITE_END()
