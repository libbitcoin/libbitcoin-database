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
#include "../../mocks/chunk_storage.hpp"

BC_AUTO_TEST_SUITE(silent_tests)

using namespace system;
using namespace test;

constexpr auto compressed_a = base16_array
(
    "02aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
);
constexpr auto compressed_b = base16_array
(
    "03bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
);
constexpr auto secret_a = base16_array
(
    "0102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f20"
);
constexpr auto secret_b = base16_array
(
    "2122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f40"
);

// silent (aggregate)
// ----------------------------------------------------------------------------

using silent_table = table::silent<chunk_storages>;
using silent_storage = default_storage<table::silent_storage<chunk_storages>>;

BC_AUTO_TEST_CASE(silent__create_verify_close__aggregate__expected)
{
    test::chunk_storage head{};
    silent_storage body{ "body" };
    silent_table instance{ head, body };
    BC_REQUIRE(instance.create());
    BC_REQUIRE(instance.verify());
    BC_REQUIRE(instance.close());
}

BC_AUTO_TEST_CASE(silent__put_rows__columns__expected)
{
    test::chunk_storage head{};
    silent_storage body{ "body" };
    silent_table instance{ head, body };
    BC_REQUIRE(instance.create());

    const auto fk = instance.allocate(2);
    BC_REQUIRE_EQUAL(fk, 0u);

    const std::vector<uint32_t> positions{ 2, 0 };
    const std::vector<table::silent_correlate::tx::integer> links{ 0x11223344_u32, 0x55667788_u32, 0x01020304_u32 };
    const std::vector<ec_compressed> sums{ compressed_a, compressed_b };
    const std::vector<ec_secret> hashes{ secret_a, secret_b };
    const std::vector<uint32_t> outputs{ 0x000002_u32, 0x060708_u32 };
    BC_REQUIRE(instance.correlate.put(fk, table::silent_correlate::put_rows{ {}, positions, links }));
    BC_REQUIRE(instance.sum.put(fk, table::silent_sum::put_span{ {}, sums }));
    BC_REQUIRE(instance.hash.put(fk, table::silent_hash::put_span{ {}, hashes }));
    BC_REQUIRE(instance.outputs.put(fk, table::silent_outputs::put_counts{ {}, outputs, 0x0a0b0c0d_u32 }));

    const auto expected_correlate = base16_chunk
    (
        "04030201"
        "44332211"
    );
    const auto expected_sum = base16_chunk
    (
        "02aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
        "03bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
    );
    const auto expected_hash = base16_chunk
    (
        "0102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f20"
        "2122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f40"
    );
    const auto expected_outputs = base16_chunk
    (
        "0d0c0b0a" "020000"
        "0f0c0b0a" "080706"
    );

    BC_REQUIRE_EQUAL(body.buffers_.at(0), expected_correlate);
    BC_REQUIRE_EQUAL(body.buffers_.at(1), expected_sum);
    BC_REQUIRE_EQUAL(body.buffers_.at(2), expected_hash);
    BC_REQUIRE_EQUAL(body.buffers_.at(3), expected_outputs);
    BC_REQUIRE(instance.close());
}

// silent_prefix
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(silent_prefix__put_span__two__expected)
{
    test::chunk_storage head{};
    test::chunk_storage body{};
    table::silent_prefix instance{ head, body };
    BC_REQUIRE(instance.create());

    const std::vector<table::silent_prefix::bytes> prefixes
    {
        base16_array("0102030405060708"),
        base16_array("1112131415161718")
    };

    const auto fk = instance.allocate(2);
    BC_REQUIRE_EQUAL(fk, 0u);
    BC_REQUIRE(instance.put(fk, table::silent_prefix::put_span{ {}, prefixes }));

    const auto expected = base16_chunk
    (
        "0102030405060708"
        "1112131415161718"
    );

    BC_REQUIRE_EQUAL(body.buffer(), expected);
    BC_REQUIRE(instance.close());
}

BC_AUTO_TEST_SUITE_END()
