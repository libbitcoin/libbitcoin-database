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
#include "../../mocks/map_store.hpp"
#include "../../mocks/pooling.hpp"

BC_FIXTURE_TEST_SUITE(query_batch_silent_tests, test::directory_setup_fixture)

using namespace system;
using silent_payment = wallet::silent_payment;
using receiver = system::scan::batch::receiver;
using tx_link_t = system::scan::batch::tx_link_t;

constexpr ec_compressed expected_point = base16_array
(
    "024ac253c216532e961988e2a8ce266a447c894c781e52ef6cee902361db960004"
);
constexpr ec_secret scan_secret = base16_array
(
    "0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c"
);
constexpr ec_secret spend_secret = base16_array
(
    "9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3"
);

static chain::input to_input(const hash_digest& hash, const data_chunk& script,
    const data_chunk& prevout) NOEXCEPT
{
    chain::input in{ { hash, 0 }, { script, false }, {}, max_uint32 };
    const chain::script prevout_script{ prevout, false };
    in.prevout = to_shared<chain::output>(0u, prevout_script);
    return in;
}

// BIP352 send_and_receive_test_vectors.json: "Simple send: two inputs".
static const chain::input input0 = to_input
(
    base16_hash("f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16"),
    base16_chunk("483046022100ad79e6801dd9a8727f342f31c71c4912866f59dc6e7981878e92c5844a0ce929022100fb0d2393e813968648b9753b7e9871d90ab3d815ebf91820d704b19f4ed224d621025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5"),
    base16_chunk("76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac")
);
static const chain::input input1 = to_input
(
    base16_hash("a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d"),
    base16_chunk("48304602210086783ded73e961037e77d49d9deee4edc2b23136e9728d56e4491c80015c3a63022100fda4c0f21ea18de29edbce57f7134d613e044ee150a89e2e64700de2d4e83d4e2103bd85685d03d111699b15d046319febe77f8de5286e9e512703cdee1bf3be3792"),
    base16_chunk("76a914d9317c66f54ff0a152ec50b1d19c25be50c8e15988ac")
);
static const chain::output output0
{
    0u,
    chain::script{ base16_chunk("51203e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1"), false }
};

static chain::transaction simple_send() NOEXCEPT
{
    return { 2u, { input0, input1 }, { output0 }, 0u };
}

static chain::transaction key_hash_send() NOEXCEPT
{
    const chain::script script{ input0.prevout->script() };
    return { 2u, { input0, input1 }, { { 0u, script } }, 0u };
}

static receiver get_keys() NOEXCEPT
{
    ec_compressed spend{};
    if (!secret_to_public(spend, spend_secret))
        return {};

    return silent_payment{ scan_secret, spend, {} }.keys();
}

// presilent
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_batch_silent__get_presilents__empty__empty)
{
    const database::settings configuration{ test::database_settings() };
    test::chunk_store store{ configuration };
    test::query_accessor query{ store };

    BC_REQUIRE(query.get_presilents(false).empty());
}

BC_AUTO_TEST_CASE(query_batch_silent__set_presilents__two__round_trips)
{
    const database::settings configuration{ test::database_settings() };
    test::chunk_store store{ configuration };
    test::query_accessor query{ store };

    const header_links links{ 0x00345678, 0x00cdef12 };
    BC_REQUIRE(query.set_presilents(links, false));
    BC_REQUIRE(query.get_presilents(false) == links);
}

BC_AUTO_TEST_CASE(query_batch_silent__purge_presilents__after_set__empty)
{
    const database::settings configuration{ test::database_settings() };
    test::chunk_store store{ configuration };
    test::query_accessor query{ store };

    const header_links links{ 0x00345678, 0x00cdef12 };
    BC_REQUIRE(query.set_presilents(links, false));
    BC_REQUIRE(query.purge_presilents(false));
    BC_REQUIRE(query.get_presilents(false).empty());
}

BC_AUTO_TEST_CASE(query_batch_silent__set_presilent__banks__independent)
{
    const database::settings configuration{ test::database_settings() };
    test::chunk_store store{ configuration };
    test::query_accessor query{ store };

    BC_REQUIRE(query.set_presilent(0x00000001, false));
    BC_REQUIRE(query.set_presilent(0x00000002, true));
    BC_REQUIRE(query.set_presilent(0x00000003, true));
    BC_REQUIRE_EQUAL(query.presilent_records(false), 1u);
    BC_REQUIRE_EQUAL(query.presilent_records(true), 2u);
    BC_REQUIRE(query.purge_presilents(true));
    BC_REQUIRE_EQUAL(query.presilent_records(false), 1u);
    BC_REQUIRE_EQUAL(query.presilent_records(true), 0u);
}

// set_silent
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_batch_silent__set_silent__eligible_header__scanned)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.initialize(system::settings{ system::chain::selection::regtest }, false, true, true, 1);
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    BC_REQUIRE(query.set(test::block1, database::context{ chain::flags::bip341_rule, 1, 0 }, {}, false, false));
    const auto link = query.to_header(test::block1.hash());
    BC_REQUIRE(!is_scanned(query.get_block_state(link)));
    BC_REQUIRE(query.set_silent(link, test::block1));
    BC_REQUIRE(is_scanned(query.get_block_state(link)));
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silent__coinbase_only__true)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(0, test::genesis));
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silent__unarchived_block__false)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(!query.set_silent(1, test::block_coinbase_spend_1a));
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silent__no_taproot_output__no_records)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(42, key_hash_send()));
    BC_REQUIRE_EQUAL(query.scan_records(), 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silent__eligible__one_record)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(42, simple_send()));
    BC_REQUIRE_EQUAL(query.scan_records(), 1u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silent__eligible__rows_complete)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::map_store store{ settings };
    database::query<test::map_store> instance{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(instance.initialize(test::genesis));
    BC_REQUIRE(instance.set_silent(42, simple_send()));
    BC_REQUIRE_EQUAL(instance.scan_records(), 1u);
    BC_REQUIRE_EQUAL(store.scan_frontier_(), store.scan_logical_());
    BC_REQUIRE(!store.close(test::events_handler));
}

// batch
// ----------------------------------------------------------------------------

static chain::block silent_block() NOEXCEPT
{
    const auto& coinbase = *test::block1.transactions_ptr()->front();
    return { test::block1.header(), { coinbase, simple_send() } };
}

static data_chunk to_prevouts(const chain::block& block) NOEXCEPT
{
    data_chunk out{};
    const auto& txs = *block.transactions_ptr();
    for (auto tx = std::next(txs.cbegin()); tx != txs.cend(); ++tx)
    {
        for (const auto& input: *(*tx)->inputs_ptr())
        {
            const auto data = input->prevout->to_data();
            out.insert(out.end(), data.cbegin(), data.cend());
        }
    }

    return out;
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silents__coinbase_only__no_rows)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    size_t rows{};
    BC_REQUIRE(query.set_silents(rows, 0, test::genesis, false));
    BC_REQUIRE_EQUAL(rows, 0u);
    BC_REQUIRE_EQUAL(query.silent_records(false), 0u);
    BC_REQUIRE_EQUAL(query.presilent_records(false), 0u);
    BC_REQUIRE(is_scanned(query.get_block_state(0)));
}

// Archive the block's spend before its coinbase, as a pooled tx is archived.
static header_link set_below_coinbase(test::query_accessor& query,
    const chain::block& block) NOEXCEPT
{
    tx_link coinbase{};
    tx_link spend{};
    const auto& txs = *block.transactions_ptr();
    const database::context context{ 0, 1, 0 };
    const auto stored = query.set(block.header(), context, {}, false)
        && !query.set_code(spend, *txs.back())
        && !query.set_code(coinbase, *txs.front());

    const auto link = query.to_header(block.hash());
    const auto coded = stored
        && !query.set_code(link, { coinbase, spend }, false);

    return coded ? link : header_link{};
}

// Pool the block's spend, its parents linked to the genesis coinbase.
static bool set_pooled(test::query_accessor& query, const chain::block& block) NOEXCEPT
{
    const auto& spend = *block.transactions_ptr()->back();
    for (const auto& in: *spend.inputs_ptr())
        in->metadata.parent_tx = 0;

    const auto link = query.to_tx(spend.hash(false));
    return query.pool.set_pooled(link, spend, database::context{ 0, 1, 0 }, 0);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silent__unpooled_below_coinbase__one_record)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    const auto link = set_below_coinbase(query, block);
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE(query.set_silent(link, block));
    BC_REQUIRE_EQUAL(query.scan_records(), 1u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silent__pooled_below_coinbase__no_records)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    const auto link = set_below_coinbase(query, block);
    BC_REQUIRE(!link.is_terminal());

    BC_REQUIRE(set_pooled(query, block));
    BC_REQUIRE(query.set_silent(link, block));
    BC_REQUIRE_EQUAL(query.scan_records(), 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silents__unpooled_below_coinbase__banked_row)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    const auto link = set_below_coinbase(query, block);
    BC_REQUIRE(!link.is_terminal());

    size_t rows{};
    BC_REQUIRE(query.set_silents(rows, link, block, true));
    BC_REQUIRE_EQUAL(rows, 1u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silents__pooled_below_coinbase__no_rows)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    const auto link = set_below_coinbase(query, block);
    BC_REQUIRE(!link.is_terminal());

    BC_REQUIRE(set_pooled(query, block));

    size_t rows{};
    BC_REQUIRE(query.set_silents(rows, link, block, true));
    BC_REQUIRE_EQUAL(rows, 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silents__eligible__banked_row)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    BC_REQUIRE(query.set(block, database::context{ 0, 1, 0 }, {}, false, false));
    const auto link = query.to_header(block.hash());

    size_t rows{};
    BC_REQUIRE(query.set_silents(rows, link, block, true));
    BC_REQUIRE_EQUAL(rows, 1u);
    BC_REQUIRE_EQUAL(query.silent_records(true), 1u);
    BC_REQUIRE_EQUAL(query.silent_records(false), 0u);
    BC_REQUIRE_EQUAL(query.scan_records(), 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silents__eligible_view__banked_row)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    BC_REQUIRE(query.set(block, database::context{ 0, 1, 0 }, {}, false, false));
    const auto link = query.to_header(block.hash());

    chain::view::block view{ block.to_data(true), true };
    BC_REQUIRE(!view.populate(chain::context{}, to_prevouts(block)));

    size_t rows{};
    BC_REQUIRE(query.set_silents(rows, link, view, true));
    BC_REQUIRE_EQUAL(rows, 1u);
    BC_REQUIRE_EQUAL(query.silent_records(true), 1u);
    BC_REQUIRE_EQUAL(query.silent_records(false), 0u);
}

static const chain::script taproot_script
{
    base16_chunk("51203e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1"),
    false
};
static const chain::script witness_script
{
    base16_chunk("001419c2f3ae0ca3b642bd3e49598b8da89f50c14161"),
    false
};

static chain::block spend_block(const chain::script& script) NOEXCEPT
{
    const auto& parent = *test::block1.transactions_ptr()->front();
    const chain::inputs ins{ { { parent.hash(false), 0 }, {}, max_uint32 } };
    const chain::outputs outs{ { 0, script } };
    const auto& coinbase = *test::block2.transactions_ptr()->front();
    return { test::block2.header(), { coinbase, { 1, ins, outs, 0 } } };
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_prevouts__taproot_spend__selected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, database::context{ 0, 1, 0 }, {}, false, false));

    const auto block = spend_block(taproot_script);
    BC_REQUIRE(query.set(block, database::context{ 0, 2, 0 }, {}, false, false));
    const auto link = query.to_header(block.hash());

    data_chunk prevouts{};
    std::vector<bool> selected{};
    const chain::view::block view{ block.to_data(true), true };
    const auto& parent = *test::block1.transactions_ptr()->front();
    BC_REQUIRE(query.get_silent_prevouts(prevouts, selected, link, view));
    BC_REQUIRE(selected == (std::vector<bool>{ false, true }));
    BC_REQUIRE_EQUAL(prevouts, parent.outputs_ptr()->front()->to_data());
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_prevouts__no_taproot_output__unselected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, database::context{ 0, 1, 0 }, {}, false, false));

    const auto block = spend_block(witness_script);
    BC_REQUIRE(query.set(block, database::context{ 0, 2, 0 }, {}, false, false));
    const auto link = query.to_header(block.hash());

    data_chunk prevouts{};
    std::vector<bool> selected{};
    const chain::view::block view{ block.to_data(true), true };
    BC_REQUIRE(query.get_silent_prevouts(prevouts, selected, link, view));
    BC_REQUIRE(selected == (std::vector<bool>{ false, false }));
    BC_REQUIRE(prevouts.empty());
}

BC_AUTO_TEST_CASE(query_batch_silent__get_block_prevouts__no_taproot_output__selected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1, database::context{ 0, 1, 0 }, {}, false, false));

    const auto block = spend_block(witness_script);
    BC_REQUIRE(query.set(block, database::context{ 0, 2, 0 }, {}, false, false));
    const auto link = query.to_header(block.hash());

    data_chunk prevouts{};
    std::vector<bool> selected{};
    const chain::view::block view{ block.to_data(true), true };
    const auto& parent = *test::block1.transactions_ptr()->front();
    BC_REQUIRE(query.get_block_prevouts(prevouts, selected, link, view));
    BC_REQUIRE(selected == (std::vector<bool>{ false, true }));
    BC_REQUIRE_EQUAL(prevouts, parent.outputs_ptr()->front()->to_data());
}

BC_AUTO_TEST_CASE(query_batch_silent__compute_silents__banked_row__scanned)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    BC_REQUIRE(query.set(block, database::context{ 0, 1, 0 }, {}, false, false));
    const auto link = query.to_header(block.hash());
    const auto tx = query.to_tx(simple_send().hash(false));

    size_t rows{};
    const stopper cancel{};
    bool used_gpu{};
    BC_REQUIRE(query.set_silents(rows, link, block, false));
    BC_REQUIRE_EQUAL(query.compute_silents(cancel, used_gpu, false), database::error::success);
    BC_REQUIRE_EQUAL(query.scan_records(), 1u);

    std::vector<tx_link_t> links{};
    const auto handler = [&](const code&, tx_link_t link, const ec_compressed&) NOEXCEPT
    {
        links.push_back(link);
    };

    BC_REQUIRE(query.scan_silent(cancel, get_keys(), handler));
    BC_REQUIRE_EQUAL(links, std::vector<tx_link_t>{ tx.value });
}

BC_AUTO_TEST_CASE(query_batch_silent__compute_silents__banked_row_without_gpu__scanned)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    BC_REQUIRE(query.set(block, database::context{ 0, 1, 0 }, {}, false, false));
    const auto link = query.to_header(block.hash());
    const auto tx = query.to_tx(simple_send().hash(false));

    size_t rows{};
    const stopper cancel{};
    bool used_gpu{ true };
    BC_REQUIRE(query.set_silents(rows, link, block, false));

    system::batched::accelerate(false);
    const auto computed = query.compute_silents(cancel, used_gpu, false);
    system::batched::accelerate(true);

    BC_REQUIRE_EQUAL(computed, database::error::success);
    BC_REQUIRE_EQUAL(query.scan_records(), 1u);
    BC_REQUIRE(!used_gpu);

    std::vector<tx_link_t> links{};
    const auto handler = [&](const code&, tx_link_t link, const ec_compressed&) NOEXCEPT
    {
        links.push_back(link);
    };

    BC_REQUIRE(query.scan_silent(cancel, get_keys(), handler));
    BC_REQUIRE_EQUAL(links, std::vector<tx_link_t>{ tx.value });
}

BC_AUTO_TEST_CASE(query_batch_silent__compute_silents__empty__success)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const stopper cancel{};
    bool used_gpu{};
    BC_REQUIRE_EQUAL(query.compute_silents(cancel, used_gpu, false), database::error::success);
    BC_REQUIRE_EQUAL(query.scan_records(), 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__purge_silents__banked_row__empty)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    BC_REQUIRE(query.set(block, database::context{ 0, 1, 0 }, {}, false, false));

    size_t rows{};
    BC_REQUIRE(query.set_silents(rows, query.to_header(block.hash()), block, false));
    BC_REQUIRE(query.purge_silents(false));
    BC_REQUIRE_EQUAL(query.silent_records(false), 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__compute_silents__presilent_banked_row__scanned)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.initialize(system::settings{ system::chain::selection::regtest }, false, true, true, 1);
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    const auto block = silent_block();
    BC_REQUIRE(query.set(block, database::context{ chain::flags::bip341_rule, 1, 0 }, {}, false, false));
    const auto link = query.to_header(block.hash());
    BC_REQUIRE(!is_scanned(query.get_block_state(link)));

    size_t rows{};
    const stopper cancel{};
    bool used_gpu{};
    BC_REQUIRE(query.set_silents(rows, link, block, false));
    BC_REQUIRE_EQUAL(query.presilent_records(false), 1u);
    BC_REQUIRE_EQUAL(query.compute_silents(cancel, used_gpu, false), database::error::success);
    BC_REQUIRE(is_scanned(query.get_block_state(link)));
}

BC_AUTO_TEST_CASE(query_batch_silent__set_silents__no_rows__scanned)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    settings.initialize(system::settings{ system::chain::selection::regtest }, false, true, true, 1);
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    BC_REQUIRE(query.set(test::block1, database::context{ chain::flags::bip341_rule, 1, 0 }, {}, false, false));
    const auto link = query.to_header(test::block1.hash());
    BC_REQUIRE(!is_scanned(query.get_block_state(link)));

    size_t rows{};
    BC_REQUIRE(query.set_silents(rows, link, test::block1, false));
    BC_REQUIRE_EQUAL(rows, 0u);
    BC_REQUIRE_EQUAL(query.presilent_records(false), 0u);
    BC_REQUIRE(is_scanned(query.get_block_state(link)));
}

// scan_silent
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_batch_silent__scan_silent__match__expected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(42, simple_send()));

    code error{};
    size_t calls{};
    tx_link_t link{};
    ec_compressed point{};
    const auto handler = [&](const code& ec, tx_link_t tx, const ec_compressed& key) NOEXCEPT
    {
        error = ec;
        link = tx;
        point = key;
        ++calls;
    };

    const stopper cancel{};
    BC_REQUIRE(query.scan_silent(cancel, get_keys(), handler));
    BC_REQUIRE(!error);
    BC_REQUIRE_EQUAL(calls, 1u);
    BC_REQUIRE_EQUAL(link, 42u);
    BC_REQUIRE_EQUAL(point, expected_point);
}

BC_AUTO_TEST_CASE(query_batch_silent__scan_silent__no_match__none)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(42, simple_send()));

    size_t calls{};
    const auto handler = [&](const code&, tx_link_t, const ec_compressed&) NOEXCEPT
    {
        ++calls;
    };

    const receiver keys
    {
        .scan = base16_array("0000000000000000000000000000000000000000000000000000000000000001"),
        .spend = get_keys().spend
    };

    const stopper cancel{};
    BC_REQUIRE(query.scan_silent(cancel, keys, handler));
    BC_REQUIRE_EQUAL(calls, 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__scan_silent__range__expected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(42, simple_send()));
    BC_REQUIRE(query.set_silent(43, simple_send()));

    std::vector<tx_link_t> links{};
    const auto handler = [&](const code&, tx_link_t tx, const ec_compressed&) NOEXCEPT
    {
        links.push_back(tx);
    };

    const stopper cancel{};
    BC_REQUIRE(query.scan_silent(cancel, get_keys(), 1, 2, handler));
    BC_REQUIRE_EQUAL(links, std::vector<tx_link_t>{ 43 });
}

BC_AUTO_TEST_CASE(query_batch_silent__scan_silent__confirmed_heights__selected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(0, simple_send()));

    std::vector<tx_link_t> links{};
    const auto handler = [&](const code&, tx_link_t tx, const ec_compressed&) NOEXCEPT
    {
        links.push_back(tx);
    };

    const stopper cancel{};
    BC_REQUIRE(query.scan_silent(cancel, get_keys(), 0, 1, 0, 0, handler));
    BC_REQUIRE_EQUAL(links, std::vector<tx_link_t>{ 0 });
}

BC_AUTO_TEST_CASE(query_batch_silent__scan_silent__heights_above_top__none)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(0, simple_send()));

    size_t calls{};
    const auto handler = [&](const code&, tx_link_t, const ec_compressed&) NOEXCEPT
    {
        ++calls;
    };

    const stopper cancel{};
    BC_REQUIRE(query.scan_silent(cancel, get_keys(), 0, 1, 1, 9, handler));
    BC_REQUIRE_EQUAL(calls, 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__scan_silent__unconfirmed__selected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(0, simple_send()));
    BC_REQUIRE(query.set_silent(42, simple_send()));

    std::vector<tx_link_t> links{};
    const auto handler = [&](const code&, tx_link_t tx, const ec_compressed&) NOEXCEPT
    {
        links.push_back(tx);
    };

    const stopper cancel{};
    BC_REQUIRE(query.scan_silent(cancel, get_keys(), 0, 2, 1, 1, handler));
    BC_REQUIRE_EQUAL(links, std::vector<tx_link_t>{ 42 });
}

// get_silent_matches

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_matches__short_cut_from_floor__confirmed_selected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(0, simple_send()));

    silent_matches out{};
    const stopper cancel{};
    const auto genesis = test::genesis.transactions_ptr()->front()->hash(false);
    BC_REQUIRE(test::get_silent_matches(query, out, cancel, get_keys(), 0, 1, 0, 0, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(std::get<1>(out.front()), genesis);
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_matches__short_cut_from_floor__confirmable_selected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = test::to_spend(test::genesis_coinbase(), 2u);
    BC_REQUIRE(test::archive_pool(query, tx));
    BC_REQUIRE(query.set_silent(query.to_tx(tx.hash(false)), simple_send()));

    silent_matches out{};
    const stopper cancel{};
    BC_REQUIRE(test::get_silent_matches(query, out, cancel, get_keys(), 0, 1, 0, 0, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(std::get<0>(out.front()), 0u);
    BC_REQUIRE_EQUAL(std::get<1>(out.front()), tx.hash(false));
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_matches__pending_confirmable__filtered_to_same)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = test::to_spend(test::genesis_coinbase(), 2u);
    BC_REQUIRE(test::archive_pool(query, tx));
    BC_REQUIRE(query.set_silent(query.to_tx(tx.hash(false)), simple_send()));

    silent_matches out{};
    tx_links unconfirmed{};
    pool_states states{};
    const stopper cancel{};
    BC_REQUIRE(query.get_silent_matches(out, unconfirmed, cancel, get_keys(), 0, 1, 0, 0, false));
    BC_REQUIRE_EQUAL(unconfirmed, tx_links{ query.to_tx(tx.hash(false)).value });
    BC_REQUIRE(query.pool.get_pool_states(states, unconfirmed, true));
    BC_REQUIRE(query.filter_silent_matches(out, unconfirmed, states));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(std::get<1>(out.front()), tx.hash(false));
    BC_REQUIRE(query.filter_silent_matches(out, unconfirmed, {}));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_matches__pending_with_confirmed__confirmed_kept)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(0, simple_send()));

    silent_matches out{};
    tx_links unconfirmed{};
    const stopper cancel{};
    const auto genesis = test::genesis.transactions_ptr()->front()->hash(false);
    BC_REQUIRE(query.get_silent_matches(out, unconfirmed, cancel, get_keys(), 0, 1, 0, 0, false));
    BC_REQUIRE(unconfirmed.empty());
    BC_REQUIRE(query.filter_silent_matches(out, unconfirmed, {}));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(std::get<1>(out.front()), genesis);
    BC_REQUIRE(!query.filter_silent_matches(out, { 0u, 0u }, {}));
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_matches__unknown__excluded)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::to_spend(test::genesis_coinbase(), 2u)));
    BC_REQUIRE(query.set_silent(1, simple_send()));

    silent_matches out{};
    const stopper cancel{};
    BC_REQUIRE(test::get_silent_matches(query, out, cancel, get_keys(), 0, 1, 0, 0, false));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_matches__above_floor__confirmable)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = test::to_spend(test::genesis_coinbase(), 2u);
    BC_REQUIRE(test::archive_pool(query, tx));
    BC_REQUIRE(query.set_silent(0, simple_send()));
    BC_REQUIRE(query.set_silent(query.to_tx(tx.hash(false)), simple_send()));

    silent_matches out{};
    const stopper cancel{};
    BC_REQUIRE(test::get_silent_matches(query, out, cancel, get_keys(), 1, 2, 0, 0, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(std::get<0>(out.front()), 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_matches__inverted_cut__confirmable_only)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));

    store.set_pooling();
    const auto tx = test::to_spend(test::genesis_coinbase(), 2u);
    BC_REQUIRE(test::archive_pool(query, tx));
    BC_REQUIRE(query.set_silent(0, simple_send()));
    BC_REQUIRE(query.set_silent(query.to_tx(tx.hash(false)), simple_send()));

    silent_matches out{};
    const stopper cancel{};
    BC_REQUIRE(test::get_silent_matches(query, out, cancel, get_keys(), 0, 2, 1, 0, false));
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(std::get<1>(out.front()), tx.hash(false));
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_matches__time_cut__expected)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(0, simple_send()));

    silent_matches included{};
    silent_matches excluded{};
    const stopper cancel{};
    BC_REQUIRE(test::get_silent_matches(query, included, cancel, get_keys(), 0, 1, 0, max_size_t, true));
    BC_REQUIRE(test::get_silent_matches(query, excluded, cancel, get_keys(), 0, 1, max_uint32, max_size_t, true));
    BC_REQUIRE_EQUAL(included.size(), 1u);
    BC_REQUIRE(excluded.empty());
}

// get_silent_floor

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_floor__unmapped__zero)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE_EQUAL(query.get_silent_floor(0, false), 0u);
    BC_REQUIRE_EQUAL(query.get_silent_floor(0, true), 0u);
}

// get_silent_frontier
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_frontier__empty__zero)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE_EQUAL(query.get_silent_frontier(0), 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__get_silent_frontier__written__count)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(42, simple_send()));
    BC_REQUIRE(query.set_silent(43, simple_send()));
    BC_REQUIRE_EQUAL(query.get_silent_frontier(0), 2u);
    BC_REQUIRE_EQUAL(query.get_silent_frontier(1), 2u);
}

// get_scan_start/set_scan_start
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_batch_silent__get_scan_start__unset__terminal)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.get_scan_start(0).is_terminal());
    BC_REQUIRE(query.get_scan_start(header_link::terminal).is_terminal());
    BC_REQUIRE(!query.set_scan_start(header_link::terminal, 42));
}

BC_AUTO_TEST_CASE(query_batch_silent__set_scan_start__gapped__mapped)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_scan_start(2, 42));
    BC_REQUIRE(query.get_scan_start(0).is_terminal());
    BC_REQUIRE(query.get_scan_start(1).is_terminal());
    BC_REQUIRE_EQUAL(query.get_scan_start(2), 42u);
    BC_REQUIRE(query.get_scan_start(3).is_terminal());
}

// set_scan_starts/get_scan_floor
// ----------------------------------------------------------------------------

// Blocks 1-3 archived in order (coinbase links 1-3), rows linked 1, 3, 2, 4.
static bool setup_scan_starts(test::query_accessor& query) NOEXCEPT
{
    const database::context context1{ 0, 1, 0 };
    const database::context context2{ 0, 2, 0 };
    const database::context context3{ 0, 3, 0 };
    return query.initialize(test::genesis)
        && query.set(test::block1, context1, {}, false, false)
        && query.set(test::block2, context2, {}, false, false)
        && query.set(test::block3, context3, {}, false, false)
        && query.push_confirmed(1, false)
        && query.push_confirmed(2, false)
        && query.push_confirmed(3, false)
        && query.set_silent(1, simple_send())
        && query.set_silent(3, simple_send())
        && query.set_silent(2, simple_send())
        && query.set_silent(4, simple_send());
}

BC_AUTO_TEST_CASE(query_batch_silent__set_scan_starts__unarchived__false)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1.header(), database::context{ 0, 1, 0 }, {}, false));

    const stopper cancel{ false };
    BC_REQUIRE(!query.set_scan_starts(cancel, 1, max_size_t, true));
}

BC_AUTO_TEST_CASE(query_batch_silent__set_scan_starts__canceled__false)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(setup_scan_starts(query));

    const stopper cancel{ true };
    BC_REQUIRE(!query.set_scan_starts(cancel, 3, max_size_t, true));
    BC_REQUIRE(query.get_scan_start(3).is_terminal());
}

BC_AUTO_TEST_CASE(query_batch_silent__set_scan_starts__unbounded__first_rows_above_floors)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(setup_scan_starts(query));

    const stopper cancel{ false };
    BC_REQUIRE(query.set_scan_starts(cancel, 3, max_size_t, true));
    BC_REQUIRE_EQUAL(query.get_scan_start(0), 0u);
    BC_REQUIRE_EQUAL(query.get_scan_start(1), 1u);
    BC_REQUIRE_EQUAL(query.get_scan_start(2), 1u);
    BC_REQUIRE_EQUAL(query.get_scan_start(3), 3u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_scan_starts__bounded__clamped)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(setup_scan_starts(query));

    const stopper cancel{ false };
    BC_REQUIRE(query.set_scan_starts(cancel, 3, 2, true));
    BC_REQUIRE_EQUAL(query.get_scan_start(0), 0u);
    BC_REQUIRE_EQUAL(query.get_scan_start(1), 1u);
    BC_REQUIRE_EQUAL(query.get_scan_start(2), 1u);
    BC_REQUIRE_EQUAL(query.get_scan_start(3), 2u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_scan_starts__extended__after_ancestor_start)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(setup_scan_starts(query));

    const stopper cancel{ false };
    BC_REQUIRE(query.set_scan_starts(cancel, 3, max_size_t, true));
    BC_REQUIRE(query.set(test::block4, database::context{ 0, 4, 0 }, {}, false, false));
    BC_REQUIRE(query.set_silent(5, simple_send()));
    BC_REQUIRE(query.set_scan_starts(cancel, 4, max_size_t, false));
    BC_REQUIRE_EQUAL(query.get_scan_start(3), 3u);
    BC_REQUIRE_EQUAL(query.get_scan_start(4), 4u);
}

BC_AUTO_TEST_CASE(query_batch_silent__set_scan_starts__mapped_top__unchanged)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(setup_scan_starts(query));
    BC_REQUIRE(query.set_scan_start(3, 42));

    const stopper cancel{ false };
    BC_REQUIRE(query.set_scan_starts(cancel, 3, max_size_t, false));
    BC_REQUIRE_EQUAL(query.get_scan_start(3), 42u);
    BC_REQUIRE(query.get_scan_start(2).is_terminal());
}

// Blocks archived 3, 1, 2 (coinbase links 1, 2, 3), rows linked 1, 3, 2, 4.
BC_AUTO_TEST_CASE(query_batch_silent__set_scan_starts__archived_before_ancestor__from_first_row)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set(test::block1.header(), database::context{ 0, 1, 0 }, {}, false));
    BC_REQUIRE(query.set(test::block2.header(), database::context{ 0, 2, 0 }, {}, false));
    BC_REQUIRE(query.set(test::block3.header(), database::context{ 0, 3, 0 }, {}, false));
    BC_REQUIRE(query.set(test::block3, false, false));
    BC_REQUIRE(query.set(test::block1, false, false));
    BC_REQUIRE(query.set(test::block2, false, false));
    BC_REQUIRE(query.push_confirmed(1, false));
    BC_REQUIRE(query.push_confirmed(2, false));
    BC_REQUIRE(query.push_confirmed(3, false));
    BC_REQUIRE(query.set_silent(1, simple_send()));
    BC_REQUIRE(query.set_silent(3, simple_send()));
    BC_REQUIRE(query.set_silent(2, simple_send()));
    BC_REQUIRE(query.set_silent(4, simple_send()));
    BC_REQUIRE(query.set_scan_start(2, 42));
    BC_REQUIRE_LT(query.to_coinbase(3), query.to_coinbase(2));

    const stopper cancel{ false };
    BC_REQUIRE(query.set_scan_starts(cancel, 3, max_size_t, false));
    BC_REQUIRE_EQUAL(query.get_scan_start(3), 1u);
}

BC_AUTO_TEST_CASE(query_batch_silent__get_scan_floor__unmapped__zero)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(setup_scan_starts(query));
    BC_REQUIRE_EQUAL(query.get_scan_floor(0), 0u);
    BC_REQUIRE_EQUAL(query.get_scan_floor(3), 0u);
    BC_REQUIRE_EQUAL(query.get_scan_floor(42), 0u);
}

BC_AUTO_TEST_CASE(query_batch_silent__get_scan_floor__mapped__nearest_at_or_below)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(setup_scan_starts(query));
    BC_REQUIRE(query.set_scan_start(1, 1));
    BC_REQUIRE(query.set_scan_start(3, 3));
    BC_REQUIRE_EQUAL(query.get_scan_floor(0), 0u);
    BC_REQUIRE_EQUAL(query.get_scan_floor(1), 1u);
    BC_REQUIRE_EQUAL(query.get_scan_floor(2), 1u);
    BC_REQUIRE_EQUAL(query.get_scan_floor(3), 3u);
    BC_REQUIRE_EQUAL(query.get_scan_floor(42), 3u);
}
// get_scan_frontier
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(query_batch_silent__get_scan_frontier__latched__rows_at_latch)
{
    database::settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.initialize(test::genesis));
    BC_REQUIRE(query.set_silent(42, simple_send()));
    BC_REQUIRE(query.set_silent(43, simple_send()));
    BC_REQUIRE_EQUAL(query.get_scan_frontier(), 0u);
    BC_REQUIRE_EQUAL(query.get_latch_tx(), 0u);
    query.set_pooling();
    BC_REQUIRE(query.set_silent(44, simple_send()));
    BC_REQUIRE_EQUAL(query.get_scan_frontier(), 2u);
    BC_REQUIRE_EQUAL(query.get_latch_tx(), 1u);
}

BC_AUTO_TEST_SUITE_END()
