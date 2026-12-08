/**
 * Copyright (c) 2011-2026 libbitcoin developers (see AUTHORS)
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

BC_AUTO_TEST_SUITE(rig_tests)

using namespace system;
using service = table::rig::service;
using transport = table::rig::transport;
using address_kind = table::worker::address_kind;

static_assert(schema::rig::minrow == 80u);
static_assert(schema::worker::minrow == 108u);
static_assert(schema::share::minrow == 20u);
static_assert(table::rig::worker_offset == 0u);
static_assert(table::rig::rejected_offset == 4u);
static_assert(table::rig::connected_offset == 8u);
static_assert(table::rig::active_offset == 12u);
static_assert(table::worker::share_offset == 4u);
static_assert(is_zero(schema::rig::minrow % sizeof(uint32_t)));
static_assert(is_zero(schema::worker::minrow % sizeof(uint32_t)));
static_assert(is_zero(schema::share::minrow % sizeof(uint32_t)));

const table::rig::record rig1
{
    {},
    0x01020304,
    0x05060708,
    0x090a0b0c,
    true,
    service::stratum_sl,
    transport::https,
    0x04,
    { 0xa1, 0xa2, 0xa3, 0xa4 },
    { 'b', 's' },
    { 0x7f, 0x00, 0x00, 0x01 },
    0x208d
};
const table::worker::record worker1
{
    {},
    0x01020304,
    0x05060708,
    0x090a0b0c,
    address_kind::p2tr,
    { 0xc1, 0xc2 },
    { 'w', '1' }
};
const table::share::record share1
{
    {},
    0x01020304,
    0x05060708,
    0x1d00ffff,
    0x090a0b0c,
    table::share::outcome::block | table::share::outcome::pool_paid,
    0x0d0e0f
};
const auto expected_rig = base16_chunk
(
    "04030201" // worker_fk
    "08070605" // rejected
    "0c0b0a09" // connected
    "01"       // active
    "32"       // flags (https << 3 | stratum_sl)
    "04"       // extranonce_size
    "a1a2a3a4000000000000000000000000" // extranonce
    "62730000000000000000000000000000000000000000000000000000000000" // client
    "7f000001000000000000000000000000" // address
    "8d20"     // port
);
const auto expected_worker = base16_chunk
(
    "04030201" // worker_fk
    "08070605" // share_fk
    "0c0b0a09" // rig_fk
    "05"       // address kind
    "c1c2000000000000000000000000000000000000000000000000000000000000" // address_hash
    "773100000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000" // name
);
const auto expected_share = base16_chunk
(
    "04030201" // share_fk
    "08070605" // worker_fk
    "ffff001d" // target
    "0c0b0a09" // time
    "05"       // outcome
    "0f0e0d"   // header_fk
);

BC_AUTO_TEST_CASE(rig__put__one__expected)
{
    test::chunk_storage head_store{};
    test::chunk_storage body_store{};
    table::rig instance{ head_store, body_store };
    BC_REQUIRE(instance.create());

    table::rig::link link{};
    BC_REQUIRE(instance.put_link(link, rig1));
    BC_REQUIRE_EQUAL(link, 0u);
    BC_REQUIRE_EQUAL(body_store.buffer(), expected_rig);
    BC_REQUIRE_EQUAL(body_store.buffer().at(table::rig::active_offset), 0x01u);
}

BC_AUTO_TEST_CASE(rig__get__one__expected)
{
    auto head = base16_chunk("00000000");
    auto body = expected_rig;
    test::chunk_storage head_store{ head };
    test::chunk_storage body_store{ body };
    table::rig instance{ head_store, body_store };

    table::rig::record out{};
    BC_REQUIRE(instance.get(0u, out));
    BC_REQUIRE(out == rig1);
}

BC_AUTO_TEST_CASE(rig__get__default__terminal_worker_inactive)
{
    const table::rig::record instance{};
    BC_REQUIRE_EQUAL(instance.worker_fk, table::rig::worker::terminal);
    BC_REQUIRE(!instance.active);
}

BC_AUTO_TEST_CASE(worker__put__one__expected)
{
    test::chunk_storage head_store{};
    test::chunk_storage body_store{};
    table::worker instance{ head_store, body_store };
    BC_REQUIRE(instance.create());

    table::worker::link link{};
    BC_REQUIRE(instance.put_link(link, worker1));
    BC_REQUIRE_EQUAL(link, 0u);
    BC_REQUIRE_EQUAL(body_store.buffer(), expected_worker);
}

BC_AUTO_TEST_CASE(worker__get__one__expected)
{
    auto head = base16_chunk("00000000");
    auto body = expected_worker;
    test::chunk_storage head_store{ head };
    test::chunk_storage body_store{ body };
    table::worker instance{ head_store, body_store };

    table::worker::record out{};
    BC_REQUIRE(instance.get(0u, out));
    BC_REQUIRE(out == worker1);
}

BC_AUTO_TEST_CASE(worker__get__default__terminal_links)
{
    const table::worker::record instance{};
    BC_REQUIRE_EQUAL(instance.worker_fk, table::worker::link::terminal);
    BC_REQUIRE_EQUAL(instance.share_fk, table::worker::share::terminal);
}

BC_AUTO_TEST_CASE(share__put__one__expected)
{
    test::chunk_storage head_store{};
    test::chunk_storage body_store{};
    table::share instance{ head_store, body_store };
    BC_REQUIRE(instance.create());

    table::share::link link{};
    BC_REQUIRE(instance.put_link(link, share1));
    BC_REQUIRE_EQUAL(link, 0u);
    BC_REQUIRE_EQUAL(body_store.buffer(), expected_share);
}

BC_AUTO_TEST_CASE(share__get__one__expected)
{
    auto head = base16_chunk("00000000");
    auto body = expected_share;
    test::chunk_storage head_store{ head };
    test::chunk_storage body_store{ body };
    table::share instance{ head_store, body_store };

    table::share::record out{};
    BC_REQUIRE(instance.get(0u, out));
    BC_REQUIRE(out == share1);
}

BC_AUTO_TEST_CASE(share__get__default__terminal_next)
{
    const table::share::record instance{};
    BC_REQUIRE_EQUAL(instance.share_fk, table::share::link::terminal);
}

BC_AUTO_TEST_SUITE_END()
