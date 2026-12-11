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
#ifndef LIBBITCOIN_DATABASE_SETTINGS_HPP
#define LIBBITCOIN_DATABASE_SETTINGS_HPP

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/types/types.hpp>
#include <bitcoin/database/memory/memory.hpp>

#include <filesystem>

namespace libbitcoin {
namespace database {

/// 32 bit builds will warn on size downcasts.
/// TODO: helper methods to embed/construct full paths (see store()).
/// Common database configuration settings, properties not thread safe.
struct BCD_API settings
{
    DEFAULT_COPY_MOVE_DESTRUCT(settings);

    settings() NOEXCEPT;
    settings(system::chain::selection context) NOEXCEPT;

    /// Pack the creation envelope, must follow configuration parse.
    void initialize(const system::settings& bitcoin, bool limited_blocks,
        bool provide_filters, bool require_witness,
        uint32_t silent_start) NOEXCEPT;

    /// Table settings.
    /// -----------------------------------------------------------------------

    /// Body storage sizing (all tables), the storage construction base.
    struct simple_table
      : public storage_settings
    {
    };

    /// Adds the head bucket count (hashmap hash space or arraymap length).
    struct bucket_table
      : public simple_table
    {
        /// Head bucket count.
        uint32_t buckets{ 128 };
    };

    /// Adds the expected element count (rows for records, not for slabs).
    struct hash_table
      : public bucket_table
    {
        /// Expected element count, derives filter k at create (zero=legacy).
        uint64_t expected{ 0 };

        /// Clamp fixed width to size_t.
        size_t expected_() const NOEXCEPT
        {
            return system::limit<size_t>(expected);
        }
    };

    /// Properties.
    /// -----------------------------------------------------------------------

    /// The network of the defaults.
    system::chain::selection network{};

    /// Enable concurrency in individual client-server queries.
    bool turbo{ true };

    /// Unused physical memory restored by body cache release while current
    /// (bytes, zero disables).
    uint64_t memory_reserve{ 0 };

    /// Resident process memory above which body cache is released while
    /// current (bytes, zero disables).
    uint64_t memory_ceiling{ 0 };

    /// Minimum transactions for a silent payment scan on gpu.
    uint32_t gpu_scan_minimum{ 65'536 };

    /// Mark blocks as unconfirmable (disorganize vs. stall).
    bool mark_unconfirmable{ true };

    /// Fee rate on space when resolving pool conflicts (bitcoin per vkb).
    double cutoff_rate{ 0 };

    /// Cutoff rate in satoshis per vkb.
    uint64_t cutoff_rate_() const NOEXCEPT;

    /// Maximum pool conflict outcomes enumerated for a component.
    uint32_t maximum_outcomes{ 1'024 };

    /// Virtual bytes charged per signature operation of a pooled tx.
    uint32_t bytes_per_sigop{ 20 };

    /// Maximum ancestor depth of a block template chunk.
    uint32_t maximum_chunk_depth{ 25 };

    /// Percentage of pool rows a compaction would drop that triggers it.
    uint16_t compactor_ratio{ 10 };

    /// Depth of merkle tree interval caching (used at store create only).
    uint8_t interval_depth{ 11 };

    /// Creation settings envelope (used at store create only).
    database::envelope envelope{};

    /// Path to the database directory.
    system::config::path path{ "bitcoin" };

    /// Archives.
    /// -----------------------------------------------------------------------

    hash_table header{};
    simple_table input{};
    simple_table output{};
    hash_table ins{};
    hash_table outs{};
    hash_table tx{};
    bucket_table txs{};

    /// Indexes.
    /// -----------------------------------------------------------------------

    bucket_table candidate{};
    bucket_table confirmed{};
    bucket_table strong{};
    bucket_table scan{};
    hash_table wtxid{};

    /// Caches.
    /// -----------------------------------------------------------------------

    simple_table ecdsa{};
    simple_table schnorr{};
    simple_table silent{};
    hash_table duplicate{};
    simple_table prevalid{};
    simple_table presilent{};
    bucket_table prevout{};
    bucket_table state{};
    hash_table pool{};
    simple_table spends{};
    bucket_table rig{};
    bucket_table worker{};
    simple_table share{};

    /// Optionals.
    /// -----------------------------------------------------------------------

    bucket_table filter_bk{};
    bucket_table filter_tx{};
};

} // namespace database
} // namespace libbitcoin

#endif
