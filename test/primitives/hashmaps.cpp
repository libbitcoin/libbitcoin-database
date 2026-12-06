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
#include "../mocks/chunk_storage.hpp"

BC_AUTO_TEST_SUITE(hashmaps_tests)

using namespace system;
using link5 = linkage<5>;
using key1 = data_array<1>;

constexpr auto buckets = 16_size;
constexpr auto head_size = add1(buckets) * link5::size;

// Column zero is the keyed spine, column one an 8 byte satellite record.
constexpr auto spine_size = sizeof(uint32_t);
constexpr auto satellite_size = sizeof(uint64_t);
constexpr auto spine_row = link5::size + array_count<key1> + spine_size;

using table = hashmaps<link5, key1, spine_size, link5::size, satellite_size>;
using body_storages = test::chunk_storages<spine_row, satellite_size>;
static const body_storages::paths body_paths{ "spine", "satellite" };

static_assert(table::width<0> == spine_size);
static_assert(table::width<1> == satellite_size);

class little_record
{
public:
    // record bytes or zero for slab (for template).
    static constexpr size_t size = spine_size;

    // record count or bytes count for slab (for allocate).
    static constexpr link5 count() NOEXCEPT { return 1; }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_little_endian<uint32_t>();
        return source;
    }

    bool to_data(database::finalizer& sink) const NOEXCEPT
    {
        sink.write_little_endian(value);
        return sink;
    }

    uint32_t value{ 0 };
};

class little_satellite
{
public:
    static constexpr size_t size = satellite_size;
    static constexpr link5 count() NOEXCEPT { return 1; }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_little_endian<uint64_t>();
        return source;
    }

    bool to_data(database::flipper& sink) const NOEXCEPT
    {
        sink.write_little_endian(value);
        return sink;
    }

    uint64_t value{ 0 };
};

// construct/create
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(hashmaps__construct__empty__expected)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    const table instance{ head_store, body_store, buckets };
    BC_REQUIRE(body_store.buffer().empty());
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__create__empty__expected)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());
    BC_REQUIRE(instance.verify());
    BC_REQUIRE(instance.enabled());
    BC_REQUIRE_EQUAL(instance.buckets(), buckets);
    BC_REQUIRE_EQUAL(instance.head_size(), head_size);
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE(!instance.get_fault());
}

// allocate
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(hashmaps__allocate__multiple__shared_row_count)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    // One allocation expands all columns to the shared row count.
    BC_REQUIRE_EQUAL(instance.allocate(2), 0u);
    BC_REQUIRE_EQUAL(instance.count(), 2u);
    BC_REQUIRE_EQUAL(instance.body_size(), 2u * (spine_row + satellite_size));
    BC_REQUIRE_EQUAL(instance.allocate(1), 2u);
    BC_REQUIRE_EQUAL(instance.count(), 3u);
    BC_REQUIRE(!instance.get_fault());
}

// reserve
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(hashmaps__reserve__multiple__capacity_raised_count_unchanged)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());
    BC_REQUIRE(instance.reserve(2));
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE_EQUAL(instance.body_size(), 0u);
    BC_REQUIRE_EQUAL(instance.capacity(), 2u * (spine_row + satellite_size));
    BC_REQUIRE_EQUAL(instance.allocate(2), 0u);
    BC_REQUIRE_EQUAL(instance.count(), 2u);
    BC_REQUIRE_EQUAL(instance.capacity(), 2u * (spine_row + satellite_size));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__reserve__terminal__false)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());
    BC_REQUIRE(!instance.reserve(link5::terminal));
    BC_REQUIRE_EQUAL(instance.capacity(), 0u);
}

// spine
// ----------------------------------------------------------------------------

// serialization fails
class record_unwritable
{
public:
    static constexpr size_t size = spine_size;
    static constexpr link5 count() NOEXCEPT { return 1; }
    bool from_data(database::reader&) NOEXCEPT { return false; }
    bool to_data(database::finalizer&) const NOEXCEPT { return false; }
};

class satellite_unwritable
{
public:
    static constexpr size_t size = satellite_size;
    static constexpr link5 count() NOEXCEPT { return 1; }
    bool from_data(database::reader&) NOEXCEPT { return false; }
    bool to_data(database::flipper&) const NOEXCEPT { return false; }
};

BC_AUTO_TEST_CASE(hashmaps__spine_put_link__unwritable__terminal_completed)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key{ 0x41 };
    BC_REQUIRE(instance.put_link(key, record_unwritable{}).is_terminal());
    BC_REQUIRE_EQUAL(body_store.completed(), 1u);
    BC_REQUIRE(!instance.exists(key));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__satellite_put__unwritable__false_completed)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    const auto link = instance.allocate(1);
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE(!instance.put<1>(link, satellite_unwritable{}));
    BC_REQUIRE_EQUAL(body_store.completed(), 1u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__spine_put__multiple__expected)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_first{ 0x41 };
    constexpr key1 key_second{ 0x42 };

    link5 link{};
    BC_REQUIRE(instance.put_link(link, key_first, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE_EQUAL(link, 0u);

    link = instance.put_link(key_second, little_record{ 0x08070605_u32 });
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE_EQUAL(link, 1u);

    BC_REQUIRE(instance.exists(key_first));
    BC_REQUIRE(instance.exists(key_second));
    BC_REQUIRE_EQUAL(instance.first(key_first), 0u);
    BC_REQUIRE_EQUAL(instance.first(key_second), 1u);
    BC_REQUIRE_EQUAL(instance.get_key(0), key_first);
    BC_REQUIRE_EQUAL(instance.get_key(1), key_second);
    BC_REQUIRE_EQUAL(instance.get_key(instance.get_memory(), 0), key_first);
    BC_REQUIRE_EQUAL(instance.get_key(instance.get_memory(), 1), key_second);

    little_record record{};
    BC_REQUIRE(instance.get(0, record));
    BC_REQUIRE_EQUAL(record.value, 0x04030201_u32);
    BC_REQUIRE(instance.find(key_second, record));
    BC_REQUIRE_EQUAL(record.value, 0x08070605_u32);

    // This expectation relies on the fact of no hash table conflict between 0x41 and 0x42.
    const data_chunk expected_spine
    {
        0xff, 0xff, 0xff, 0xff, 0xff,
        0x41,
        0x01, 0x02, 0x03, 0x04,

        0xff, 0xff, 0xff, 0xff, 0xff,
        0x42,
        0x05, 0x06, 0x07, 0x08
    };
    BC_REQUIRE_EQUAL(body_store.buffers_.at(0), expected_spine);

    // Spine put allocates the shared row, backfilling satellite columns.
    const data_chunk expected_satellite(2u * satellite_size, 0x00);
    BC_REQUIRE_EQUAL(body_store.buffers_.at(1), expected_satellite);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__spine_put__duplicate_key__detected)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_twin{ 0x41 };

    // Allocate before ptr acquisition (allocation must not follow accessor).
    BC_REQUIRE_EQUAL(instance.allocate(2), 0u);

    const auto ptr = instance.get_memory();
    bool duplicate{ true };
    BC_REQUIRE(instance.put(duplicate, ptr, 0, key_twin, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(!duplicate);
    BC_REQUIRE(instance.put(duplicate, ptr, 1, key_twin, little_record{ 0x08070605_u32 }));
    BC_REQUIRE(duplicate);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__spine_it__duplicate_key__iterated)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_twin{ 0x41 };
    BC_REQUIRE(instance.put(key_twin, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(instance.put(key_twin, little_record{ 0x08070605_u32 }));

    auto it = instance.it(key_twin);
    BC_REQUIRE(it);
    BC_REQUIRE_EQUAL(*it, 1u);
    BC_REQUIRE(it.advance());
    BC_REQUIRE_EQUAL(*it, 0u);
    BC_REQUIRE(!it.advance());
    it.reset();
    BC_REQUIRE(!instance.get_fault());
}

// satellites
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(hashmaps__satellite_get__terminal__false)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    little_satellite satellite{};
    BC_REQUIRE(!instance.get<1>(link5::terminal, satellite));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__satellite_put__spine_allocated__expected)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    // Spine put allocates the shared row across all columns.
    constexpr key1 key_first{ 0x41 };
    link5 link{};
    BC_REQUIRE(instance.put_link(link, key_first, little_record{ 0x04030201_u32 }));
    BC_REQUIRE_EQUAL(link, 0u);

    // Satellite put writes into the spine-allocated row (guard required).
    {
        const auto guard = instance.get_memory<1>();
        BC_REQUIRE(instance.put<1>(link, little_satellite{ 0x1122334455667788_u64 }));
    }

    little_satellite satellite{};
    BC_REQUIRE(instance.get<1>(link, satellite));
    BC_REQUIRE_EQUAL(satellite.value, 0x1122334455667788_u64);

    const data_chunk expected_satellite
    {
        0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11
    };
    BC_REQUIRE_EQUAL(body_store.buffers_.at(1), expected_satellite);
    BC_REQUIRE(!instance.get_fault());
}

// close/restore
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(hashmaps__close__populated__verifies)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_first{ 0x41 };
    BC_REQUIRE(instance.put(key_first, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(instance.close());
    BC_REQUIRE(instance.verify());
    BC_REQUIRE(instance.restore());
    BC_REQUIRE_EQUAL(instance.count(), 1u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__clear__populated__not_found)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_first{ 0x41 };
    BC_REQUIRE(instance.put(key_first, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(instance.exists(key_first));
    BC_REQUIRE(instance.clear());
    BC_REQUIRE(!instance.exists(key_first));
    BC_REQUIRE_EQUAL(head_store.buffer(), base16_chunk("0000000000ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"));
    BC_REQUIRE_EQUAL(instance.count(), 1u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__drop__populated__empty)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_first{ 0x41 };
    BC_REQUIRE(instance.put(key_first, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(instance.drop());
    BC_REQUIRE(!instance.exists(key_first));
    BC_REQUIRE_EQUAL(head_store.buffer(), base16_chunk("0000000000ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"));
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__truncate__excess__false)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_first{ 0x41 };
    BC_REQUIRE(instance.put(key_first, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(!instance.truncate(2));
    BC_REQUIRE_EQUAL(instance.count(), 1u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__truncate__cleared_moved_down__found_at_row)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_first{ 0x41 };
    constexpr key1 key_second{ 0x42 };
    BC_REQUIRE(instance.put(key_first, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(instance.put(key_second, little_record{ 0x08070605_u32 }));
    BC_REQUIRE(instance.clear());
    BC_REQUIRE(instance.put(link5{ 0 }, key_second, little_record{ 0x08070605_u32 }));
    BC_REQUIRE(instance.truncate(1));

    little_record element{};
    BC_REQUIRE_EQUAL(instance.count(), 1u);
    BC_REQUIRE_EQUAL(instance.first(key_second), 0u);
    BC_REQUIRE(instance.first(key_first).is_terminal());
    BC_REQUIRE(instance.get(0, element));
    BC_REQUIRE_EQUAL(element.value, 0x08070605_u32);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__restage__populated__retained)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_first{ 0x41 };
    BC_REQUIRE(instance.put(key_first, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(!instance.restage(false));
    BC_REQUIRE(!instance.restage(true));
    BC_REQUIRE(instance.exists(key_first));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(hashmaps__backup__trim__zero_count)
{
    test::chunk_storage head_store{ test::terminal_fill };
    body_storages body_store{ body_paths };
    table instance{ head_store, body_store, buckets };
    BC_REQUIRE(instance.create());

    constexpr key1 key_first{ 0x41 };
    BC_REQUIRE(instance.put(key_first, little_record{ 0x04030201_u32 }));

    const auto& buffer = head_store.buffer();
    BC_REQUIRE(instance.backup(true));
    BC_REQUIRE_EQUAL(data_chunk(buffer.begin(), std::next(buffer.begin(), link5::size)), base16_chunk("0000000000"));
    BC_REQUIRE(instance.backup());
    BC_REQUIRE_EQUAL(data_chunk(buffer.begin(), std::next(buffer.begin(), link5::size)), base16_chunk("0100000000"));
    BC_REQUIRE_EQUAL(instance.count(), 1u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_SUITE_END()
