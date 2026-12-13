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
#ifndef LIBBITCOIN_DATABASE_TABLES_ARCHIVES_TRANSACTION_HPP
#define LIBBITCOIN_DATABASE_TABLES_ARCHIVES_TRANSACTION_HPP

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/memory/memory.hpp>
#include <bitcoin/database/primitives/primitives.hpp>
#include <bitcoin/database/tables/schema.hpp>

namespace libbitcoin {
namespace database {
namespace table {

/// Transaction is a canonical record hash table.
struct transaction
  : public hash_map<schema::transaction>
{
    using ins = schema::ins::link;
    using outs = schema::outs::link;
    using out = schema::output::link;
    using ix = linkage<schema::index>;
    using bytes = linkage<schema::size, sub1(to_bits(schema::size))>;
    using hash_map<schema::transaction>::hashmap;
    static constexpr auto offset = bytes::bits;
    static_assert(offset < to_bits(bytes::size));

    /// From header->prevouts cache.
    struct in_point
    {
        link tx{};
        bool coinbase{};
        uint32_t sequence{};
    };
    using in_points = std::vector<in_point>;

    static constexpr size_t skip_to_locktime =
        bytes::size +
        bytes::size;

    static constexpr size_t skip_to_version =
        skip_to_locktime +
        sizeof(uint32_t);

    static constexpr size_t skip_to_ins =
        skip_to_version +
        sizeof(uint32_t);

    static constexpr size_t skip_to_outs =
        skip_to_ins +
        ix::size;

    static constexpr bytes::integer merge(bool is_coinbase,
        bytes::integer light) NOEXCEPT
    {
        BC_ASSERT_MSG(!system::get_right(light, offset), "overflow");
        return system::set_right(light, offset, is_coinbase);
    }

    static constexpr bool is_coinbase(bytes::integer merged) NOEXCEPT
    {
        return system::get_right(merged, offset);
    }

    static constexpr bytes::integer to_light(bytes::integer merged) NOEXCEPT
    {
        return system::set_right(merged, offset, false);
    }

    static constexpr bool is_pruned(bytes::integer merged) NOEXCEPT
    {
        return system::get_right(merged, offset);
    }

    static constexpr bytes::integer to_heavy(bytes::integer merged) NOEXCEPT
    {
        return system::set_right(merged, offset, false);
    }

    struct record
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            const auto merged = source.read_little_endian<bytes::integer, bytes::size>();
            const auto merged_heavy = source.read_little_endian<bytes::integer, bytes::size>();
            coinbase   = is_coinbase(merged);
            light      = to_light(merged);
            pruned     = is_pruned(merged_heavy);
            heavy      = to_heavy(merged_heavy);
            locktime   = source.read_little_endian<uint32_t>();
            version    = source.read_little_endian<uint32_t>();
            ins_count  = source.read_little_endian<ix::integer, ix::size>();
            outs_count = source.read_little_endian<ix::integer, ix::size>();
            point_fk   = source.read_little_endian<ins::integer, ins::size>();
            outs_fk    = source.read_little_endian<outs::integer, outs::size>();
            BC_ASSERT(!source || source.get_read_position() == minrow);
            return source;
        }

        inline bool to_data(finalizer& sink) const NOEXCEPT
        {
            sink.write_little_endian<bytes::integer, bytes::size>(merge(coinbase, light));
            sink.write_little_endian<bytes::integer, bytes::size>(merge(pruned, heavy));
            sink.write_little_endian<uint32_t>(locktime);
            sink.write_little_endian<uint32_t>(version);
            sink.write_little_endian<ix::integer, ix::size>(ins_count);
            sink.write_little_endian<ix::integer, ix::size>(outs_count);
            sink.write_little_endian<ins::integer, ins::size>(point_fk);
            sink.write_little_endian<outs::integer, outs::size>(outs_fk);
            BC_ASSERT(!sink || sink.get_write_position() == minrow);
            return sink;
        }

        inline bool operator==(const record&) const NOEXCEPT = default;

        bool coinbase{};
        bytes::integer light{};
        bytes::integer heavy{};
        uint32_t locktime{};
        uint32_t version{};
        ix::integer ins_count{};
        ix::integer outs_count{};
        ins::integer point_fk{};
        outs::integer outs_fk{};
        bool pruned{};
    };

    struct only
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            const auto merged = source.read_little_endian<bytes::integer, bytes::size>();
            const auto merged_heavy = source.read_little_endian<bytes::integer, bytes::size>();
            light      = to_light(merged);
            pruned     = is_pruned(merged_heavy);
            heavy      = to_heavy(merged_heavy);
            locktime   = source.read_little_endian<uint32_t>();
            version    = source.read_little_endian<uint32_t>();
            ins_count  = source.read_little_endian<ix::integer, ix::size>();
            outs_count = source.read_little_endian<ix::integer, ix::size>();
            point_fk   = source.read_little_endian<ins::integer, ins::size>();
            outs_fk    = source.read_little_endian<outs::integer, outs::size>();
            BC_ASSERT(!source || source.get_read_position() == minrow);
            return source;
        }

        bytes::integer light{};
        bytes::integer heavy{};
        uint32_t locktime{};
        uint32_t version{};
        ix::integer ins_count{};
        ix::integer outs_count{};
        ins::integer point_fk{};
        outs::integer outs_fk{};
        bool pruned{};
    };

    struct put_ref
      : public schema::transaction
    {
        inline bool to_data(finalizer& sink) const NOEXCEPT
        {
            using namespace system;
            const auto coinbase = tx.is_coinbase();
            const auto light_ = tx.serialized_size(false);
            const auto heavy_ = tx.serialized_size(true);
            const auto light = possible_narrow_cast<bytes::integer>(light_);
            const auto heavy = possible_narrow_cast<bytes::integer>(heavy_);
            sink.write_little_endian<bytes::integer, bytes::size>(merge(coinbase, light));
            sink.write_little_endian<bytes::integer, bytes::size>(merge(pruned, heavy));
            sink.write_little_endian<uint32_t>(tx.locktime());
            sink.write_little_endian<uint32_t>(tx.version());
            sink.write_little_endian<ix::integer, ix::size>(ins_count);
            sink.write_little_endian<ix::integer, ix::size>(outs_count);
            sink.write_little_endian<ins::integer, ins::size>(point_fk);
            sink.write_little_endian<outs::integer, outs::size>(outs_fk);
            BC_ASSERT(!sink || sink.get_write_position() == minrow);
            return sink;
        }

        const system::chain::transaction& tx{};
        ix::integer ins_count{};
        ix::integer outs_count{};
        ins::integer point_fk{};
        outs::integer outs_fk{};
        bool pruned{};
    };

    struct put_view
      : public schema::transaction
    {
        inline bool to_data(finalizer& sink) const NOEXCEPT
        {
            using namespace system;

            const auto coinbase = tx.is_coinbase();
            const auto light_ = tx.serialized_size(false);
            const auto heavy_ = tx.serialized_size(true);
            const auto light = possible_narrow_cast<bytes::integer>(light_);
            const auto heavy = possible_narrow_cast<bytes::integer>(heavy_);
            sink.write_little_endian<bytes::integer, bytes::size>(merge(coinbase, light));
            sink.write_little_endian<bytes::integer, bytes::size>(merge(pruned, heavy));
            sink.write_little_endian<uint32_t>(tx.locktime());
            sink.write_little_endian<uint32_t>(tx.version());
            sink.write_little_endian<ix::integer, ix::size>(ins_count);
            sink.write_little_endian<ix::integer, ix::size>(outs_count);
            sink.write_little_endian<ins::integer, ins::size>(point_fk);
            sink.write_little_endian<outs::integer, outs::size>(outs_fk);
            BC_ASSERT(!sink || sink.get_write_position() == minrow);
            return sink;
        }

        const system::chain::view::transaction& tx;
        ix::integer ins_count{};
        ix::integer outs_count{};
        ins::integer point_fk{};
        outs::integer outs_fk{};
        bool pruned{};
    };

    struct only_with_sk
      : public only
    {
        BC_PUSH_WARNING(NO_METHOD_HIDING)
        inline bool from_data(reader& source) NOEXCEPT
        BC_POP_WARNING()
        {
            source.rewind_bytes(sk);
            key = source.read_hash();
            return only::from_data(source);
        }

        key key{};
    };

    struct get_put_counts
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            source.skip_bytes(skip_to_ins);
            ins_count  = source.read_little_endian<ix::integer, ix::size>();
            outs_count = source.read_little_endian<ix::integer, ix::size>();
            return source;
        }

        ix::integer ins_count{};
        ix::integer outs_count{};
    };

    struct get_puts
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            const auto merged = source.read_little_endian<bytes::integer, bytes::size>();
            coinbase = is_coinbase(merged);
            source.skip_bytes(skip_to_ins - bytes::size);
            ins_count  = source.read_little_endian<ix::integer, ix::size>();
            outs_count = source.read_little_endian<ix::integer, ix::size>();
            points_fk  = source.read_little_endian<ins::integer, ins::size>();
            outs_fk    = source.read_little_endian<outs::integer, outs::size>();
            return source;
        }

        ix::integer ins_count{};
        ix::integer outs_count{};
        ins::integer points_fk{};
        outs::integer outs_fk{};
        bool coinbase{};
    };

    struct get_hash
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            source.rewind_bytes(sk);
            hash = source.read_hash();
            return source;
        }

        key hash{};
    };

    struct get_version
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            source.skip_bytes(skip_to_version);
            version = source.read_little_endian<uint32_t>();
            return source;
        }

        uint32_t version{};
    };

    struct get_set_ref
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            source.skip_bytes(skip_to_version);
            version = source.read_little_endian<uint32_t>();
            points.resize(source.read_little_endian<ix::integer, ix::size>());
            return source;
        }

        uint32_t& version;
        in_points& points;
    };

    struct get_point
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            source.skip_bytes(skip_to_ins);
            number = source.read_little_endian<ix::integer, ix::size>();

            if (index >= number)
            {
                points_fk = ins::terminal;
                return source;
            }

            source.skip_bytes(ix::size);
            points_fk = source.read_little_endian<ins::integer, ins::size>() + index;
            return source;
        }

        // Index provides optional offset for points_fk, number is absolute.
        const ins::integer index{};
        ins::integer points_fk{};
        ix::integer number{};
    };

    struct get_output
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            const auto merged = source.read_little_endian<bytes::integer, bytes::size>();
            coinbase = is_coinbase(merged);
            source.skip_bytes(skip_to_outs - bytes::size);
            number = source.read_little_endian<ix::integer, ix::size>();

            if (index >= number)
            {
                outs_fk = outs::terminal;
                return source;
            }

            source.skip_bytes(ins::size);
            outs_fk = source.read_little_endian<outs::integer, outs::size>() + index;
            return source;
        }

        // Index provides optional offset for outs_fk, number is absolute.
        const outs::integer index{};
        outs::integer outs_fk{};
        ix::integer number{};
        bool coinbase{};
    };

    struct get_coinbase
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            coinbase = is_coinbase(source.read_little_endian<bytes::integer, bytes::size>());
            return source;
        }

        bool coinbase{};
    };

    struct get_pruned
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            source.skip_bytes(bytes::size);
            pruned = is_pruned(source.read_little_endian<bytes::integer, bytes::size>());
            return source;
        }

        bool pruned{};
    };

    struct get_sizes
      : public schema::transaction
    {
        inline bool from_data(reader& source) NOEXCEPT
        {
            light = to_light(source.read_little_endian<bytes::integer, bytes::size>());
            heavy = to_heavy(source.read_little_endian<bytes::integer, bytes::size>());
            return source;
        }

        size_t light{};
        size_t heavy{};
    };
};

} // namespace table
} // namespace database
} // namespace libbitcoin

#endif
