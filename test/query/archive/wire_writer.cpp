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

BC_FIXTURE_TEST_SUITE(query_wire_writer_writer_tests, test::directory_setup_fixture)

// View (wire) block writer must produce store byte-identical to chain block
// writer (see analogous chain_writer expectations).
BC_AUTO_TEST_CASE(query_wire_writer__set_block_view__genesis__expected)
{
    constexpr auto milestone = true;
    const auto genesis_header_body = system::base16_chunk(
        "ffff7f"       // next->
        "6fe28c0ab6f1b372c1a6a246ae63f74f931e8365e15a089c68d6190000000000" // sk (block.hash)
        "04030201"     // flags
        "141312"       // height
        "24232221"     // mtp
        "ffff7f"       // previous_block_hash (header_fk - not found)
        "01000000"     // version
        "29ab5f49"     // timestamp
        "ffff001d"     // bits
        "1dac2b7c"     // nonce
        "3ba3edfd7a7b12b27ac72c3e67768f617fc81bc3888a51323a9fb8aa4b1e5e4a" // merkle_root
        "00000000000000000000000000000000" // work
        "00"); // header flags
    const auto genesis_tx_body = system::base16_chunk(
        "ffffff7f"     // next->
        "3ba3edfd7a7b12b27ac72c3e67768f617fc81bc3888a51323a9fb8aa4b1e5e4a" // sk (tx.hash(false))
        "cc0080"       // light (coinbase merged)
        "cc0000"       // heavy
        "00000000"     // locktime
        "01000000"     // version
        "010000"       // ins_count
        "010000"       // outs_count
        "00000000"     // point_fk-> (ins_fk)
        "00000000");   // outs_fk->
    const auto genesis_outs_body = system::base16_chunk(
        "0000000000"); // output0_fk->
    const auto genesis_output_body = system::base16_chunk(
        "00000000"     // parent_fk->
        "ff00f2052a01000000" // value
        "434104678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5fac"); // script
    const auto genesis_ins_body = system::base16_chunk(
        "ffffffff"     // next->
        "0000000000000000000000000000000000000000000000000000000000000000"
        "ffffff");     // index
    const auto genesis_sequence_body = system::base16_chunk(
        "ffffffff"     // sequence
        "0000000000"   // input_fk-> (coinbase)
        "00000000");   // parent_fk->
    const auto genesis_input_body = system::base16_chunk(
        "4d04ffff001d0104455468652054696d65732030332f4a616e2f32303039204368616e63656c6c6f72206f6e206272696e6b206f66207365636f6e64206261696c6f757420666f722062616e6b73" // script
        "00");         // witness
    const auto genesis_txs_body = system::build_chunk(
    {
        system::base16_chunk(
            "1d0100"       // size light (285)
            "1d0100"       // size heavy (285)
            "0100"         // txs count (1)
            "00000000")    // transaction[0]
    });

    settings settings{ test::database_settings() };
    settings.header.buckets = 8;
    settings.tx.buckets = 8;
    settings.ins.buckets = 8;
    settings.txs.buckets = 16;
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_CHECK(!store.create(test::events_handler));

    // Set header, then txs from the parsed view of the serialized block.
    BC_CHECK(query.set(test::genesis.header(), test::context, {}, milestone));
    system::chain::view::block view{ test::genesis.to_data(true), true };
    BC_CHECK(view.is_valid());
    BC_CHECK_EQUAL(query.set_code(view, false, true), error::success);
    BC_CHECK(query.is_block(test::genesis.hash()));
    BC_CHECK(!store.close(test::events_handler));

    BC_CHECK_EQUAL(store.header_body(), genesis_header_body);
    BC_CHECK_EQUAL(store.tx_body(), genesis_tx_body);
    BC_CHECK_EQUAL(store.ins_body(), genesis_ins_body);
    BC_CHECK_EQUAL(store.ins_sequence_body(), genesis_sequence_body);
    BC_CHECK_EQUAL(store.input_body(), genesis_input_body);
    BC_CHECK_EQUAL(store.output_body(), genesis_output_body);
    BC_CHECK_EQUAL(store.outs_body(), genesis_outs_body);
    BC_CHECK_EQUAL(store.txs_body(), genesis_txs_body);

    const auto pointer = query.get_block(query.to_header(test::genesis.hash()), false);
    BC_CHECK(pointer);
    BC_CHECK(*pointer == test::genesis);
}

// pooling
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_wire_writer__set_block_view__not_pooling_pooled_tx__written)
{
    using namespace system::chain;
    const block block{ header{ 0x31323334, test::block0_hash, system::hash_digest{ 0xf4 }, 0x41424344, 0x51525354, 0x61626364 }, transactions{ transaction{ 0xb1, inputs{ input{ point{}, script{ { { opcode::size } } }, witness{}, 0xb1 } }, outputs{ output{ 0x42, script{ { { opcode::pick } } } } }, 0xc1 }, test::tx4 } };

    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    tx_link pooled{};
    BC_REQUIRE_EQUAL(query.set_code(pooled, test::tx4), error::success);
    BC_REQUIRE_EQUAL(query.tx_records(), 2u);
    BC_REQUIRE(query.set(block.header(), database::context{ 0, 1, 0 }, {}, false));
    view::block view{ block.to_data(true), true };
    BC_REQUIRE(view.is_valid());
    BC_REQUIRE_EQUAL(query.set_code(view, false, false), error::success);
    BC_REQUIRE_EQUAL(query.tx_records(), 4u);
    BC_REQUIRE_EQUAL(query.duplicate_records(), 2u);
    BC_REQUIRE(query.to_tx(test::tx4.hash(false)) != pooled);
}

BC_AUTO_TEST_CASE(query_wire_writer__set_block_view__pooling_pooled_tx__substituted)
{
    using namespace system::chain;
    const block block{ header{ 0x31323334, test::block0_hash, system::hash_digest{ 0xf4 }, 0x41424344, 0x51525354, 0x61626364 }, transactions{ transaction{ 0xb1, inputs{ input{ point{}, script{ { { opcode::size } } }, witness{}, 0xb1 } }, outputs{ output{ 0x42, script{ { { opcode::pick } } } } }, 0xc1 }, test::tx4 } };

    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    store.set_pooling();

    tx_link pooled{};
    BC_REQUIRE_EQUAL(query.set_code(pooled, test::tx4), error::success);
    BC_REQUIRE_EQUAL(query.tx_records(), 2u);
    BC_REQUIRE(query.set(block.header(), database::context{ 0, 1, 0 }, {}, false));
    view::block view{ block.to_data(true), true };
    BC_REQUIRE(view.is_valid());
    BC_REQUIRE_EQUAL(query.set_code(view, false, false), error::success);
    BC_REQUIRE_EQUAL(query.tx_records(), 3u);
    BC_REQUIRE_EQUAL(query.duplicate_records(), 0u);
    BC_REQUIRE(query.to_tx(test::tx4.hash(false)) == pooled);

    const auto link = query.to_header(block.hash());
    const auto pointer = query.get_block(link, true);
    BC_REQUIRE(pointer);
    BC_REQUIRE_EQUAL(pointer->transactions(), 2u);
    BC_REQUIRE_EQUAL(pointer->transactions_ptr()->back()->hash(false), test::tx4.hash(false));
    BC_REQUIRE(query.set_strong(link));
    BC_REQUIRE(query.is_strong_tx(pooled));
}

BC_AUTO_TEST_CASE(query_wire_writer__set_block_view__pooling_conflict__written)
{
    using namespace system::chain;
    const block block{ header{ 0x31323334, test::block0_hash, system::hash_digest{ 0xf5 }, 0x41424344, 0x51525354, 0x61626364 }, transactions{ transaction{ 0xb1, inputs{ input{ point{}, script{ { { opcode::size } } }, witness{}, 0xb1 } }, outputs{ output{ 0x42, script{ { { opcode::pick } } } } }, 0xc1 }, test::tx5 } };

    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    store.set_pooling();

    tx_link pooled{};
    BC_REQUIRE_EQUAL(query.set_code(pooled, test::tx4), error::success);
    BC_REQUIRE(query.set(block.header(), database::context{ 0, 1, 0 }, {}, false));
    view::block view{ block.to_data(true), true };
    BC_REQUIRE(view.is_valid());
    BC_REQUIRE_EQUAL(query.set_code(view, false, false), error::success);
    BC_REQUIRE_EQUAL(query.tx_records(), 4u);
    BC_REQUIRE_EQUAL(query.duplicate_records(), 1u);
}

BC_AUTO_TEST_CASE(query_wire_writer__set_block_view__pooling_malleated_tx__written)
{
    using namespace system::chain;
    auto data = test::tx4.to_data(true);
    data.at(data.size() - 5) ^= 0xff;
    const transaction malleated{ data, true };
    const block block{ header{ 0x31323334, test::block0_hash, system::hash_digest{ 0xf6 }, 0x41424344, 0x51525354, 0x61626364 }, transactions{ transaction{ 0xb1, inputs{ input{ point{}, script{ { { opcode::size } } }, witness{}, 0xb1 } }, outputs{ output{ 0x42, script{ { { opcode::pick } } } } }, 0xc1 }, malleated } };

    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    store.set_pooling();

    tx_link pooled{};
    BC_REQUIRE_EQUAL(malleated.hash(false), test::tx4.hash(false));
    BC_REQUIRE_NE(malleated.hash(true), test::tx4.hash(true));
    BC_REQUIRE_EQUAL(query.set_code(pooled, test::tx4), error::success);
    BC_REQUIRE(query.set(block.header(), database::context{ 0, 1, 0 }, {}, false));
    view::block view{ block.to_data(true), true };
    BC_REQUIRE(view.is_valid());
    BC_REQUIRE_EQUAL(query.set_code(view, false, false), error::success);
    BC_REQUIRE_EQUAL(query.tx_records(), 4u);

    const auto link = query.to_header(block.hash());
    const auto pointer = query.get_block(link, true);
    BC_REQUIRE(pointer);
    BC_REQUIRE(query.to_transactions(link).back() != pooled);
    BC_REQUIRE_EQUAL(pointer->transactions_ptr()->back()->hash(true), malleated.hash(true));
}

BC_AUTO_TEST_CASE(query_wire_writer__set_block_view__pruned_multiple_inputs__inputs_emptied)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_CHECK(!store.create(test::events_handler));
    BC_CHECK(query.initialize(test::genesis));
    const system::chain::block block{ test::block1a.header(), { *test::block3a.transactions_ptr()->front(), *test::block1a.transactions_ptr()->front() } };
    BC_CHECK(query.set(block.header(), test::context, {}, false));
    const system::chain::view::block view{ block.to_data(true), true };
    BC_CHECK(view.is_valid());
    BC_CHECK_EQUAL(query.set_code(view, false, false, true), error::success);
    BC_CHECK(query.set(test::block2a, test::context, {}, false, false));

    const auto& expected = *block.transactions_ptr()->back()->inputs_ptr();
    const auto inputs = query.get_inputs(2, true);
    BC_REQUIRE(inputs);
    BC_REQUIRE_EQUAL(inputs->size(), expected.size());
    for (size_t index{}; index < expected.size(); ++index)
    {
        const auto& input = *inputs->at(index);
        BC_CHECK(input.point() == expected.at(index)->point());
        BC_CHECK_EQUAL(input.sequence(), expected.at(index)->sequence());
        BC_CHECK(input.script().ops().empty());
        BC_CHECK(input.witness().stack().empty());
    }
}

BC_AUTO_TEST_SUITE_END()
