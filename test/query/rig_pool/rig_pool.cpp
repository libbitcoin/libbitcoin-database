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
#include "../../mocks/blocks.hpp"
#include "../../mocks/chunk_store.hpp"
#include "../../mocks/map_store.hpp"

BC_FIXTURE_TEST_SUITE(query_rig_pool_tests, test::directory_setup_fixture)

using rig_record = table::rig::record;
using worker_record = table::worker::record;
using share_record = table::share::record;
constexpr auto no_worker = table::worker::link::terminal;
constexpr auto no_share = table::share::link::terminal;

// A rig, worker and share distinguished by one field each.
static rig_record to_rig(uint16_t port) NOEXCEPT
{
    rig_record out{};
    out.connected = 1;
    out.service_ = table::rig::service::btcd;
    out.transport_ = table::rig::transport::https;
    out.port = port;
    return out;
}

static worker_record to_worker(uint8_t name) NOEXCEPT
{
    worker_record out{};
    out.kind = table::worker::address_kind::p2wpkh;
    out.name.front() = name;
    return out;
}

static share_record to_share(uint32_t time) NOEXCEPT
{
    share_record out{};
    out.target = 0x1d00ffff;
    out.time = time;
    return out;
}

// Write a rig with its first worker and share.
static rig_link to_written(auto& query, uint16_t port) NOEXCEPT
{
    rig_link link{};
    worker_link worker{};
    share_link share{};
    query.rig.set_rig(link, worker, share, to_rig(port), to_worker(1),
        to_share(port));

    return link;
}

// set_rig

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__first__written_active_with_worker_and_share)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    auto rig = to_rig(42);
    rig.rejected = 3;
    rig_link link{};
    worker_link worker{};
    share_link share{};
    const auto written = query.rig.set_rig(link, worker, share, rig, to_worker(7), to_share(10));

    rig_record rig_out{};
    worker_record worker_out{};
    share_record share_out{};
    const worker_links workers{ 0 };
    BC_REQUIRE(written);
    BC_REQUIRE_EQUAL(link, 0u);
    BC_REQUIRE_EQUAL(worker, 0u);
    BC_REQUIRE_EQUAL(share, 0u);
    BC_REQUIRE_EQUAL(query.rig_records(), 1u);
    BC_REQUIRE(query.rig.is_written_rig(link));
    BC_REQUIRE(query.rig.is_active_rig(link));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(link), 3u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(link), worker);
    BC_REQUIRE(query.rig.to_workers(link) == workers);
    BC_REQUIRE_EQUAL(query.rig.to_share(worker), share);
    BC_REQUIRE(query.rig.get_rig(rig_out, link));
    BC_REQUIRE(rig_out.active);
    BC_REQUIRE_EQUAL(rig_out.connected, 1u);
    BC_REQUIRE_EQUAL(rig_out.worker_fk, worker.value);
    BC_REQUIRE_EQUAL(rig_out.port, 42u);
    BC_REQUIRE(rig_out.service_ == table::rig::service::btcd);
    BC_REQUIRE(rig_out.transport_ == table::rig::transport::https);
    BC_REQUIRE(query.rig.get_worker(worker_out, worker));
    BC_REQUIRE_EQUAL(worker_out.worker_fk, no_worker);
    BC_REQUIRE_EQUAL(worker_out.share_fk, share.value);
    BC_REQUIRE_EQUAL(worker_out.rig_fk, link.value);
    BC_REQUIRE_EQUAL(worker_out.name.front(), 7u);
    BC_REQUIRE(query.rig.get_share(share_out, share));
    BC_REQUIRE_EQUAL(share_out.share_fk, no_share);
    BC_REQUIRE_EQUAL(share_out.worker_fk, worker.value);
    BC_REQUIRE_EQUAL(share_out.time, 10u);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__inactive_and_worker_given__overridden)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    auto rig = to_rig(42);
    rig.active = false;
    rig.worker_fk = 7;
    rig_link link{};
    worker_link worker{};
    share_link share{};
    const auto written = query.rig.set_rig(link, worker, share, rig, to_worker(1), to_share(10));
    BC_REQUIRE(written);
    BC_REQUIRE(query.rig.is_active_rig(link));
    BC_REQUIRE_EQUAL(query.rig.to_worker(link), worker);
}

// get_rig

BC_AUTO_TEST_CASE(query_rig_pool__get_rig__unallocated__false_unwritten_no_cells)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    rig_record out{};
    BC_REQUIRE(!query.rig.get_rig(out, 0));
    BC_REQUIRE(!query.rig.get_rig(out, {}));
    BC_REQUIRE(!query.rig.is_written_rig(0));
    BC_REQUIRE(!query.rig.is_active_rig(0));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(0), 0u);
    BC_REQUIRE(query.rig.to_worker(0).is_terminal());
    BC_REQUIRE(query.rig.to_workers(0).empty());
}

BC_AUTO_TEST_CASE(query_rig_pool__is_written_rig__allocated_unpublished__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto link = store.rig.allocate(1);
    BC_REQUIRE_EQUAL(link, 0u);
    BC_REQUIRE(!query.rig.is_written_rig(link));
    BC_REQUIRE(!query.rig.is_active_rig(link));
}

// set_rejected

BC_AUTO_TEST_CASE(query_rig_pool__set_rejected__twice__two)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto link = to_written(query, 1);
    const auto first = query.rig.set_rejected(link);
    const auto second = query.rig.set_rejected(link);

    rig_record out{};
    BC_REQUIRE(first);
    BC_REQUIRE(second);
    BC_REQUIRE_EQUAL(query.rig.get_rejected(link), 2u);
    BC_REQUIRE(query.rig.get_rig(out, link));
    BC_REQUIRE_EQUAL(out.rejected, 2u);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rejected__unallocated__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(!query.rig.set_rejected(0));
}

// set_inactive

BC_AUTO_TEST_CASE(query_rig_pool__set_inactive__active__inactive_written)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto link = to_written(query, 1);
    const auto cleared = query.rig.set_inactive(link);

    rig_record out{};
    BC_REQUIRE(cleared);
    BC_REQUIRE(!query.rig.is_active_rig(link));
    BC_REQUIRE(query.rig.is_written_rig(link));
    BC_REQUIRE(query.rig.get_rig(out, link));
    BC_REQUIRE(!out.active);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_inactive__unallocated__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(!query.rig.set_inactive(0));
}

// to_active_rigs

BC_AUTO_TEST_CASE(query_rig_pool__to_active_rigs__mixed__written_active_from_first)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    to_written(query, 1);
    to_written(query, 2);
    store.rig.allocate(1);
    to_written(query, 4);
    to_written(query, 5);
    query.rig.set_inactive(3);

    const rig_links all{ 0, 1, 4 };
    const rig_links from_one{ 1, 4 };
    const rig_links from_two{ 4 };
    BC_REQUIRE(query.rig.to_active_rigs(0) == all);
    BC_REQUIRE(query.rig.to_active_rigs(1) == from_one);
    BC_REQUIRE(query.rig.to_active_rigs(2) == from_two);
    BC_REQUIRE(query.rig.to_active_rigs(5).empty());
}

// set_worker

BC_AUTO_TEST_CASE(query_rig_pool__set_worker__written_rig__newest_first_with_share)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    to_written(query, 1);
    const auto rig = to_written(query, 2);
    worker_link worker{};
    share_link share{};
    const auto written = query.rig.set_worker(worker, share, rig, to_worker(3), to_share(30));

    worker_record worker_out{};
    share_record share_out{};
    const worker_links expected{ 2, 1 };
    BC_REQUIRE(written);
    BC_REQUIRE_EQUAL(worker, 2u);
    BC_REQUIRE_EQUAL(share, 2u);
    BC_REQUIRE_EQUAL(query.worker_records(), 3u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(rig), worker);
    BC_REQUIRE(query.rig.to_workers(rig) == expected);
    BC_REQUIRE_EQUAL(query.rig.to_share(worker), share);
    BC_REQUIRE(query.rig.get_worker(worker_out, worker));
    BC_REQUIRE_EQUAL(worker_out.worker_fk, 1u);
    BC_REQUIRE_EQUAL(worker_out.share_fk, share.value);
    BC_REQUIRE_EQUAL(worker_out.rig_fk, rig.value);
    BC_REQUIRE_EQUAL(worker_out.name.front(), 3u);
    BC_REQUIRE(worker_out.kind == table::worker::address_kind::p2wpkh);
    BC_REQUIRE(query.rig.get_share(share_out, share));
    BC_REQUIRE_EQUAL(share_out.share_fk, no_share);
    BC_REQUIRE_EQUAL(share_out.worker_fk, worker.value);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_worker__unallocated_rig__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    worker_link worker{};
    share_link share{};
    const auto written = query.rig.set_worker(worker, share, 0, to_worker(1), to_share(10));
    BC_REQUIRE(!written);
    BC_REQUIRE_EQUAL(query.worker_records(), 0u);
    BC_REQUIRE_EQUAL(query.share_records(), 0u);
}

BC_AUTO_TEST_CASE(query_rig_pool__get_worker__unallocated__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    worker_record out{};
    BC_REQUIRE(!query.rig.get_worker(out, 0));
    BC_REQUIRE(query.rig.to_share(0).is_terminal());
    BC_REQUIRE(query.rig.to_shares(0).empty());
}

// set_share

BC_AUTO_TEST_CASE(query_rig_pool__set_share__two_after_first__newest_first_to_limit)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto rig = to_written(query, 10);
    const auto worker = query.rig.to_worker(rig);
    const auto second = query.rig.set_share(worker, to_share(20));
    const auto third = query.rig.set_share(worker, to_share(30));

    share_record out{};
    const share_links all{ 2, 1, 0 };
    const share_links two{ 2, 1 };
    BC_REQUIRE_EQUAL(second, 1u);
    BC_REQUIRE_EQUAL(third, 2u);
    BC_REQUIRE_EQUAL(query.share_records(), 3u);
    BC_REQUIRE_EQUAL(query.rig.to_share(worker), third);
    BC_REQUIRE(query.rig.to_shares(worker) == all);
    BC_REQUIRE(query.rig.to_shares(worker, 2) == two);
    BC_REQUIRE(query.rig.to_shares(worker, 0).empty());
    BC_REQUIRE(query.rig.get_share(out, third));
    BC_REQUIRE_EQUAL(out.share_fk, second.value);
    BC_REQUIRE_EQUAL(out.worker_fk, worker.value);
    BC_REQUIRE_EQUAL(out.time, 30u);
    BC_REQUIRE_EQUAL(out.target, 0x1d00ffffu);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_share__unallocated_worker__terminal)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.rig.set_share(0, to_share(1)).is_terminal());

    share_record out{};
    BC_REQUIRE(!query.rig.get_share(out, 1));
}

// mapped store

// compact

BC_AUTO_TEST_CASE(query_rig_pool__compact__no_rig_active__tables_emptied)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    const auto first = to_written(query, 1);
    const auto second = to_written(query, 2);
    BC_REQUIRE(query.rig.set_inactive(first));
    BC_REQUIRE(query.rig.set_inactive(second));
    BC_REQUIRE(query.rig.compact(compacted, 10));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 0u);
    BC_REQUIRE_EQUAL(store.worker.count(), 0u);
    BC_REQUIRE_EQUAL(store.share.count(), 0u);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__empty__not_compacted)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{ true };
    BC_REQUIRE(query.rig.compact(compacted, 10));
    BC_REQUIRE(!compacted);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__all_active_within_limit__not_compacted)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{ true };
    to_written(query, 1);
    to_written(query, 2);
    BC_REQUIRE(query.rig.compact(compacted, 2));
    BC_REQUIRE(!compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 2u);
    BC_REQUIRE_EQUAL(store.worker.count(), 2u);
    BC_REQUIRE_EQUAL(store.share.count(), 2u);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__inactive_below_active__shares_dropped_links_kept)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    share_record share{};
    const auto first = to_written(query, 1);
    const auto second = to_written(query, 2);
    BC_REQUIRE(!query.rig.set_share(0, to_share(3)).is_terminal());
    BC_REQUIRE(!query.rig.set_share(1, to_share(4)).is_terminal());
    BC_REQUIRE(query.rig.set_inactive(first));
    BC_REQUIRE(query.rig.compact(compacted, 10));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 2u);
    BC_REQUIRE_EQUAL(store.worker.count(), 2u);
    BC_REQUIRE_EQUAL(store.share.count(), 2u);
    BC_REQUIRE(query.rig.is_active_rig(second));
    BC_REQUIRE((query.rig.to_shares(1) == share_links{ 1, 0 }));
    BC_REQUIRE(query.rig.get_share(share, 1));
    BC_REQUIRE_EQUAL(share.time, 4u);
    BC_REQUIRE_EQUAL(share.share_fk, 0u);
    BC_REQUIRE(query.rig.get_share(share, 0));
    BC_REQUIRE_EQUAL(share.time, 2u);
    BC_REQUIRE_EQUAL(share.share_fk, no_share);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__inactive_above_active__rows_truncated)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    const auto first = to_written(query, 1);
    const auto second = to_written(query, 2);
    BC_REQUIRE(query.rig.set_inactive(second));
    BC_REQUIRE(query.rig.compact(compacted, 10));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 1u);
    BC_REQUIRE_EQUAL(store.worker.count(), 1u);
    BC_REQUIRE_EQUAL(store.share.count(), 1u);
    BC_REQUIRE(query.rig.is_active_rig(first));
    BC_REQUIRE((query.rig.to_shares(0) == share_links{ 0 }));
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__above_limit__oldest_dropped)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    share_record share{};
    to_written(query, 1);
    to_written(query, 2);
    BC_REQUIRE(!query.rig.set_share(0, to_share(3)).is_terminal());
    BC_REQUIRE(!query.rig.set_share(0, to_share(4)).is_terminal());
    BC_REQUIRE(query.rig.compact(compacted, 2));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.share.count(), 2u);
    BC_REQUIRE((query.rig.to_shares(0) == share_links{ 1, 0 }));
    BC_REQUIRE(query.rig.to_shares(1).empty());
    BC_REQUIRE(query.rig.to_share(1).is_terminal());
    BC_REQUIRE(query.rig.get_share(share, 0));
    BC_REQUIRE_EQUAL(share.time, 3u);
    BC_REQUIRE_EQUAL(share.share_fk, no_share);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__zero_limit__no_shares_rigs_kept)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    const auto first = to_written(query, 1);
    BC_REQUIRE(query.rig.compact(compacted, 0));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.share.count(), 0u);
    BC_REQUIRE(query.rig.is_active_rig(first));
    BC_REQUIRE(query.rig.to_share(0).is_terminal());
    BC_REQUIRE(!query.rig.set_share(0, to_share(5)).is_terminal());
    BC_REQUIRE((query.rig.to_shares(0) == share_links{ 0 }));
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__rows_held__skipped)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{ true };
    const auto first = to_written(query, 1);
    BC_REQUIRE(query.rig.set_inactive(first));
    const auto held = query.rig.hold();
    BC_REQUIRE(query.rig.compact(compacted, 10));
    BC_REQUIRE(!compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 1u);
}

BC_AUTO_TEST_CASE(query_rig_pool__reopen__rows_written__updated_in_place)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    store<database::mmap> store{ settings };
    query<database::store<database::mmap>> query{ store };
    BC_REQUIRE(!store.create(test::events));

    worker_link worker{};
    share_link share{};
    worker_link second{};
    share_link other{};
    const auto rig = to_written(query, 1);
    const auto first = query.rig.to_worker(rig);
    const auto close1 = store.close(test::events);
    const auto open1 = store.open(test::events);
    const auto rejected = query.rig.set_rejected(rig);
    const auto appended = query.rig.set_share(first, to_share(20));
    const auto added = query.rig.set_worker(second, other, rig, to_worker(2), to_share(30));
    const auto cleared = query.rig.set_inactive(rig);
    const auto close2 = store.close(test::events);
    const auto open2 = store.open(test::events);

    const worker_links workers{ 1, 0 };
    BC_REQUIRE(!close1);
    BC_REQUIRE(!open1);
    BC_REQUIRE(rejected);
    BC_REQUIRE_EQUAL(appended, 1u);
    BC_REQUIRE(added);
    BC_REQUIRE(cleared);
    BC_REQUIRE(!close2);
    BC_REQUIRE(!open2);
    BC_REQUIRE_EQUAL(query.rig_records(), 1u);
    BC_REQUIRE_EQUAL(query.worker_records(), 2u);
    BC_REQUIRE_EQUAL(query.share_records(), 3u);
    BC_REQUIRE(query.rig.is_written_rig(rig));
    BC_REQUIRE(!query.rig.is_active_rig(rig));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(rig), 1u);
    BC_REQUIRE(query.rig.to_workers(rig) == workers);
    BC_REQUIRE_EQUAL(query.rig.to_share(first), appended);
    BC_REQUIRE_EQUAL(query.rig.to_share(second), other);
    BC_REQUIRE(!store.close(test::events));
}

BC_AUTO_TEST_CASE(query_rig_pool__restore__rows_written__empty)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    store<database::mmap> store{ settings };
    query<database::store<database::mmap>> query{ store };
    BC_REQUIRE(!store.create(test::events));
    BC_REQUIRE(query.initialize(test::genesis));

    to_written(query, 1);
    BC_REQUIRE(!store.snapshot(test::events));
    BC_REQUIRE(!store.close(test::events));

    BC_REQUIRE(test::create(test::flush_lock_file(settings.path)));
    BC_REQUIRE(!store.restore(test::events));
    BC_REQUIRE_EQUAL(query.rig_records(), 0u);
    BC_REQUIRE_EQUAL(query.worker_records(), 0u);
    BC_REQUIRE_EQUAL(query.share_records(), 0u);
    BC_REQUIRE(!store.close(test::events));
    BC_REQUIRE(!store.open(test::events));
    BC_REQUIRE_EQUAL(query.rig_records(), 0u);
    BC_REQUIRE(!store.close(test::events));
}

BC_AUTO_TEST_CASE(query_rig_pool__migrate__4_0_36__tables_created_empty)
{
    settings configuration{ test::database_settings() };
    configuration.path = TEST_DIRECTORY;
    test::map_store instance{ configuration };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(!instance.close(test::events));
    BC_REQUIRE(test::remove(instance.rig_head_file()));
    BC_REQUIRE(test::remove(instance.rig_body_file()));
    BC_REQUIRE(test::remove(instance.worker_head_file()));
    BC_REQUIRE(test::remove(instance.worker_body_file()));
    BC_REQUIRE(test::remove(instance.share_head_file()));
    BC_REQUIRE(test::remove(instance.share_body_file()));

    database::envelope configured{};
    auto image = test::envelope_4_0_31;
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(test::create(instance.envelope_head_file(), image));

    system::config::version original{};
    BC_REQUIRE(!instance.migrate(original, configured, test::events));
    BC_REQUIRE(original == system::config::version(4, 0, 36, 0));
    BC_REQUIRE(test::exists(instance.rig_head_file()));
    BC_REQUIRE(test::exists(instance.rig_body_file()));
    BC_REQUIRE(test::exists(instance.worker_head_file()));
    BC_REQUIRE(test::exists(instance.worker_body_file()));
    BC_REQUIRE(test::exists(instance.share_head_file()));
    BC_REQUIRE(test::exists(instance.share_body_file()));
    BC_REQUIRE(!instance.open(test::events));
    BC_REQUIRE_EQUAL(instance.rig.count(), 0u);
    BC_REQUIRE_EQUAL(instance.worker.count(), 0u);
    BC_REQUIRE_EQUAL(instance.share.count(), 0u);
    BC_REQUIRE(!instance.close(test::events));

    database::envelope stored{};
    BC_REQUIRE(!instance.read_envelope(stored));
    BC_REQUIRE(stored.schema == envelope::compiled);
}

BC_AUTO_TEST_CASE(query_rig_pool__migrate__4_0_37__tables_emptied)
{
    settings configuration{ test::database_settings() };
    configuration.path = TEST_DIRECTORY;
    test::map_store instance{ configuration };
    query<database::store<database::mmap>> query{ instance };
    BC_REQUIRE(!instance.create(test::events));

    to_written(query, 1);
    BC_REQUIRE(!instance.close(test::events));

    database::envelope configured{};
    auto image = test::envelope_4_0_31;
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(test::create(instance.envelope_head_file(), image));

    system::config::version original{};
    BC_REQUIRE(!instance.migrate(original, configured, test::events));
    BC_REQUIRE(original == system::config::version(4, 0, 37, 0));
    BC_REQUIRE(!instance.open(test::events));
    BC_REQUIRE_EQUAL(instance.rig.count(), 0u);
    BC_REQUIRE_EQUAL(instance.worker.count(), 0u);
    BC_REQUIRE_EQUAL(instance.share.count(), 0u);
    BC_REQUIRE(!instance.close(test::events));

    database::envelope stored{};
    BC_REQUIRE(!instance.read_envelope(stored));
    BC_REQUIRE(stored.schema == envelope::compiled);
}

BC_AUTO_TEST_SUITE_END()
