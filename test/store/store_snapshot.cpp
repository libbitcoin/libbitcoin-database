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
#include "../test.hpp"
#include "../mocks/blocks.hpp"
#include "../mocks/map_store.hpp"

 // these include the slow tests (mmap)

BC_FIXTURE_TEST_SUITE(store_tests, test::directory_setup_fixture)

// snapshot
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(store__snapshot__uncreated__flush_unloaded)
{
    settings configuration{ test::database_settings() };
    configuration.path = TEST_DIRECTORY;
    store<database::mmap> instance{ configuration };
    BC_REQUIRE_EQUAL(instance.snapshot(test::events), error::flush_unloaded);
}

BC_AUTO_TEST_CASE(store__snapshot__opened__success)
{
    settings configuration{ test::database_settings() };
    configuration.path = TEST_DIRECTORY;
    store<database::mmap> instance{ configuration };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(!instance.snapshot(test::events));
    BC_REQUIRE(!instance.close(test::events));
}

static std::filesystem::path primary_head(const settings& configuration,
    const std::string& name) NOEXCEPT
{
    return configuration.path / schema::dir::primary / (name + schema::ext::head);
}

BC_AUTO_TEST_CASE(store__snapshot__opened__pool_and_rig_heads_excluded)
{
    settings configuration{ test::database_settings() };
    configuration.path = TEST_DIRECTORY;
    store<database::mmap> instance{ configuration };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(!instance.snapshot(test::events));
    BC_REQUIRE(!instance.close(test::events));
    BC_REQUIRE(test::exists(primary_head(configuration, schema::archive::header)));
    BC_REQUIRE(test::exists(primary_head(configuration, schema::caches::prevout)));
    BC_REQUIRE(!test::exists(primary_head(configuration, schema::caches::pool)));
    BC_REQUIRE(!test::exists(primary_head(configuration, std::string{ schema::caches::pool } + "_cells")));
    BC_REQUIRE(!test::exists(primary_head(configuration, std::string{ schema::caches::pool } + "_children")));
    BC_REQUIRE(!test::exists(primary_head(configuration, schema::caches::spends)));
    BC_REQUIRE(!test::exists(primary_head(configuration, std::string{ schema::caches::spends } + "_rows")));
    BC_REQUIRE(!test::exists(primary_head(configuration, schema::indexes::wtxid)));
    BC_REQUIRE(!test::exists(primary_head(configuration, schema::caches::rig)));
    BC_REQUIRE(!test::exists(primary_head(configuration, schema::caches::worker)));
    BC_REQUIRE(!test::exists(primary_head(configuration, schema::caches::share)));
}

BC_AUTO_TEST_SUITE_END()
