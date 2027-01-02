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
#include "../mocks/map_store.hpp"

// these include the slow tests (mmap)

BC_FIXTURE_TEST_SUITE(store_tests, test::directory_setup_fixture)

using store_t = store<database::mmap>;
using query_t = query<store_t>;
constexpr uint32_t base_rules = 16387;
constexpr uint32_t bip16_rule = system::chain::flags::bip16_rule;
constexpr uint32_t bip30_rule = system::chain::flags::bip30_rule;
constexpr size_t bip16_bit = 2;

// Mainnet, unbypassed, with bip16 active from block2.
static system::settings reconfigure_bitcoin() NOEXCEPT
{
    system::settings out{ system::chain::selection::mainnet };
    out.bip16_activation_time = test::block2.header().timestamp();
    out.checkpoints.clear();
    return out;
}

static settings reconfigure_settings(const system::settings& bitcoin,
    bool witness=true, uint32_t silent=max_uint32) NOEXCEPT
{
    settings out{ test::database_settings() };
    out.path = TEST_DIRECTORY;
    out.envelope = { bitcoin, out, false, false, witness, silent };
    return out;
}

// Blocks one through three, each candidate, confirmed, valid and confirmable.
static bool reconfigure_chain(query_t& query,
    const system::settings& bitcoin, bool milestone=false) NOEXCEPT
{
    if (!query.initialize(test::genesis))
        return false;

    for (const auto block: { &test::block1, &test::block2, &test::block3 })
    {
        const auto parent = query.get_candidate_chain_state(bitcoin);
        if (!parent)
            return false;

        const system::chain::chain_state state{ *parent, block->header(), bitcoin };
        if (!query.set(*block, state.context(), state.cumulative_work(),
            milestone, false))
            return false;

        const auto link = query.to_header(block->hash());
        if (!query.push_candidate(link) ||
            !query.push_confirmed(link, true) ||
            !query.set_block_valid(link) ||
            !query.set_block_confirmable(link))
            return false;
    }

    return true;
}

// A header above block1 that is neither candidate nor confirmed.
static bool reconfigure_branch(query_t& query, uint32_t rules) NOEXCEPT
{
    const auto& top = test::block2.header();
    const system::chain::header header
    {
        top.version(),
        top.previous_block_hash(),
        hash_digest{ 0x42 },
        top.timestamp(),
        top.bits(),
        top.nonce()
    };

    return query.set(header, context{ rules, 2, 0 }, {}, false);
}

static uint32_t reconfigure_rules(query_t& query,
    const header_link& link) NOEXCEPT
{
    context ctx{};
    return query.get_context(ctx, link) ? ctx.flags : max_uint32;
}

// One scan row, with block1 mapped to it.
static bool reconfigure_scanned(store_t& store, query_t& query) NOEXCEPT
{
    const auto row = store.scan.allocate(1);
    if (row.is_terminal())
        return false;

    store.scan.complete(row, 1);
    return query.set_scan_start(1, row) && is_one(query.scan_records()) &&
        !query.get_scan_start(1).is_terminal();
}

static bool reconfigure_pooled(query_t& query) NOEXCEPT
{
    constexpr context validated{ 0, 1, 0 };
    const auto& tx = test::tx_spend_one_hash;
    tx.inputs_ptr()->front()->metadata.parent_tx = 42;
    return query.set(tx) &&
        query.pool.set_pooled(query.to_tx(tx.hash(false)), tx, validated, 0);
}

BC_AUTO_TEST_CASE(store__reconfigure__unchanged__snapshot_retained)
{
    const auto bitcoin = reconfigure_bitcoin();
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(!instance.snapshot(test::events));
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(test::folder(configuration.path / schema::dir::primary));
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 3u);
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_added__gained_from_activation)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.forks.bip16 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(!instance.snapshot(test::events));

    bitcoin.forks.bip16 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(!test::folder(configuration.path / schema::dir::primary));
    BC_REQUIRE(instance.get_envelope().forks.bip16);
    BC_REQUIRE_EQUAL(instance.get_activation(bip16_bit).link, 2u);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 1), base_rules | bip30_rule);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 2), base_rules | bip30_rule | bip16_rule);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 3), base_rules | bip30_rule | bip16_rule);
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 1u);
    BC_REQUIRE_EQUAL(query_.get_top_candidate(), 3u);
    BC_REQUIRE(query_.is_validated(1));
    BC_REQUIRE(!query_.is_validated(2));
    BC_REQUIRE(!query_.is_validated(3));
    BC_REQUIRE(query_.is_confirmable(2));
    BC_REQUIRE(query_.is_strong_block(1));
    BC_REQUIRE(!query_.is_strong_block(2));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_added_without_activation_time__activated_at_first)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.bip16_activation_time = 0;
    bitcoin.forks.bip16 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));

    bitcoin.forks.bip16 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE_EQUAL(instance.get_activation(bip16_bit).flags, base_rules | bip30_rule | bip16_rule);
    BC_REQUIRE_EQUAL(instance.get_activation(bip16_bit).link, 1u);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 0), 0u);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 1), base_rules | bip30_rule | bip16_rule);
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_added_milestoned__gained_not_popped)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.forks.bip16 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin, true));

    bitcoin.forks.bip16 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 3), base_rules | bip30_rule | bip16_rule);
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 3u);
    BC_REQUIRE(query_.is_validated(3));
    BC_REQUIRE(query_.is_strong_block(3));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip341_added_milestoned_silent__popped_unscanned)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.bip9_bit2_deployment.start = system::chain::chain_state::deployment::always_active;
    bitcoin.forks.bip341 = false;
    const auto configuration = reconfigure_settings(bitcoin, true, 0);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin, true));

    bitcoin.forks.bip341 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(is_zero(query_.get_top_confirmed()));
    BC_REQUIRE(!is_scanned(query_.get_block_state(1)));
    BC_REQUIRE(query_.is_validated(1));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_added__reopened_added)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.forks.bip16 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));

    bitcoin.forks.bip16 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(!instance.close(test::events));
    BC_REQUIRE(!instance.open(test::events));
    BC_REQUIRE(instance.get_envelope().forks.bip16);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 2), base_rules | bip30_rule | bip16_rule);
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 1u);
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_added_pooled__pool_dropped)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.forks.bip16 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(reconfigure_pooled(query_));
    BC_REQUIRE(query_.set_pool_top(3));

    bitcoin.forks.bip16 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(is_zero(query_.pool_records()));
    BC_REQUIRE(query_.get_pool_top().is_terminal());
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_removed__lost_from_activation)
{
    auto bitcoin = reconfigure_bitcoin();
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(reconfigure_pooled(query_));
    BC_REQUIRE(query_.set_activation(bip16_rule, 2));

    bitcoin.forks.bip16 = false;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(!instance.get_envelope().forks.bip16);
    BC_REQUIRE_EQUAL(instance.get_activation(bip16_bit).link, header_link::terminal);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 1), base_rules | bip30_rule);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 2), base_rules | bip30_rule);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 3), base_rules | bip30_rule);
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 3u);
    BC_REQUIRE(query_.is_validated(3));
    BC_REQUIRE(query_.is_confirmable(3));
    BC_REQUIRE(is_one(query_.pool_records()));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_removed_unconfirmable__unvalidated)
{
    auto bitcoin = reconfigure_bitcoin();
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(query_.set_block_unconfirmable(1));
    BC_REQUIRE(query_.set_block_unconfirmable(3));

    bitcoin.forks.bip16 = false;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(query_.is_unconfirmable(1));
    BC_REQUIRE(!query_.is_unconfirmable(3));
    BC_REQUIRE(!query_.is_validated(3));
    BC_REQUIRE(!query_.is_confirmable(3));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_removed_branch__lost)
{
    auto bitcoin = reconfigure_bitcoin();
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(reconfigure_branch(query_, base_rules | bip30_rule | bip16_rule));

    bitcoin.forks.bip16 = false;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 4), base_rules | bip30_rule);
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip16_added_branch__gained)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.forks.bip16 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(reconfigure_branch(query_, base_rules | bip30_rule));

    bitcoin.forks.bip16 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 4), base_rules | bip30_rule | bip16_rule);
    BC_REQUIRE(!query_.is_unconfirmable(4));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip68_added__unvalidated_unconfirmable)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.bip9_bit0_deployment.start = system::chain::chain_state::deployment::always_active;
    bitcoin.forks.bip68 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));

    bitcoin.forks.bip68 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(is_zero(query_.get_top_confirmed()));
    BC_REQUIRE_EQUAL(query_.get_top_candidate(), 3u);
    BC_REQUIRE(!query_.is_validated(1));
    BC_REQUIRE(!query_.is_confirmable(1));
    BC_REQUIRE(!query_.is_unconfirmable(1));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip341_added_silent__unscanned)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.bip9_bit2_deployment.start = system::chain::chain_state::deployment::always_active;
    bitcoin.forks.bip341 = false;
    const auto configuration = reconfigure_settings(bitcoin, true, 0);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(is_scanned(query_.get_block_state(1)));

    bitcoin.forks.bip341 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(is_zero(query_.get_top_confirmed()));
    BC_REQUIRE(!is_scanned(query_.get_block_state(1)));
    BC_REQUIRE(!is_scanned(query_.get_block_state(3)));
    BC_REQUIRE(!query_.is_validated(1));
    BC_REQUIRE(query_.is_confirmable(1));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip341_added_milestoned_unsilent__scanned_not_popped)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.bip9_bit2_deployment.start = system::chain::chain_state::deployment::always_active;
    bitcoin.forks.bip341 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin, true));

    bitcoin.forks.bip341 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 3u);
    BC_REQUIRE(is_scanned(query_.get_block_state(1)));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip341_added_silent_above__scanned_below)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.bip9_bit2_deployment.start = system::chain::chain_state::deployment::always_active;
    bitcoin.forks.bip341 = false;
    const auto configuration = reconfigure_settings(bitcoin, true, 3);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin, true));

    bitcoin.forks.bip341 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 2u);
    BC_REQUIRE(is_scanned(query_.get_block_state(2)));
    BC_REQUIRE(!is_scanned(query_.get_block_state(3)));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip341_removed__scan_dropped)
{
    auto bitcoin = reconfigure_bitcoin();
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(reconfigure_scanned(instance, query_));

    bitcoin.forks.bip341 = false;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(is_zero(query_.scan_records()));
    BC_REQUIRE(query_.get_scan_start(1).is_terminal());
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 3u);
    BC_REQUIRE(query_.is_validated(3));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip30_added__state_unchanged)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.forks.bip30 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));

    bitcoin.forks.bip30 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(instance.get_envelope().forks.bip30);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 0), 0u);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 1), base_rules | bip30_rule);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 3), base_rules | bip30_rule | bip16_rule);
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 3u);
    BC_REQUIRE(query_.is_validated(3));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip34_added_insufficient_version__unconfirmable_popped)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.bip34_enforcement_threshold = 0;
    bitcoin.forks.bip34 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));

    bitcoin.forks.bip34 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(instance.get_envelope().forks.bip34);
    BC_REQUIRE(is_zero(query_.get_top_confirmed()));
    BC_REQUIRE(is_zero(query_.get_top_candidate()));
    BC_REQUIRE(query_.is_unconfirmable(1));
    BC_REQUIRE(query_.is_unconfirmable(2));
    BC_REQUIRE(query_.is_unconfirmable(3));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip34_added_insufficient_version_branch__unconfirmable)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.bip34_enforcement_threshold = 0;
    bitcoin.forks.bip34 = false;
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));
    BC_REQUIRE(reconfigure_branch(query_, base_rules | bip30_rule | bip16_rule));

    bitcoin.forks.bip34 = true;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(query_.is_unconfirmable(4));
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__bip141_added_unwitnessed__reconfigure_witness)
{
    auto bitcoin = reconfigure_bitcoin();
    bitcoin.forks.bip141 = false;
    const auto configuration = reconfigure_settings(bitcoin, false);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));

    bitcoin.forks.bip141 = true;
    BC_REQUIRE_EQUAL(instance.reconfigure(bitcoin, test::events), error::reconfigure_witness);
    BC_REQUIRE(!instance.get_envelope().forks.bip141);
    BC_REQUIRE_EQUAL(query_.get_top_confirmed(), 3u);
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_CASE(store__reconfigure__retarget_changed__unchanged)
{
    auto bitcoin = reconfigure_bitcoin();
    const auto configuration = reconfigure_settings(bitcoin);
    store_t instance{ configuration };
    query_t query_{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(reconfigure_chain(query_, bitcoin));

    bitcoin.forks.retarget = false;
    BC_REQUIRE(!instance.reconfigure(bitcoin, test::events));
    BC_REQUIRE(instance.get_envelope().forks.retarget);
    BC_REQUIRE_EQUAL(reconfigure_rules(query_, 1), base_rules | bip30_rule);
    BC_REQUIRE(!instance.close(test::events));
}

BC_AUTO_TEST_SUITE_END()
