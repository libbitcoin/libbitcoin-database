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

// Write a rig of the key with its first worker of the same key and a share.
static bool to_written(auto& query, rig_id rid) NOEXCEPT
{
    share_link share{};
    return query.rig.set_rig(share, rid, rid, to_rig(42), to_worker(1),
        to_share(rid));
}

// set_rig

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__first__found_active_with_worker_and_share)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    share_link share{};
    rig_record rig{};
    worker_record worker{};
    share_record credit{};
    BC_REQUIRE(query.rig.set_rig(share, 7, 9, to_rig(42), to_worker(1), to_share(3)));
    BC_REQUIRE_EQUAL(share, 0u);
    BC_REQUIRE_EQUAL(query.rig.to_rig(7), 0u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(9), 0u);
    BC_REQUIRE_EQUAL(query.rig.get_rig_id(0), 7u);
    BC_REQUIRE_EQUAL(query.rig.get_worker_id(0), 9u);
    BC_REQUIRE(query.rig.is_written_rig(0));
    BC_REQUIRE(query.rig.is_active_rig(0));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(0), 0u);
    BC_REQUIRE(query.rig.get_rig(rig, 0));
    BC_REQUIRE_EQUAL(rig.connected, 1u);
    BC_REQUIRE_EQUAL(rig.port, 42u);
    BC_REQUIRE(rig.active);
    BC_REQUIRE(query.rig.get_worker(worker, 0));
    BC_REQUIRE_EQUAL(worker.rid, 7u);
    BC_REQUIRE_EQUAL(worker.name.front(), 1u);
    BC_REQUIRE(query.rig.get_share(credit, 0));
    BC_REQUIRE_EQUAL(credit.wid, 9u);
    BC_REQUIRE_EQUAL(credit.time, 3u);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__inactive_given__active)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    share_link share{};
    auto rig = to_rig(42);
    rig.active = false;
    BC_REQUIRE(query.rig.set_rig(share, 7, 9, rig, to_worker(1), to_share(3)));
    BC_REQUIRE(query.rig.is_active_rig(0));
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__two__each_found_by_key)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE(to_written(query, 0));
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE_EQUAL(query.rig.to_rig(0), 0u);
    BC_REQUIRE_EQUAL(query.rig.to_rig(1), 1u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(0), 0u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(1), 1u);
}

// to_rig/to_worker

BC_AUTO_TEST_CASE(query_rig_pool__to_rig__unknown__terminal_no_row)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    rig_record rig{};
    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE(query.rig.to_rig(8).is_terminal());
    BC_REQUIRE(!query.rig.get_rig(rig, query.rig.to_rig(8)));
    BC_REQUIRE(!query.rig.is_written_rig(1));
    BC_REQUIRE(!query.rig.is_active_rig(1));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(1), 0u);
}

BC_AUTO_TEST_CASE(query_rig_pool__to_worker__unknown__terminal_no_row)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    worker_record worker{};
    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE(query.rig.to_worker(8).is_terminal());
    BC_REQUIRE(!query.rig.get_worker(worker, query.rig.to_worker(8)));
}

// set_rejected

BC_AUTO_TEST_CASE(query_rig_pool__set_rejected__twice__two)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    rig_record rig{};
    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE(query.rig.set_rejected(0));
    BC_REQUIRE(query.rig.set_rejected(0));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(0), 2u);
    BC_REQUIRE(query.rig.get_rig(rig, 0));
    BC_REQUIRE_EQUAL(rig.rejected, 2u);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rejected__no_row__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE(!query.rig.set_rejected(0));
    BC_REQUIRE(!query.rig.set_rejected({}));
}

// set_inactive

BC_AUTO_TEST_CASE(query_rig_pool__set_inactive__active__inactive_written)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE(query.rig.set_inactive(0));
    BC_REQUIRE(query.rig.is_written_rig(0));
    BC_REQUIRE(!query.rig.is_active_rig(0));
}

BC_AUTO_TEST_CASE(query_rig_pool__set_inactive__no_row__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE(!query.rig.set_inactive(0));
}

// to_active_rigs

BC_AUTO_TEST_CASE(query_rig_pool__to_active_rigs__mixed__active_in_row_order)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE(to_written(query, 5));
    BC_REQUIRE(to_written(query, 6));
    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE(query.rig.set_inactive(1));
    BC_REQUIRE((query.rig.to_active_rigs() == rig_links{ 0, 2 }));
}

// set_worker

BC_AUTO_TEST_CASE(query_rig_pool__set_worker__second_of_rig__found_with_rig_key_and_share)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    share_link share{};
    worker_record worker{};
    share_record credit{};
    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE(query.rig.set_worker(share, 7, 100, to_worker(2), to_share(4)));
    BC_REQUIRE_EQUAL(share, 1u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(100), 1u);
    BC_REQUIRE(query.rig.get_worker(worker, 1));
    BC_REQUIRE_EQUAL(worker.rid, 7u);
    BC_REQUIRE_EQUAL(worker.name.front(), 2u);
    BC_REQUIRE(query.rig.get_share(credit, 1));
    BC_REQUIRE_EQUAL(credit.wid, 100u);
}

// set_share

BC_AUTO_TEST_CASE(query_rig_pool__set_share__two__appended_with_worker_key)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    share_record credit{};
    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE_EQUAL(query.rig.set_share(7, to_share(4)), 1u);
    BC_REQUIRE_EQUAL(query.rig.set_share(7, to_share(5)), 2u);
    BC_REQUIRE(query.rig.get_share(credit, 2));
    BC_REQUIRE_EQUAL(credit.wid, 7u);
    BC_REQUIRE_EQUAL(credit.time, 5u);
}

// clear

BC_AUTO_TEST_CASE(query_rig_pool__clear__rows__empty_keys_not_found)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE(query.rig.clear());
    BC_REQUIRE_EQUAL(store.rig.count(), 0u);
    BC_REQUIRE_EQUAL(store.worker.count(), 0u);
    BC_REQUIRE_EQUAL(store.share.count(), 0u);
    BC_REQUIRE(query.rig.to_rig(7).is_terminal());
    BC_REQUIRE(query.rig.to_worker(7).is_terminal());
}

// compact

BC_AUTO_TEST_CASE(query_rig_pool__compact__no_rig_active__tables_emptied)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(to_written(query, 2));
    BC_REQUIRE(query.rig.set_inactive(0));
    BC_REQUIRE(query.rig.set_inactive(1));
    BC_REQUIRE(!query.rig.compact(compacted, 10, test::events_handler));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 0u);
    BC_REQUIRE_EQUAL(store.worker.count(), 0u);
    BC_REQUIRE_EQUAL(store.share.count(), 0u);
    BC_REQUIRE(query.rig.to_rig(1).is_terminal());
    BC_REQUIRE(query.rig.to_worker(2).is_terminal());
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__empty__not_compacted)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{ true };
    BC_REQUIRE(!query.rig.compact(compacted, 10, test::events_handler));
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
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(to_written(query, 2));
    BC_REQUIRE(!query.rig.compact(compacted, 2, test::events_handler));
    BC_REQUIRE(!compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 2u);
    BC_REQUIRE_EQUAL(store.worker.count(), 2u);
    BC_REQUIRE_EQUAL(store.share.count(), 2u);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__inactive_below_active__active_moved_found_by_key)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    rig_record rig{};
    worker_record worker{};
    share_record credit{};
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(to_written(query, 2));
    BC_REQUIRE(!query.rig.set_share(1, to_share(3)).is_terminal());
    BC_REQUIRE(!query.rig.set_share(2, to_share(4)).is_terminal());
    BC_REQUIRE(query.rig.set_rejected(1));
    BC_REQUIRE(query.rig.set_inactive(0));
    BC_REQUIRE(!query.rig.compact(compacted, 10, test::events_handler));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 1u);
    BC_REQUIRE_EQUAL(store.worker.count(), 1u);
    BC_REQUIRE_EQUAL(store.share.count(), 2u);
    BC_REQUIRE(query.rig.to_rig(1).is_terminal());
    BC_REQUIRE(query.rig.to_worker(1).is_terminal());
    BC_REQUIRE_EQUAL(query.rig.to_rig(2), 0u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(2), 0u);
    BC_REQUIRE_EQUAL(query.rig.get_rig_id(0), 2u);
    BC_REQUIRE(query.rig.is_active_rig(0));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(0), 1u);
    BC_REQUIRE(query.rig.get_rig(rig, 0));
    BC_REQUIRE_EQUAL(rig.connected, 1u);
    BC_REQUIRE(query.rig.get_worker(worker, 0));
    BC_REQUIRE_EQUAL(worker.rid, 2u);
    BC_REQUIRE(query.rig.get_share(credit, 0));
    BC_REQUIRE_EQUAL(credit.wid, 2u);
    BC_REQUIRE_EQUAL(credit.time, 2u);
    BC_REQUIRE(query.rig.get_share(credit, 1));
    BC_REQUIRE_EQUAL(credit.wid, 2u);
    BC_REQUIRE_EQUAL(credit.time, 4u);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__inactive_above_active__rows_dropped)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(to_written(query, 2));
    BC_REQUIRE(query.rig.set_inactive(1));
    BC_REQUIRE(!query.rig.compact(compacted, 10, test::events_handler));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 1u);
    BC_REQUIRE_EQUAL(store.worker.count(), 1u);
    BC_REQUIRE_EQUAL(store.share.count(), 1u);
    BC_REQUIRE_EQUAL(query.rig.to_rig(1), 0u);
    BC_REQUIRE(query.rig.to_rig(2).is_terminal());
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__above_limit__oldest_shares_dropped)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    share_record credit{};
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(to_written(query, 2));
    BC_REQUIRE(!query.rig.set_share(1, to_share(3)).is_terminal());
    BC_REQUIRE(!query.rig.set_share(1, to_share(4)).is_terminal());
    BC_REQUIRE(!query.rig.compact(compacted, 2, test::events_handler));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 2u);
    BC_REQUIRE_EQUAL(store.worker.count(), 2u);
    BC_REQUIRE_EQUAL(store.share.count(), 2u);
    BC_REQUIRE_EQUAL(query.rig.to_rig(2), 1u);
    BC_REQUIRE(query.rig.get_share(credit, 0));
    BC_REQUIRE_EQUAL(credit.time, 3u);
    BC_REQUIRE(query.rig.get_share(credit, 1));
    BC_REQUIRE_EQUAL(credit.time, 4u);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__zero_limit__no_shares_rig_kept)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{};
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(!query.rig.compact(compacted, 0, test::events_handler));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(store.share.count(), 0u);
    BC_REQUIRE(query.rig.is_active_rig(0));
    BC_REQUIRE_EQUAL(query.rig.set_share(1, to_share(5)), 0u);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__rows_held__skipped)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    bool compacted{ true };
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(query.rig.set_inactive(0));
    const auto held = query.rig.hold();
    BC_REQUIRE(!query.rig.compact(compacted, 10, test::events_handler));
    BC_REQUIRE(!compacted);
    BC_REQUIRE_EQUAL(store.rig.count(), 1u);
}

BC_AUTO_TEST_CASE(query_rig_pool__compact__mapped_store__active_moved_found_by_key)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    store<database::mmap> store{ settings };
    query<database::store<database::mmap>> query{ store };
    BC_REQUIRE(!store.create(test::events));

    bool compacted{};
    share_record credit{};
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(to_written(query, 2));
    BC_REQUIRE(query.rig.set_inactive(0));
    BC_REQUIRE(!query.rig.compact(compacted, 10, test::events));
    BC_REQUIRE(compacted);
    BC_REQUIRE_EQUAL(query.rig_records(), 1u);
    BC_REQUIRE_EQUAL(query.worker_records(), 1u);
    BC_REQUIRE_EQUAL(query.share_records(), 1u);
    BC_REQUIRE_EQUAL(query.rig.to_rig(2), 0u);
    BC_REQUIRE(query.rig.get_share(credit, 0));
    BC_REQUIRE_EQUAL(credit.wid, 2u);
    BC_REQUIRE_EQUAL(query.rig.set_share(2, to_share(9)), 1u);
    BC_REQUIRE(!store.close(test::events));
}

BC_AUTO_TEST_CASE(query_rig_pool__reopen__rows_written__updated_in_place)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    store<database::mmap> store{ settings };
    query<database::store<database::mmap>> query{ store };
    BC_REQUIRE(!store.create(test::events));

    share_link other{};
    worker_record worker{};
    BC_REQUIRE(to_written(query, 7));
    BC_REQUIRE(!store.close(test::events));
    BC_REQUIRE(!store.open(test::events));
    BC_REQUIRE(query.rig.set_rejected(0));
    BC_REQUIRE_EQUAL(query.rig.set_share(7, to_share(20)), 1u);
    BC_REQUIRE(query.rig.set_worker(other, 7, 8, to_worker(2), to_share(30)));
    BC_REQUIRE(query.rig.set_inactive(0));
    BC_REQUIRE(!store.close(test::events));
    BC_REQUIRE(!store.open(test::events));
    BC_REQUIRE_EQUAL(query.rig_records(), 1u);
    BC_REQUIRE_EQUAL(query.worker_records(), 2u);
    BC_REQUIRE_EQUAL(query.share_records(), 3u);
    BC_REQUIRE_EQUAL(query.rig.to_rig(7), 0u);
    BC_REQUIRE(query.rig.is_written_rig(0));
    BC_REQUIRE(!query.rig.is_active_rig(0));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(0), 1u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(8), 1u);
    BC_REQUIRE(query.rig.get_worker(worker, 1));
    BC_REQUIRE_EQUAL(worker.rid, 7u);
    BC_REQUIRE_EQUAL(other, 2u);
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

    BC_REQUIRE(to_written(query, 1));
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

    BC_REQUIRE(to_written(query, 1));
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

BC_AUTO_TEST_CASE(query_rig_pool__migrate__4_0_38__tables_emptied_buckets_stored)
{
    settings configuration{ test::database_settings() };
    configuration.path = TEST_DIRECTORY;
    test::map_store instance{ configuration };
    query<database::store<database::mmap>> query{ instance };
    BC_REQUIRE(!instance.create(test::events));
    BC_REQUIRE(to_written(query, 1));
    BC_REQUIRE(!instance.close(test::events));

    database::envelope configured{};
    configured.rig_buckets = 64;
    configured.worker_buckets = 256;
    auto image = test::envelope_4_0_31;
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(envelope::migrate_step(image, configured));
    BC_REQUIRE(test::create(instance.envelope_head_file(), image));

    system::config::version original{};
    BC_REQUIRE(!instance.migrate(original, configured, test::events));
    BC_REQUIRE(original == system::config::version(4, 0, 38, 0));
    BC_REQUIRE(!instance.open(test::events));
    BC_REQUIRE_EQUAL(instance.rig.count(), 0u);
    BC_REQUIRE_EQUAL(instance.worker.count(), 0u);
    BC_REQUIRE_EQUAL(instance.share.count(), 0u);
    BC_REQUIRE(to_written(query, 300));
    BC_REQUIRE_EQUAL(query.rig.to_rig(300), 0u);
    BC_REQUIRE(!instance.close(test::events));

    database::envelope stored{};
    BC_REQUIRE(!instance.read_envelope(stored));
    BC_REQUIRE(stored.schema == envelope::compiled);
    BC_REQUIRE_EQUAL(stored.rig_buckets, 64u);
    BC_REQUIRE_EQUAL(stored.worker_buckets, 256u);
}

BC_AUTO_TEST_SUITE_END()
