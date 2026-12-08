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
#ifndef LIBBITCOIN_DATABASE_TABLES_CACHES_RIG_HPP
#define LIBBITCOIN_DATABASE_TABLES_CACHES_RIG_HPP

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/primitives/primitives.hpp>
#include <bitcoin/database/tables/schema.hpp>

namespace libbitcoin {
namespace database {
namespace table {

/// rig is a mining rig of a channel, the head of its chain of workers.
struct rig
  : public no_map<schema::rig>
{
    using worker = schema::worker::link;
    using no_map<schema::rig>::nomap;

    /// Mining service of the rig (low three bits of flags).
    enum class service : uint8_t
    {
        stratum_v1,
        stratum_v2,
        stratum_sl,
        bitcoind,
        btcd
    };

    /// Transport of the rig's channel (next three bits of flags).
    enum class transport : uint8_t
    {
        tcp,
        tls,
        ws,
        wss,
        noise,
        http,
        https
    };

    /// Byte offsets of the cells updated in place.
    static constexpr size_t worker_offset = zero;
    static constexpr size_t rejected_offset = schema::worker_;
    static constexpr size_t connected_offset = schema::worker_ +
        sizeof(uint32_t);
    static constexpr size_t active_offset = schema::worker_ +
        two * sizeof(uint32_t);

    struct record
      : public schema::rig
    {
        using extranonce_t = system::data_array<schema::rig::extranonce>;
        using client_t = system::data_array<schema::rig::client>;
        using address_t = system::data_array<schema::rig::address>;

        static constexpr size_t service_bits = 3;
        static constexpr size_t transport_bits = 3;

        static constexpr link count() NOEXCEPT
        {
            return 1;
        }

        inline bool from_data(reader& source) NOEXCEPT
        {
            using namespace system;
            worker_fk = source.read_little_endian<worker::integer, worker::size>();
            rejected = source.read_little_endian<uint32_t>();
            connected = source.read_little_endian<uint32_t>();
            active = to_bool(source.read_byte());
            const auto flags = source.read_byte();
            service_ = static_cast<service>(bit_and<uint8_t>(flags,
                unmask_right<uint8_t>(service_bits)));
            transport_ = static_cast<transport>(bit_and<uint8_t>(
                shift_right(flags, service_bits),
                unmask_right<uint8_t>(transport_bits)));
            extranonce_size = source.read_byte();
            source.read_bytes(extranonce.data(), extranonce.size());
            source.read_bytes(client.data(), client.size());
            source.read_bytes(address.data(), address.size());
            port = source.read_little_endian<uint16_t>();
            BC_ASSERT(!source || source.get_read_position() == minrow);
            return source;
        }

        inline bool to_data(flipper& sink) const NOEXCEPT
        {
            using namespace system;
            const auto flags = bit_or<uint8_t>(static_cast<uint8_t>(service_),
                shift_left(static_cast<uint8_t>(transport_), service_bits));

            sink.write_little_endian<worker::integer, worker::size>(worker_fk);
            sink.write_little_endian<uint32_t>(rejected);
            sink.write_little_endian<uint32_t>(connected);
            sink.write_byte(to_int<uint8_t>(active));
            sink.write_byte(flags);
            sink.write_byte(extranonce_size);
            sink.write_bytes(extranonce);
            sink.write_bytes(client);
            sink.write_bytes(address);
            sink.write_little_endian<uint16_t>(port);
            BC_ASSERT(!sink || sink.get_write_position() == minrow);
            return sink;
        }

        inline bool operator==(const record&) const NOEXCEPT = default;

        worker::integer worker_fk{ worker::terminal };
        uint32_t rejected{};
        uint32_t connected{};
        bool active{};
        service service_{};
        transport transport_{};
        uint8_t extranonce_size{};
        extranonce_t extranonce{};
        client_t client{};
        address_t address{};
        uint16_t port{};
    };
};

/// worker is a worker of a rig, the head of its chain of shares.
struct worker
  : public no_map<schema::worker>
{
    using rig = schema::rig::link;
    using share = schema::share::link;
    using no_map<schema::worker>::nomap;

    /// Kind of the worker's address (low three bits of address type).
    enum class address_kind : uint8_t
    {
        none,
        p2pkh,
        p2sh,
        p2wpkh,
        p2wsh,
        p2tr
    };

    /// Byte offset of the cell updated in place.
    static constexpr size_t share_offset = schema::worker_;

    struct record
      : public schema::worker
    {
        using hash_t = system::data_array<schema::hash>;
        using name_t = system::data_array<schema::worker::name>;

        static constexpr link count() NOEXCEPT
        {
            return 1;
        }

        inline bool from_data(reader& source) NOEXCEPT
        {
            worker_fk = source.read_little_endian<link::integer, link::size>();
            share_fk = source.read_little_endian<share::integer, share::size>();
            rig_fk = source.read_little_endian<rig::integer, rig::size>();
            kind = static_cast<address_kind>(source.read_byte());
            source.read_bytes(address_hash.data(), address_hash.size());
            source.read_bytes(name.data(), name.size());
            BC_ASSERT(!source || source.get_read_position() == minrow);
            return source;
        }

        inline bool to_data(flipper& sink) const NOEXCEPT
        {
            sink.write_little_endian<link::integer, link::size>(worker_fk);
            sink.write_little_endian<share::integer, share::size>(share_fk);
            sink.write_little_endian<rig::integer, rig::size>(rig_fk);
            sink.write_byte(static_cast<uint8_t>(kind));
            sink.write_bytes(address_hash);
            sink.write_bytes(name);
            BC_ASSERT(!sink || sink.get_write_position() == minrow);
            return sink;
        }

        inline bool operator==(const record&) const NOEXCEPT = default;

        link::integer worker_fk{ link::terminal };
        share::integer share_fk{ share::terminal };
        rig::integer rig_fk{};
        address_kind kind{};
        hash_t address_hash{};
        name_t name{};
    };
};

/// share is an accepted share of a worker, or a block it found.
struct share
  : public no_map<schema::share>
{
    using worker = schema::worker::link;
    using header = schema::header::link;
    using no_map<schema::share>::nomap;

    /// Bits of the outcome.
    enum outcome : uint8_t
    {
        /// The row is of a found block (otherwise of an accepted share).
        block = 0b0000'0001,

        /// The miner built the coinbase of the job (otherwise the pool).
        miner_built = 0b0000'0010,

        /// The coinbase of the job paid the pool (otherwise the miner).
        pool_paid = 0b0000'0100
    };

    struct record
      : public schema::share
    {
        static constexpr link count() NOEXCEPT
        {
            return 1;
        }

        inline bool from_data(reader& source) NOEXCEPT
        {
            share_fk = source.read_little_endian<link::integer, link::size>();
            worker_fk = source.read_little_endian<worker::integer, worker::size>();
            target = source.read_little_endian<uint32_t>();
            time = source.read_little_endian<uint32_t>();
            outcome_ = source.read_byte();
            header_fk = source.read_little_endian<header::integer, header::size>();
            BC_ASSERT(!source || source.get_read_position() == minrow);
            return source;
        }

        inline bool to_data(flipper& sink) const NOEXCEPT
        {
            sink.write_little_endian<link::integer, link::size>(share_fk);
            sink.write_little_endian<worker::integer, worker::size>(worker_fk);
            sink.write_little_endian<uint32_t>(target);
            sink.write_little_endian<uint32_t>(time);
            sink.write_byte(outcome_);
            sink.write_little_endian<header::integer, header::size>(header_fk);
            BC_ASSERT(!sink || sink.get_write_position() == minrow);
            return sink;
        }

        inline bool operator==(const record&) const NOEXCEPT = default;

        link::integer share_fk{ link::terminal };
        worker::integer worker_fk{};
        uint32_t target{};
        uint32_t time{};
        uint8_t outcome_{};
        header::integer header_fk{};
    };
};

} // namespace table
} // namespace database
} // namespace libbitcoin

#endif
