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
#include "../test.hpp"
#include "../mocks/blocks.hpp"
#include "../mocks/chunk_store.hpp"

BC_FIXTURE_TEST_SUITE(query_confirmed_tests, test::directory_setup_fixture)

BC_AUTO_TEST_CASE(query_confirmed__is_candidate_block__push_pop_candidate__expected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, context{ 0, 1, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block2, context{ 0, 2, 0 }, {}, false, false));
    BC_REQUIRE(query.is_candidate_header(0));
    BC_REQUIRE(!query.is_candidate_header(1));
    BC_REQUIRE(!query.is_candidate_header(2));

    BC_REQUIRE(query.push_candidate(1));
    BC_REQUIRE(query.is_candidate_header(1));

    BC_REQUIRE(query.push_candidate(2));
    BC_REQUIRE(query.is_candidate_header(2));

    BC_REQUIRE(query.pop_candidate());
    BC_REQUIRE(query.is_candidate_header(0));
    BC_REQUIRE(query.is_candidate_header(1));
    BC_REQUIRE(!query.is_candidate_header(2));

    BC_REQUIRE(query.pop_candidate());
    BC_REQUIRE(query.is_candidate_header(0));
    BC_REQUIRE(!query.is_candidate_header(1));
    BC_REQUIRE(!query.is_candidate_header(2));

    // Terminal returns false.
    BC_REQUIRE(!query.is_candidate_header(database::header_link::terminal));
}

BC_AUTO_TEST_CASE(query_confirmed__is_candidate_extension__candidates__expected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1.header(), context{ 0, 1, 0 }, {}, false));
    BC_REQUIRE(query.set(test::block2.header(), context{ 0, 2, 0 }, {}, false));
    BC_REQUIRE(!query.is_candidate_extension(0));
    BC_REQUIRE(!query.is_candidate_extension(1));

    BC_REQUIRE(query.push_candidate(1));
    BC_REQUIRE(query.push_candidate(2));
    BC_REQUIRE(query.is_candidate_extension(1));
    BC_REQUIRE(!query.is_candidate_extension(2));

    BC_REQUIRE(query.set(test::block1, false, false));
    BC_REQUIRE(!query.is_candidate_extension(1));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_block__push_pop_confirmed__expected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, context{ 0, 1, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block2, context{ 0, 2, 0 }, {}, false, false));
    BC_REQUIRE(query.is_confirmed_block(0));
    BC_REQUIRE(!query.is_confirmed_block(1));
    BC_REQUIRE(!query.is_confirmed_block(2));

    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(query.is_confirmed_block(1));

    BC_REQUIRE(query.push_confirmed(2, false));
    BC_REQUIRE(query.is_confirmed_block(2));

    BC_REQUIRE(query.pop_confirmed());
    BC_REQUIRE(query.is_confirmed_block(0));
    BC_REQUIRE(query.is_confirmed_block(1));
    BC_REQUIRE(!query.is_confirmed_block(2));

    BC_REQUIRE(query.pop_confirmed());
    BC_REQUIRE(query.is_confirmed_block(0));
    BC_REQUIRE(!query.is_confirmed_block(1));
    BC_REQUIRE(!query.is_confirmed_block(2));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_tx__confirm__expected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, context{ 0, 1, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block2, context{ 0, 2, 0 }, {}, false, false));
    BC_REQUIRE(query.is_confirmed_tx(0));
    BC_REQUIRE(!query.is_confirmed_tx(1));
    BC_REQUIRE(!query.is_confirmed_tx(2));

    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(!query.is_confirmed_tx(1));
    BC_REQUIRE(query.set_strong(1));
    BC_REQUIRE(query.is_confirmed_tx(1));

    // Ordering between strong and confirmed is unimportant.
    BC_REQUIRE(query.set_strong(2));
    BC_REQUIRE(!query.is_confirmed_tx(2));
    BC_REQUIRE(query.push_confirmed(2, false));
    BC_REQUIRE(query.is_confirmed_tx(2));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_input__genesis__true)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(0, 0)));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_input__unconfirmed__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, context{ 0, 1, 0 }, {}, false, false));

    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 0)));
    BC_REQUIRE(query.set_strong(1));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 0)));
    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(1, 0)));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_input__confirmed_weak__expected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1a, context{ 0, 1, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block2a, context{ 0, 2, 0 }, {}, false, false));

    // test::genesis has one input, initialize always confirms strong.
    BC_REQUIRE(query.is_confirmed_input(query.to_point(0, 0)));

    // test::block1a has three inputs.
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 0)));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 1)));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 2)));
    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 0)));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 1)));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 2)));
    BC_REQUIRE(query.set_strong(1));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(1, 0)));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(1, 1)));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(1, 2)));

    // test::block2a has two inputs.
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(2, 0)));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(2, 1)));
    BC_REQUIRE(query.push_confirmed(2, false));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(2, 0)));
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(2, 1)));
    BC_REQUIRE(query.set_strong(2));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(2, 0)));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(2, 1)));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_input__confirmed_strong__expected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, context{ 0, 1, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block2, context{ 0, 2, 0 }, {}, false, false));

    // test::genesis has one input, initialize always confirms strong.
    BC_REQUIRE(query.is_confirmed_input(query.to_point(0, 0)));

    // test::block1 has one input.
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(1, 0)));
    BC_REQUIRE(query.push_confirmed(1, true));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(1, 0)));

    // test::block2 has two inputs.
    BC_REQUIRE(!query.is_confirmed_input(query.to_point(2, 0)));
    BC_REQUIRE(query.push_confirmed(2, true));
    BC_REQUIRE(query.is_confirmed_input(query.to_point(2, 0)));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_output__confirm__expected)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, context{ 0, 1, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block2, context{ 0, 2, 0 }, {}, false, false));

    // test::genesis has one output, initialize always confirms strong.
    BC_REQUIRE(query.is_confirmed_output(query.to_output(0, 0)));
    BC_REQUIRE(!query.is_confirmed_output(query.to_output(1, 0)));
    BC_REQUIRE(!query.is_confirmed_output(query.to_output(2, 0)));

    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(!query.is_confirmed_output(query.to_output(1, 0)));
    BC_REQUIRE(query.set_strong(1));
    BC_REQUIRE(query.is_confirmed_output(query.to_output(1, 0)));

    // Can set strong before confirm.
    BC_REQUIRE(query.set_strong(2));
    BC_REQUIRE(!query.is_confirmed_output(query.to_output(2, 0)));
    BC_REQUIRE(query.push_confirmed(2, false));
    BC_REQUIRE(query.is_confirmed_output(query.to_output(2, 0)));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_spent__genesis__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(0, 0)));
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(1, 1)));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_spent__strong_confirmed__true)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1a, context{ 0, 1, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block2a, context{ 0, 2, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block3a, context{ 0, 3, 0 }, {}, false, false));
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(0, 0))); // genesis
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(1, 0))); // block1a
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(1, 1))); // block1a
    BC_REQUIRE(query.set_strong(1));
    BC_REQUIRE(query.set_strong(2));
    BC_REQUIRE(query.set_strong(3));
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(0, 0))); // genesis
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(1, 0))); // block1a
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(1, 1))); // block1a
    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(query.push_confirmed(2, false));
    BC_REQUIRE(query.push_confirmed(3, false));
    BC_REQUIRE(!query.is_confirmed_spent(query.to_output(0, 0))); // genesis
    BC_REQUIRE(query.is_confirmed_spent(query.to_output(1, 0)));  // block1a
    BC_REQUIRE(query.is_confirmed_spent(query.to_output(1, 1)));  // block1a
}

// is_confirmed_all_prevouts

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_all_prevouts__genesis__true)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.is_confirmed_all_prevouts(0));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_all_prevouts__unconfirmed_coinbase__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    // Block 1b has single null input so archived as (strong) coinbase.
    BC_REQUIRE(query.set(test::block1b, context{ 0, 1, 0 }, {}, false, true));
    BC_REQUIRE(!query.is_confirmed_all_prevouts(1));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_all_prevouts__confirmed_coinbase__true)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    // Block 1b has single null input so archived as (strong) coinbase.
    BC_REQUIRE(query.set(test::block1b, context{ 0, 1, 0 }, {}, false, true));
    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(query.is_confirmed_all_prevouts(1));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_all_prevouts__missing_prevouts__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    // Tx1 is of block1a and consists of three inputs that do not exist.
    BC_REQUIRE(query.set(test::block1a, context{ 0, 1, 0 }, {}, false, true));
    BC_REQUIRE(!query.is_confirmed_all_prevouts(1));
}

BC_AUTO_TEST_CASE(query_confirmed__is_confirmed_all_prevouts__prevouts_confirmed__true)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    // Block 1a has 1 tx(1) with 2 outputs.
    BC_REQUIRE(query.set(test::block1a, context{ 0, 1, 0 }, {}, false, true));

    // Block 2a first tx(2) spends both block 1a outputs.
    BC_REQUIRE(query.set(test::block2a, context{ 0, 2, 0 }, {}, false, true));

    // Block 1a tx(1) is strong and not confirmed.
    BC_REQUIRE(!query.is_confirmed_all_prevouts(2));

    // Block 1a tx(1) is strong and confirmed.
    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(query.is_confirmed_all_prevouts(2));
}

// get_branch_tops

BC_AUTO_TEST_CASE(query_confirmed__get_branch_tops__genesis__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.get_branch_tops().empty());
}

BC_AUTO_TEST_CASE(query_confirmed__get_branch_tops__candidates__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1.header(), context{ 0, 1, 0 }, {}, false));
    BC_REQUIRE(query.set(test::block2.header(), context{ 0, 2, 0 }, {}, false));
    BC_REQUIRE(query.push_candidate(1));
    BC_REQUIRE(query.push_candidate(2));
    BC_REQUIRE(query.get_branch_tops().empty());
}

BC_AUTO_TEST_CASE(query_confirmed__get_branch_tops__weak_header__top)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1.header(), context{ 0, 1, 0 }, {}, false));
    BC_REQUIRE(query.set(test::block1a.header(), context{ 0, 1, 0 }, {}, false));
    BC_REQUIRE(query.push_candidate(1));
    BC_REQUIRE_EQUAL(query.get_branch_tops(), header_links{ 2 });
}

BC_AUTO_TEST_CASE(query_confirmed__get_branch_tops__uncommitted_row__excluded)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE_EQUAL(store.header.allocate(1), 1u);
    BC_REQUIRE_EQUAL(query.header_records(), 2u);
    BC_REQUIRE(query.get_branch_tops().empty());
}

BC_AUTO_TEST_CASE(query_confirmed__get_branch_tops__weak_branch__top_only)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1.header(), context{ 0, 1, 0 }, {}, false));
    BC_REQUIRE(query.set(test::block1a.header(), context{ 0, 1, 0 }, {}, false));
    BC_REQUIRE(query.set(test::block2a.header(), context{ 0, 2, 0 }, {}, false));
    BC_REQUIRE(query.push_candidate(1));
    BC_REQUIRE_EQUAL(query.get_branch_tops(), header_links{ 3 });
}

BC_AUTO_TEST_CASE(query_confirmed__get_branch_tops__confirmed_above_fork__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, context{ 0, 1, 0 }, {}, false, false));
    BC_REQUIRE(query.set(test::block1a.header(), context{ 0, 1, 0 }, {}, false));
    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(query.push_candidate(2));
    BC_REQUIRE(query.get_branch_tops().empty());
}

BC_AUTO_TEST_SUITE_END()
