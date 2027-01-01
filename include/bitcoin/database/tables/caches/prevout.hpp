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
#ifndef LIBBITCOIN_DATABASE_TABLES_CACHES_PREVOUT_HPP
#define LIBBITCOIN_DATABASE_TABLES_CACHES_PREVOUT_HPP

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/primitives/primitives.hpp>
#include <bitcoin/database/tables/schema.hpp>

namespace libbitcoin {
namespace database {
namespace table {

/// prevout is slab arraymap index of previous outputs indexed by block link.
/// Coinbase flag merged into tx field, reducing its domain.
/// Masking is from right to accomodate integral tx domain.
struct prevout
  : public array_map<schema::prevout>
{
    using tx = schema::transaction::link;
    using header = schema::header::link;
    using array_map<schema::prevout>::arraymap;
    static constexpr auto offset = tx::bits;
    static_assert(offset < to_bits(tx::size));

    // The below implementation overloads tx-sized record count with sequences.
    static_assert(tx::size == sizeof(uint32_t), "sequence-tx overload error");

    static_assert(tx::terminal == system::chain::prevout{}.parent_tx);
    static_assert(schema::ins::link::terminal ==
        system::chain::prevout{}.point_link);

    static constexpr tx::integer merge(bool coinbase,
        tx::integer output_tx_fk) NOEXCEPT
    {
        using namespace system;
        BC_ASSERT_MSG(!get_right(output_tx_fk, offset), "overflow");
        return set_right(output_tx_fk, offset, coinbase);
    }

    static constexpr tx::integer merge(
        const system::chain::prevout& metadata) NOEXCEPT
    {
        // input.metadata.point_link is always set in get_input(), so this
        // assertion does not hold.
        ////BC_ASSERT((metadata.parent_tx == tx::terminal) ==
        ////    (metadata.point_link == schema::ins::link::terminal));

        // parent_tx metadata default (terminal) implies block-internal spend.
        return metadata.parent_tx == tx::terminal ? tx::terminal :
            merge(metadata.coinbase, metadata.parent_tx);
    }

    struct slab_put_ref
      : public schema::prevout
    {
        inline link count() const NOEXCEPT
        {
            using namespace system;
            const auto conflicts_ = conflicts.size();
            return variable_size(conflicts_) + (conflicts_ * tx::size) +
                (block.spends() * (tx::size + sizeof(uint32_t)));
        }

        inline bool to_data(finalizer& sink) const NOEXCEPT
        {
            const auto write_conflict = [&](const auto& con) NOEXCEPT
            {
                sink.write_little_endian<tx::integer, tx::size>(con);
            };

            const auto write_tx = [&](const auto& tx) NOEXCEPT
            {
                const auto& ins = tx->inputs_ptr();
                return std::ranges::for_each(*ins, [&](const auto& in) NOEXCEPT
                {
                    const auto value = merge(in->metadata);
                    sink.write_little_endian<tx::integer, tx::size>(value);
                    sink.write_little_endian<uint32_t>(in->sequence());
                });
            };

            using namespace system;
            const auto& cons = conflicts;
            const auto& txs = *block.transactions_ptr();
            const auto number = possible_narrow_cast<tx::integer>(cons.size());
            BC_ASSERT_MSG(txs.size() > one, "empty block");

            // Count is written as a tx link so the table can remain an array.
            sink.write_variable(number);
            std::ranges::for_each(cons, write_conflict);
            std::for_each(std::next(txs.cbegin()), txs.cend(), write_tx);

            BC_ASSERT(!sink || (sink.get_write_position() == count()));
            return sink;
        }

        const std::vector<tx::integer>& conflicts{};
        const system::chain::block& block{};
    };

    /// Spends are the merged parent tx (or terminal) and input sequence.
    using spend = std::pair<tx::integer, uint32_t>;
    using spends = std::vector<spend>;

    struct slab_put_spends
      : public schema::prevout
    {
        inline link count() const NOEXCEPT
        {
            using namespace system;
            const auto conflicts_ = conflicts.size();
            return variable_size(conflicts_) + (conflicts_ * tx::size) +
                (spends.size() * (tx::size + sizeof(uint32_t)));
        }

        inline bool to_data(finalizer& sink) const NOEXCEPT
        {
            using namespace system;
            const auto number = possible_narrow_cast<tx::integer>(
                conflicts.size());

            // Count is written as a tx link so the table can remain an array.
            sink.write_variable(number);
            std::ranges::for_each(conflicts, [&](const auto& con) NOEXCEPT
            {
                sink.write_little_endian<tx::integer, tx::size>(con);
            });

            std::ranges::for_each(spends, [&](const auto& spend) NOEXCEPT
            {
                sink.write_little_endian<tx::integer, tx::size>(spend.first);
                sink.write_little_endian<uint32_t>(spend.second);
            });

            BC_ASSERT(!sink || (sink.get_write_position() == count()));
            return sink;
        }

        const std::vector<tx::integer>& conflicts{};
        const std::vector<spend>& spends{};
    };

    struct slab_get
      : public schema::prevout
    {
        inline link count() const NOEXCEPT
        {
            using namespace system;
            const auto conflicts_ = conflicts.size();
            return variable_size(conflicts_) + (conflicts_ * tx::size) +
                (spends.size() * (tx::size + sizeof(uint32_t)));
        }

        inline bool from_data(reader& source) NOEXCEPT
        {
            auto& cons = conflicts;
            cons.resize(source.read_size());
            std::ranges::for_each(cons, [&](auto& value) NOEXCEPT
            {
                value = source.read_little_endian<tx::integer, tx::size>();
            });

            std::ranges::for_each(spends, [&](auto& value) NOEXCEPT
            {
                value.first = source.read_little_endian<tx::integer, tx::size>();
                value.second = source.read_little_endian<uint32_t>();
            });

            BC_ASSERT(!source || source.get_read_position() == count());
            return source;
        }

        static constexpr bool coinbase(tx::integer merged) NOEXCEPT
        {
            // Inside spends are always reflected as coinbase.
            return system::get_right(merged, offset);
        }

        static constexpr tx::integer output_tx_fk(tx::integer merged) NOEXCEPT
        {
            // Inside spends are mapped to terminal.
            return merged == tx::terminal ? merged :
                system::set_right(merged, offset, false);
        }

        // Spend count is derived in confirmation from block.txs.ins.
        std::vector<tx::integer> conflicts{};
        std::vector<std::pair<tx::integer, uint32_t>> spends{};
    };
};

} // namespace table
} // namespace database
} // namespace libbitcoin

#endif
