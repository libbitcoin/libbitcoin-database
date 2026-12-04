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
    out.service_ = table::rig::service::stratum_v2;
    out.transport_ = table::rig::transport::noise;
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

// set_rig

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__append__active_without_workers)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto link = query.rig.set_rig(to_rig(42));
    BC_REQUIRE_EQUAL(link, 0u);
    BC_REQUIRE_EQUAL(query.rig_records(), 1u);
    BC_REQUIRE(query.rig.is_active_rig(link));
    BC_REQUIRE(query.rig.to_worker(link).is_terminal());
    BC_REQUIRE(query.rig.to_workers(link).empty());
    BC_REQUIRE_EQUAL(query.rig.get_rejected(link), 0u);

    rig_record out{};
    BC_REQUIRE(query.rig.get_rig(out, link));
    BC_REQUIRE(out.active);
    BC_REQUIRE_EQUAL(out.worker_fk, no_worker);
    BC_REQUIRE_EQUAL(out.port, 42u);
    BC_REQUIRE(out.service_ == table::rig::service::stratum_v2);
    BC_REQUIRE(out.transport_ == table::rig::transport::noise);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__active_and_worker_given__overridden)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    auto rig = to_rig(42);
    rig.worker_fk = 7;
    const auto link = query.rig.set_rig(rig);
    BC_REQUIRE(query.rig.is_active_rig(link));
    BC_REQUIRE(query.rig.to_worker(link).is_terminal());
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__two__sequential_links)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE_EQUAL(query.rig.set_rig(to_rig(1)), 0u);
    BC_REQUIRE_EQUAL(query.rig.set_rig(to_rig(2)), 1u);
    BC_REQUIRE_EQUAL(query.rig_records(), 2u);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__reuse__rewritten_active_without_workers)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto link = query.rig.set_rig(to_rig(1));
    BC_REQUIRE(!query.rig.set_worker(link, to_worker(1)).is_terminal());
    BC_REQUIRE(query.rig.set_rejected(link));
    BC_REQUIRE(query.rig.set_inactive(link));
    BC_REQUIRE(query.rig.set_rig(link, to_rig(2)));
    BC_REQUIRE_EQUAL(query.rig_records(), 1u);
    BC_REQUIRE(query.rig.is_active_rig(link));
    BC_REQUIRE(query.rig.to_worker(link).is_terminal());
    BC_REQUIRE_EQUAL(query.rig.get_rejected(link), 0u);

    rig_record out{};
    BC_REQUIRE(query.rig.get_rig(out, link));
    BC_REQUIRE_EQUAL(out.port, 2u);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_rig__reuse_unallocated__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(!query.rig.set_rig(0, to_rig(1)));
    BC_REQUIRE_EQUAL(query.rig_records(), 0u);
}

// get_rig

BC_AUTO_TEST_CASE(query_rig_pool__get_rig__unallocated__false_inactive_no_cells)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    rig_record out{};
    BC_REQUIRE(!query.rig.get_rig(out, 0));
    BC_REQUIRE(!query.rig.get_rig(out, {}));
    BC_REQUIRE(!query.rig.is_active_rig(0));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(0), 0u);
    BC_REQUIRE(query.rig.to_worker(0).is_terminal());
    BC_REQUIRE(query.rig.to_workers(0).empty());
}

// set_rejected

BC_AUTO_TEST_CASE(query_rig_pool__set_rejected__twice__two)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto link = query.rig.set_rig(to_rig(1));
    BC_REQUIRE(query.rig.set_rejected(link));
    BC_REQUIRE(query.rig.set_rejected(link));
    BC_REQUIRE_EQUAL(query.rig.get_rejected(link), 2u);

    rig_record out{};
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

BC_AUTO_TEST_CASE(query_rig_pool__set_inactive__active__inactive)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto link = query.rig.set_rig(to_rig(1));
    BC_REQUIRE(query.rig.set_inactive(link));
    BC_REQUIRE(!query.rig.is_active_rig(link));

    rig_record out{};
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

BC_AUTO_TEST_CASE(query_rig_pool__to_active_rigs__mixed__active_from_first)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE_EQUAL(query.rig.set_rig(to_rig(1)), 0u);
    BC_REQUIRE_EQUAL(query.rig.set_rig(to_rig(2)), 1u);
    BC_REQUIRE_EQUAL(query.rig.set_rig(to_rig(3)), 2u);
    BC_REQUIRE_EQUAL(query.rig.set_rig(to_rig(4)), 3u);
    BC_REQUIRE(query.rig.set_inactive(2));

    const rig_links all{ 0, 1, 3 };
    const rig_links from_one{ 1, 3 };
    const rig_links from_two{ 3 };
    BC_REQUIRE(query.rig.to_active_rigs(0) == all);
    BC_REQUIRE(query.rig.to_active_rigs(1) == from_one);
    BC_REQUIRE(query.rig.to_active_rigs(2) == from_two);
    BC_REQUIRE(query.rig.to_active_rigs(4).empty());
}

// set_worker

BC_AUTO_TEST_CASE(query_rig_pool__set_worker__two__newest_first)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    BC_REQUIRE_EQUAL(query.rig.set_rig(to_rig(1)), 0u);
    const auto rig = query.rig.set_rig(to_rig(2));
    const auto first = query.rig.set_worker(rig, to_worker(1));
    const auto second = query.rig.set_worker(rig, to_worker(2));
    BC_REQUIRE_EQUAL(first, 0u);
    BC_REQUIRE_EQUAL(second, 1u);
    BC_REQUIRE_EQUAL(query.worker_records(), 2u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(rig), second);
    BC_REQUIRE(query.rig.to_worker(0).is_terminal());

    const worker_links expected{ 1, 0 };
    BC_REQUIRE(query.rig.to_workers(rig) == expected);

    worker_record out{};
    BC_REQUIRE(query.rig.get_worker(out, second));
    BC_REQUIRE_EQUAL(out.worker_fk, first.value);
    BC_REQUIRE_EQUAL(out.rig_fk, rig.value);
    BC_REQUIRE_EQUAL(out.share_fk, no_share);
    BC_REQUIRE_EQUAL(out.name.front(), 2u);
    BC_REQUIRE(out.kind == table::worker::address_kind::p2wpkh);
    BC_REQUIRE(query.rig.get_worker(out, first));
    BC_REQUIRE_EQUAL(out.worker_fk, no_worker);
    BC_REQUIRE(query.rig.to_share(first).is_terminal());
}

BC_AUTO_TEST_CASE(query_rig_pool__set_worker__unallocated_rig__terminal)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));
    BC_REQUIRE(query.rig.set_worker(0, to_worker(1)).is_terminal());
}

BC_AUTO_TEST_CASE(query_rig_pool__set_worker__reuse__newest_of_rig)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto idle = query.rig.set_rig(to_rig(1));
    const auto reused = query.rig.set_worker(idle, to_worker(1));
    const auto rig = query.rig.set_rig(to_rig(2));
    const auto first = query.rig.set_worker(rig, to_worker(2));
    BC_REQUIRE(query.rig.set_worker(reused, rig, to_worker(3)));
    BC_REQUIRE_EQUAL(query.worker_records(), 2u);
    BC_REQUIRE_EQUAL(query.rig.to_worker(rig), reused);

    worker_record out{};
    BC_REQUIRE(query.rig.get_worker(out, reused));
    BC_REQUIRE_EQUAL(out.worker_fk, first.value);
    BC_REQUIRE_EQUAL(out.rig_fk, rig.value);
    BC_REQUIRE_EQUAL(out.name.front(), 3u);
}

BC_AUTO_TEST_CASE(query_rig_pool__set_worker__reuse_unallocated__false)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto rig = query.rig.set_rig(to_rig(1));
    BC_REQUIRE(!query.rig.set_worker(0, rig, to_worker(1)));
    BC_REQUIRE(!query.rig.set_worker(0, 1, to_worker(1)));
    BC_REQUIRE(query.rig.to_worker(rig).is_terminal());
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

BC_AUTO_TEST_CASE(query_rig_pool__set_share__three__newest_first_to_limit)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    test::chunk_store store{ settings };
    test::query_accessor query{ store };
    BC_REQUIRE(!store.create(test::events_handler));

    const auto rig = query.rig.set_rig(to_rig(1));
    const auto idle = query.rig.set_worker(rig, to_worker(1));
    const auto worker = query.rig.set_worker(rig, to_worker(2));
    BC_REQUIRE_EQUAL(query.rig.set_share(worker, to_share(10)), 0u);
    BC_REQUIRE_EQUAL(query.rig.set_share(worker, to_share(20)), 1u);
    BC_REQUIRE_EQUAL(query.rig.set_share(worker, to_share(30)), 2u);
    BC_REQUIRE_EQUAL(query.share_records(), 3u);
    BC_REQUIRE_EQUAL(query.rig.to_share(worker), 2u);
    BC_REQUIRE(query.rig.to_share(idle).is_terminal());

    const share_links all{ 2, 1, 0 };
    const share_links two{ 2, 1 };
    BC_REQUIRE(query.rig.to_shares(worker) == all);
    BC_REQUIRE(query.rig.to_shares(worker, 2) == two);
    BC_REQUIRE(query.rig.to_shares(worker, 0).empty());
    BC_REQUIRE(query.rig.to_shares(idle).empty());

    share_record out{};
    BC_REQUIRE(query.rig.get_share(out, 2));
    BC_REQUIRE_EQUAL(out.share_fk, 1u);
    BC_REQUIRE_EQUAL(out.worker_fk, worker.value);
    BC_REQUIRE_EQUAL(out.time, 30u);
    BC_REQUIRE_EQUAL(out.target, 0x1d00ffffu);
    BC_REQUIRE(query.rig.get_share(out, 0));
    BC_REQUIRE_EQUAL(out.share_fk, no_share);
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

BC_AUTO_TEST_CASE(query_rig_pool__reopen__rows_written__rewritable)
{
    settings settings{ test::database_settings() };
    settings.path = TEST_DIRECTORY;
    store<database::mmap> store{ settings };
    query<database::store<database::mmap>> query{ store };
    BC_REQUIRE(!store.create(test::events));

    const auto rig = query.rig.set_rig(to_rig(1));
    const auto worker = query.rig.set_worker(rig, to_worker(1));
    BC_REQUIRE_EQUAL(query.rig.set_share(worker, to_share(10)), 0u);
    BC_REQUIRE(!store.close(test::events));
    BC_REQUIRE(!store.open(test::events));
    BC_REQUIRE_EQUAL(query.rig_records(), 1u);
    BC_REQUIRE_EQUAL(query.worker_records(), 1u);
    BC_REQUIRE_EQUAL(query.share_records(), 1u);
    BC_REQUIRE(query.rig.is_active_rig(rig));
    BC_REQUIRE_EQUAL(query.rig.to_worker(rig), worker);
    BC_REQUIRE_EQUAL(query.rig.to_share(worker), 0u);

    // Settled rig and worker rows are updated in place.
    BC_REQUIRE(query.rig.set_rejected(rig));
    BC_REQUIRE_EQUAL(query.rig.set_share(worker, to_share(20)), 1u);
    BC_REQUIRE_EQUAL(query.rig.set_worker(rig, to_worker(2)), 1u);
    BC_REQUIRE(query.rig.set_inactive(rig));
    BC_REQUIRE(query.rig.set_rig(rig, to_rig(2)));
    BC_REQUIRE(!store.close(test::events));
    BC_REQUIRE(!store.open(test::events));
    BC_REQUIRE(query.rig.is_active_rig(rig));
    BC_REQUIRE(query.rig.to_worker(rig).is_terminal());
    BC_REQUIRE_EQUAL(query.rig.to_share(worker), 1u);

    rig_record out{};
    BC_REQUIRE(query.rig.get_rig(out, rig));
    BC_REQUIRE_EQUAL(out.port, 2u);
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

    const auto rig = query.rig.set_rig(to_rig(1));
    const auto worker = query.rig.set_worker(rig, to_worker(1));
    BC_REQUIRE_EQUAL(query.rig.set_share(worker, to_share(10)), 0u);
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

BC_AUTO_TEST_SUITE_END()
