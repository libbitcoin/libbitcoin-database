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

BC_AUTO_TEST_SUITE(nomap_tests)

// There is no internal linkage, but still a primary key domain.
using namespace system;
using link5 = linkage<5>;
struct slab0 { static constexpr size_t size = max_size_t; };
struct record4 { static constexpr size_t size = 4; };
using slab_table = nomap<link5, slab0::size>;
using record_table = nomap<link5, record4::size>;


// get/put
// ----------------------------------------------------------------------------

class little_record
{
public:
    // record bytes or zero for slab (for template).
    static constexpr size_t size = sizeof(uint32_t);

    // record count or bytes count for slab (for allocate).
    static constexpr link5 count() NOEXCEPT { return 1; }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_little_endian<uint32_t>();
        return source;
    }

    bool to_data(database::flipper& sink) const NOEXCEPT
    {
        sink.write_little_endian(value);
        return sink;
    }

    uint32_t value{ 0 };
};

class big_record
{
public:
    static constexpr size_t size = sizeof(uint32_t);
    static constexpr link5 count() NOEXCEPT { return 1; }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_big_endian<uint32_t>();
        return source;
    }

    bool to_data(database::flipper& sink) const NOEXCEPT
    {
        sink.write_big_endian(value);
        return sink;
    }

    uint32_t value{ 0 };
};

BC_AUTO_TEST_CASE(nomap__record_get__terminal__invalid)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    const nomap<link5, little_record::size> instance{ head_store, body_store };

    little_record record{};
    BC_REQUIRE(!instance.get(link5::terminal, record));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_get__empty__invalid)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    const nomap<link5, little_record::size> instance{ head_store, body_store };

    little_record record{};
    BC_REQUIRE(!instance.get(0, record));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_get__populated__valid)
{
    data_chunk head_file{};
    data_chunk body_file{ 0x01, 0x02, 0x03, 0x04 };
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    const nomap<link5, little_record::size> instance{ head_store, body_store };

    little_record record{};
    BC_REQUIRE(instance.get(0, record));
    BC_REQUIRE_EQUAL(record.value, 0x04030201_u32);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_put__get__expected)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, big_record::size> instance{ head_store, body_store };
    BC_REQUIRE(instance.put(big_record{ 0xa1b2c3d4_u32 }));

    big_record record{};
    BC_REQUIRE(instance.get(0, record));
    BC_REQUIRE_EQUAL(record.value, 0xa1b2c3d4_u32);

    const data_chunk expected_file{ 0xa1, 0xb2, 0xc3, 0xd4 };
    BC_REQUIRE_EQUAL(body_file, expected_file);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_reserve__count__capacity_raised_count_unchanged)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, big_record::size> instance{ head_store, body_store };
    BC_REQUIRE(instance.put(big_record{ 0xa1b2c3d4_u32 }));
    BC_REQUIRE(instance.reserve(2));
    BC_REQUIRE_EQUAL(instance.count(), 1u);
    BC_REQUIRE_EQUAL(instance.capacity(), 3u * big_record::size);
    BC_REQUIRE(instance.put(big_record{ 0xa1b2c3d4_u32 }));
    BC_REQUIRE_EQUAL(instance.count(), 2u);
    BC_REQUIRE_EQUAL(instance.capacity(), 3u * big_record::size);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_count__truncate__expected)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, big_record::size> instance{ head_store, body_store };
    BC_REQUIRE(instance.put(big_record{ 0xa1b2c3d4_u32 }));
    BC_REQUIRE(instance.put(big_record{ 0xa1b2c3d4_u32 }));

    const data_chunk expected_file1{ 0xa1, 0xb2, 0xc3, 0xd4, 0xa1, 0xb2, 0xc3, 0xd4 };
    ////const data_chunk expected_file2{ 0xa1, 0xb2, 0xc3, 0xd4 };
    BC_REQUIRE_EQUAL(instance.count(), 2u);
    BC_REQUIRE_EQUAL(instance.capacity(), expected_file1.size());
    BC_REQUIRE_EQUAL(body_file, expected_file1);
    BC_REQUIRE(instance.truncate(1));
    BC_REQUIRE_EQUAL(instance.count(), 1u);
    BC_REQUIRE_EQUAL(instance.capacity(), expected_file1.size());
    BC_REQUIRE_EQUAL(body_file, expected_file1);
    BC_REQUIRE(instance.truncate(0));
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE_EQUAL(instance.capacity(), expected_file1.size());
    BC_REQUIRE_EQUAL(body_file, expected_file1);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_put_link__multiple__expected)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, big_record::size> instance{ head_store, body_store };

    link5 link{};
    BC_REQUIRE(instance.put_link(link, big_record{ 0xa1b2c3d4_u32 }));
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE_EQUAL(link, 0u);

    link = instance.put_link(little_record{ 0xa1b2c3d4_u32 });
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE_EQUAL(link, 1u);
    BC_REQUIRE_EQUAL(body_store.completed(), two * big_record::size);

    big_record record1{};
    BC_REQUIRE(instance.get(0, record1));
    BC_REQUIRE_EQUAL(record1.value, 0xa1b2c3d4_u32);

    little_record record2{};
    BC_REQUIRE(instance.get(1, record2));
    BC_REQUIRE_EQUAL(record2.value, 0xa1b2c3d4_u32);

    const data_chunk expected_file{ 0xa1, 0xb2, 0xc3, 0xd4, 0xd4, 0xc3, 0xb2, 0xa1 };
    BC_REQUIRE_EQUAL(body_file, expected_file);
    BC_REQUIRE(!instance.get_fault());
}

class little_slab
{
public:
    static constexpr size_t size = max_size_t;
    static constexpr link5 count() NOEXCEPT { return sizeof(uint32_t); }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_little_endian<uint32_t>();
        return source;
    }

    bool to_data(database::flipper& sink) const NOEXCEPT
    {
        sink.write_little_endian(value);
        return sink;
    }

    uint32_t value{ 0 };
};

class big_slab
{
public:
    static constexpr size_t size = max_size_t;
    static constexpr link5 count() NOEXCEPT { return sizeof(uint32_t); }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_big_endian<uint32_t>();
        return source;
    }

    bool to_data(database::flipper& sink) const NOEXCEPT
    {
        sink.write_big_endian(value);
        return sink;
    }

    uint32_t value{ 0 };
};

BC_AUTO_TEST_CASE(nomap__slab_put__get__expected)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, big_slab::size> instance{ head_store, body_store };
    BC_REQUIRE(instance.put(big_slab{ 0xa1b2c3d4_u32 }));

    big_slab slab{};
    BC_REQUIRE(instance.get(zero, slab));
    BC_REQUIRE_EQUAL(slab.value, 0xa1b2c3d4_u32);

    const data_chunk expected_file{ 0xa1, 0xb2, 0xc3, 0xd4 };
    BC_REQUIRE_EQUAL(body_file, expected_file);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_count__truncate__expected)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, big_slab::size> instance{ head_store, body_store };
    BC_REQUIRE(instance.put(big_slab{ 0xa1b2c3d4_u32 }));
    BC_REQUIRE(instance.put(big_slab{ 0xa1b2c3d4_u32 }));

    const data_chunk expected_file1{ 0xa1, 0xb2, 0xc3, 0xd4, 0xa1, 0xb2, 0xc3, 0xd4 };
    ////const data_chunk expected_file2{ 0xa1, 0xb2, 0xc3, 0xd4 };
    BC_REQUIRE_EQUAL(instance.count(), 8u);
    BC_REQUIRE_EQUAL(instance.capacity(), expected_file1.size());
    BC_REQUIRE_EQUAL(body_file, expected_file1);
    BC_REQUIRE(instance.truncate(4));
    BC_REQUIRE_EQUAL(instance.count(), 4u);
    BC_REQUIRE_EQUAL(instance.capacity(), expected_file1.size());
    BC_REQUIRE_EQUAL(body_file, expected_file1);
    BC_REQUIRE(instance.truncate(0));
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE_EQUAL(instance.capacity(), expected_file1.size());
    BC_REQUIRE_EQUAL(body_file, expected_file1);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_put_link__multiple__expected)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, big_slab::size> instance{ head_store, body_store };

    link5 link{};
    BC_REQUIRE(instance.put_link(link, big_slab{ 0xa1b2c3d4_u32 }));
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE_EQUAL(link, 0u);

    link = instance.put_link(little_slab{ 0xa1b2c3d4_u32 });
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE_EQUAL(link, big_slab::count());

    big_slab slab1{};
    BC_REQUIRE(instance.get(zero, slab1));
    BC_REQUIRE_EQUAL(slab1.value, 0xa1b2c3d4_u32);

    little_slab slab2{};
    BC_REQUIRE(instance.get(little_slab::count(), slab2));
    BC_REQUIRE_EQUAL(slab2.value, 0xa1b2c3d4_u32);

    const data_chunk expected_file{ 0xa1, 0xb2, 0xc3, 0xd4, 0xd4, 0xc3, 0xb2, 0xa1 };
    BC_REQUIRE_EQUAL(body_file, expected_file);
    BC_REQUIRE(!instance.get_fault());
}

// excess read/write
// ----------------------------------------------------------------------------

// advertises 32 but reads/writes 64
class record_excess
{
public:
    static constexpr size_t size = sizeof(uint32_t);
    static constexpr link5 count() NOEXCEPT { return 1; }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_big_endian<uint64_t>();
        return source;
    }

    bool to_data(database::flipper& sink) const NOEXCEPT
    {
        sink.write_big_endian(value);
        return sink;
    }

    uint64_t value{ 0 };
};

BC_AUTO_TEST_CASE(nomap__record_get__excess__false)
{
    data_chunk head_file{};
    data_chunk body_file{ 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 };
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    const nomap<link5, record_excess::size> instance{ head_store, body_store };

    BC_DEBUG_ONLY(record_excess record{};)
    BC_DEBUG_ONLY(BC_REQUIRE(!instance.get(zero, record));)
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_put_link__excess__false)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, record_excess::size> instance{ head_store, body_store };
    BC_REQUIRE(instance.put_link(record_excess{ 0xa1b2c3d4_u32 }).is_terminal());
    BC_REQUIRE(!instance.get_fault());
}

// serialization fails
class record_unwritable
{
public:
    static constexpr size_t size = sizeof(uint32_t);
    static constexpr link5 count() NOEXCEPT { return 1; }
    bool from_data(database::reader&) NOEXCEPT { return false; }
    bool to_data(database::flipper&) const NOEXCEPT { return false; }
};

BC_AUTO_TEST_CASE(nomap__record_put_link__unwritable__terminal_completed)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file };
    test::chunk_storage body_store{ body_file };
    nomap<link5, record_unwritable::size> instance{ head_store, body_store };
    BC_REQUIRE(instance.put_link(record_unwritable{}).is_terminal());
    BC_REQUIRE_EQUAL(body_store.completed(), record_unwritable::size);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_put__unwritable_at_link__false_completed)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file };
    test::chunk_storage body_store{ body_file };
    nomap<link5, record_unwritable::size> instance{ head_store, body_store };
    const auto link = instance.allocate(1);
    BC_REQUIRE(!link.is_terminal());
    BC_REQUIRE(!instance.put(link, record_unwritable{}));
    BC_REQUIRE_EQUAL(body_store.completed(), record_unwritable::size);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_put__terminal__false_uncompleted)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file };
    test::chunk_storage body_store{ body_file };
    nomap<link5, record_unwritable::size> instance{ head_store, body_store };
    BC_REQUIRE(!instance.put(link5::terminal, record_unwritable{}));
    BC_REQUIRE_EQUAL(body_store.completed(), 0u);
    BC_REQUIRE(!instance.get_fault());
}

// advertises 32 but reads/writes 64
class slab_excess
{
public:
    static constexpr size_t size = max_size_t;
    static constexpr link5 count() NOEXCEPT { return sizeof(uint32_t); }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_big_endian<uint64_t>();
        return source;
    }

    bool to_data(database::flipper& sink) const NOEXCEPT
    {
        sink.write_big_endian(value);
        return sink;
    }

    uint64_t value{ 0 };
};

BC_AUTO_TEST_CASE(nomap__slab_get__excess__true)
{
    data_chunk head_file{};
    data_chunk body_file{ 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 };
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    const nomap<link5, slab_excess::size> instance{ head_store, body_store };

    // Excess read allowed to eof here (reader has only knowledge of size).
    slab_excess record{};
    BC_REQUIRE(instance.get(zero, record));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_put_link__excess__false)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    nomap<link5, slab_excess::size> instance{ head_store, body_store };
    BC_REQUIRE(instance.put_link(slab_excess{ 0xa1b2c3d4_u32 }).is_terminal());
    BC_REQUIRE(!instance.get_fault());
}

// advertises 32 but reads 65 (file is 64)/writes 64
class file_excess
{
public:
    static constexpr size_t size = max_size_t;
    static constexpr link5 count() NOEXCEPT { return sizeof(uint32_t); }

    bool from_data(database::reader& source) NOEXCEPT
    {
        value = source.read_big_endian<uint64_t>();
        source.read_byte();
        return source;
    }

    bool to_data(database::flipper& sink) const NOEXCEPT
    {
        sink.write_big_endian(value);
        return sink;
    }

    uint64_t value{ 0 };
};

BC_AUTO_TEST_CASE(nomap__slab_get__file_excess__false)
{
    data_chunk head_file{};
    data_chunk body_file{ 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 };
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    const nomap<link5, file_excess::size> instance{ head_store, body_store };

    // Excess read disallowed to here (past eof).
    file_excess record{};
    BC_REQUIRE(!instance.get<file_excess>(zero, record));
    BC_REQUIRE(!instance.get_fault());
}

// record create/close/backup/restore/verify
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(nomap__record_verify__empty_files__expected)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(!instance.verify());
    BC_REQUIRE(instance.create());
    BC_REQUIRE(instance.verify());
    BC_REQUIRE_EQUAL(head_file.size(), link5::size);
    BC_REQUIRE(body_file.empty());
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_create__non_empty_head_file__failure)
{
    data_chunk head_file{ 0x42 };
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(!instance.verify());
    BC_REQUIRE(!instance.create());
    BC_REQUIRE_EQUAL(head_file.size(), one);
    BC_REQUIRE(body_file.empty());
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_create__non_empty_body_file__body_zeroed)
{
    data_chunk head_file{};
    data_chunk body_file{ 0x42 };
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(!instance.verify());
    BC_REQUIRE(instance.create());
    BC_REQUIRE(instance.verify());
    BC_REQUIRE_EQUAL(head_file.size(), link5::size);
    BC_REQUIRE_EQUAL(instance.body_size(), 0u);
    BC_REQUIRE_EQUAL(instance.capacity(), 1u);
    BC_REQUIRE_EQUAL(body_file.size(), 1u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_body_count__create__zero)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(instance.create());
    BC_REQUIRE_EQUAL(head_file, base16_chunk("0000000000"));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_body_count__empty_close__zero)
{
    auto head_file = base16_chunk("1234567890");
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(instance.close());
    BC_REQUIRE_EQUAL(head_file, base16_chunk("0000000000"));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_body_count__two_close__two)
{
    auto head = base16_chunk("0200000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(instance.close());
    BC_REQUIRE_EQUAL(head_store.buffer(), base16_chunk("0200000000"));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_body_count__two_backup__two)
{
    auto head = base16_chunk("0200000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(instance.backup());
    BC_REQUIRE_EQUAL(head_store.buffer(), base16_chunk("0200000000"));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_body_count__two_backup_trim__zero)
{
    auto head = base16_chunk("0200000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(instance.backup(true));
    BC_REQUIRE_EQUAL(head_store.buffer(), base16_chunk("0000000000"));
    BC_REQUIRE_EQUAL(instance.count(), 2u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_body_count__empty_restore__truncates)
{
    auto head = base16_chunk("0100000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(instance.restore());
    BC_REQUIRE_EQUAL(instance.body_size(), 4u);
    BC_REQUIRE_EQUAL(instance.capacity(), 8u);
    BC_REQUIRE_EQUAL(body_store.buffer().size(), 8u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_body_count__non_empty_restore__truncates)
{
    auto head = base16_chunk("0100000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(instance.restore());
    BC_REQUIRE_EQUAL(instance.body_size(), 4u);
    BC_REQUIRE_EQUAL(instance.capacity(), 8u);
    BC_REQUIRE(!instance.get_fault());
}

// slab create/close/backup/restore/verify
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(nomap__slab_verify__empty_files__expected)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(!instance.verify());
    BC_REQUIRE(instance.create());
    BC_REQUIRE(instance.verify());
    BC_REQUIRE_EQUAL(head_file.size(), link5::size);
    BC_REQUIRE(body_file.empty());
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_create__non_empty_head_file__failure)
{
    data_chunk head_file{ 0x42 };
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(!instance.verify());
    BC_REQUIRE(!instance.create());
    BC_REQUIRE_EQUAL(head_file.size(), one);
    BC_REQUIRE(body_file.empty());
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_create__non_empty_body_file__body_zeroed)
{
    data_chunk head_file{};
    data_chunk body_file{ 0x42 };
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(!instance.verify());
    BC_REQUIRE(instance.create());
    BC_REQUIRE(instance.verify());
    BC_REQUIRE_EQUAL(head_file.size(), link5::size);
    BC_REQUIRE_EQUAL(instance.body_size(), 0u);
    BC_REQUIRE_EQUAL(instance.capacity(), 1u);
    BC_REQUIRE_EQUAL(body_file.size(), 1u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_body_count__create__zero)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(instance.create());
    BC_REQUIRE_EQUAL(head_file, base16_chunk("0000000000"));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_body_count__empty_close__zero)
{
    auto head_file = base16_chunk("1234567890");
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(instance.close());
    BC_REQUIRE_EQUAL(head_file, base16_chunk("0000000000"));
}

BC_AUTO_TEST_CASE(nomap__slab_body_count__two_close__two)
{
    auto head = base16_chunk("0200000000");
    auto body = base16_chunk("1234");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(instance.close());
    BC_REQUIRE_EQUAL(head, base16_chunk("0200000000"));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_body_count__two_backup__two)
{
    auto head = base16_chunk("0200000000");
    auto body = base16_chunk("1234");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(instance.backup());
    BC_REQUIRE_EQUAL(head, base16_chunk("0200000000"));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_body_count__empty_restore__truncates)
{
    auto head = base16_chunk("0000000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(instance.restore());
    BC_REQUIRE_EQUAL(instance.body_size(), 0u);
    BC_REQUIRE_EQUAL(instance.capacity(), 8u);
    BC_REQUIRE_EQUAL(body_store.buffer().size(), 8u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_body_count__non_empty_restore__truncates)
{
    auto head = base16_chunk("0300000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    slab_table instance{ head_store, body_store };
    BC_REQUIRE(instance.restore());
    BC_REQUIRE_EQUAL(instance.body_size(), 3u);
    BC_REQUIRE_EQUAL(instance.capacity(), 8u);
    BC_REQUIRE(!instance.get_fault());
}

// drop (truncate body to zero and sync head count)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(nomap__record_drop__populated__empties_body_and_head)
{
    auto head = base16_chunk("0200000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    record_table instance{ head_store, body_store };

    // Two records present, head reflects two.
    BC_REQUIRE_EQUAL(instance.count(), 2u);

    // Drop empties the body count and writes zero to the head.
    BC_REQUIRE(instance.drop());
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE_EQUAL(head_store.buffer(), base16_chunk("0000000000"));

    // Capacity is retained (truncate does not reclaim allocation).
    BC_REQUIRE_EQUAL(instance.capacity(), 8u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_drop__empty__remains_empty)
{
    data_chunk head_file{};
    data_chunk body_file{};
    test::chunk_storage head_store{ head_file, test::terminal_fill };
    test::chunk_storage body_store{ body_file };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(instance.create());

    BC_REQUIRE(instance.drop());
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE_EQUAL(head_store.buffer(), base16_chunk("0000000000"));
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__record_drop__then_restore__stays_empty)
{
    auto head = base16_chunk("0200000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    record_table instance{ head_store, body_store };

    // Drop writes zero count to head; restore reads head (zero) and truncates
    // body to match, so post-drop restore keeps table empty.
    BC_REQUIRE(instance.drop());
    BC_REQUIRE(instance.restore());
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE_EQUAL(instance.body_size(), 0u);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_drop__populated__empties_body_and_head)
{
    auto head = base16_chunk("0800000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    slab_table instance{ head_store, body_store };

    // Eight bytes present (slab count is byte count), head reflects eight.
    BC_REQUIRE_EQUAL(instance.count(), 8u);

    BC_REQUIRE(instance.drop());
    BC_REQUIRE_EQUAL(instance.count(), 0u);
    BC_REQUIRE_EQUAL(head_store.buffer(), base16_chunk("0000000000"));
    BC_REQUIRE_EQUAL(instance.capacity(), 8u);
    BC_REQUIRE(!instance.get_fault());
}

// restage
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(nomap__record_restage__populated__retained)
{
    auto head = base16_chunk("0200000000");
    auto body = base16_chunk("1234567812345678");
    test::chunk_storage head_store{ head, test::terminal_fill };
    test::chunk_storage body_store{ body };
    record_table instance{ head_store, body_store };
    BC_REQUIRE(!instance.restage(false));
    BC_REQUIRE(!instance.restage(true));
    BC_REQUIRE_EQUAL(instance.count(), 2u);
    BC_REQUIRE(!instance.get_fault());
}

// allocate/put (batch)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(nomap__record_allocate_put__batch__expected)
{
    test::chunk_storage head_store{ test::terminal_fill };
    test::chunk_storage body_store{};
    record_table instance{ head_store, body_store };

    // Allocate before ptr acquisition (allocation must not follow accessor).
    BC_REQUIRE_EQUAL(instance.allocate(2), 0u);
    BC_REQUIRE_EQUAL(instance.count(), 2u);

    const auto ptr = instance.get_memory();
    BC_REQUIRE(instance.put(ptr, 0, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(instance.put(ptr, 1, big_record{ 0x04030201_u32 }));
    BC_REQUIRE(!instance.put(ptr, 2, little_record{ 0x04030201_u32 }));
    BC_REQUIRE(!instance.put(ptr, link5::terminal, little_record{}));

    little_record record1{};
    BC_REQUIRE(instance.get(0, record1));
    BC_REQUIRE_EQUAL(record1.value, 0x04030201_u32);

    big_record record2{};
    BC_REQUIRE(instance.get(1, record2));
    BC_REQUIRE_EQUAL(record2.value, 0x04030201_u32);

    const auto expected_file = base16_chunk("0102030404030201");
    BC_REQUIRE_EQUAL(body_store.buffer(), expected_file);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_CASE(nomap__slab_allocate_put__batch__expected)
{
    test::chunk_storage head_store{ test::terminal_fill };
    test::chunk_storage body_store{};
    slab_table instance{ head_store, body_store };

    // Slab allocation is byte count.
    BC_REQUIRE_EQUAL(instance.allocate(8), 0u);
    BC_REQUIRE_EQUAL(instance.count(), 8u);

    const auto ptr = instance.get_memory();
    BC_REQUIRE(instance.put(ptr, 0, little_slab{ 0x04030201_u32 }));
    BC_REQUIRE(instance.put(ptr, 4, big_slab{ 0x04030201_u32 }));

    little_slab slab1{};
    BC_REQUIRE(instance.get(0, slab1));
    BC_REQUIRE_EQUAL(slab1.value, 0x04030201_u32);

    big_slab slab2{};
    BC_REQUIRE(instance.get(4, slab2));
    BC_REQUIRE_EQUAL(slab2.value, 0x04030201_u32);

    const auto expected_file = base16_chunk("0102030404030201");
    BC_REQUIRE_EQUAL(body_store.buffer(), expected_file);
    BC_REQUIRE(!instance.get_fault());
}

BC_AUTO_TEST_SUITE_END()
