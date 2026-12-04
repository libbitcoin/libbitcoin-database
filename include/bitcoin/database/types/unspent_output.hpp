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
#ifndef LIBBITCOIN_DATABASE_TYPES_UNSPENT_OUTPUT_HPP
#define LIBBITCOIN_DATABASE_TYPES_UNSPENT_OUTPUT_HPP

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/types/pooled_tx.hpp>
#include <bitcoin/database/types/type.hpp>

namespace libbitcoin {
namespace database {

/// Used by native and electrum services.
struct BCD_API unspent_output
{
    static constexpr size_t unused_height = zero;
    static constexpr size_t unconfirmed_position = max_size_t;

    /// Filter out invalid unspent output elements and sort.
    static void filter_sort_and_dedup(
        std::vector<unspent_output>& unspent_output) NOEXCEPT;

    /// As above, pending elements first filtered by pool state.
    static bool filter_sort_and_dedup(
        std::vector<unspent_output>& unspent_output,
        const pending_outputs& pending, const pool_states& states) NOEXCEPT;

    /// The unspent output is valid.
    bool valid() const NOEXCEPT;

    /// A fault occured (and the unspent output is not valid).
    bool fault() const NOEXCEPT;

    /// The tx is confirmed in a block.
    bool confirmed() const NOEXCEPT;

    /// Comparison operator based on Electrum unspent status sort.
    bool operator<(const unspent_output& other) const NOEXCEPT;

    /// Equivalence: !LT && !GT.
    bool operator==(const unspent_output& other) const NOEXCEPT;

    /// Tx hash and index of output within the tx.
    outpoint out{};

    /// Tx's block height if confirmed, or unspent_output::unused_height.
    size_t height{};

    /// Tx's position in confirmed block, or unspent_output::unconfirmed_position.
    size_t position{};
};

using unspent_outputs = std::vector<unspent_output>;

} // namespace database
} // namespace libbitcoin

#endif
