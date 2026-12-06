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
#ifndef LIBBITCOIN_DATABASE_TEST_MOCKS_CHUNK_STORE_HPP
#define LIBBITCOIN_DATABASE_TEST_MOCKS_CHUNK_STORE_HPP

#include "../test.hpp"
#include "chunk_storage.hpp"

namespace test {

// Store accessor built on chunk_storage.
class chunk_store
  : public store<test::chunk_storages>
{
public:
    using store<test::chunk_storages>::store;

    // Archives.

    system::data_chunk& header_head() NOEXCEPT
    {
        return header_head_.buffer();
    }

    system::data_chunk& header_body() NOEXCEPT
    {
        return header_body_.buffer();
    }

    system::data_chunk& ins_head() NOEXCEPT
    {
        return ins_head_.buffer();
    }

    system::data_chunk& ins_body() NOEXCEPT
    {
        return ins_body_.buffer();
    }

    system::data_chunk& input_head() NOEXCEPT
    {
        return input_head_.buffer();
    }

    system::data_chunk& input_body() NOEXCEPT
    {
        return input_body_.buffer();
    }

    system::data_chunk& output_head() NOEXCEPT
    {
        return output_head_.buffer();
    }

    system::data_chunk& output_body() NOEXCEPT
    {
        return output_body_.buffer();
    }

    system::data_chunk& ins_sequence_body() NOEXCEPT
    {
        return ins_body_.buffers_.at(one);
    }

    system::data_chunk& outs_head() NOEXCEPT
    {
        return outs_head_.buffer();
    }

    // Casts imply enabled address indexing (outs buckets nonzero).
    system::data_chunk& outs_body() NOEXCEPT
    {
        using backed = table::outs_storage<test::chunk_storages>;
        return static_cast<backed&>(*outs_body_).buffers_.at(one);
    }

    system::data_chunk& address_body() NOEXCEPT
    {
        using backed = table::outs_storage<test::chunk_storages>;
        return static_cast<backed&>(*outs_body_).buffer();
    }

    system::data_chunk& tx_head() NOEXCEPT
    {
        return tx_head_.buffer();
    }

    system::data_chunk& tx_body() NOEXCEPT
    {
        return tx_body_.buffer();
    }

    system::data_chunk& txs_head() NOEXCEPT
    {
        return txs_head_.buffer();
    }

    system::data_chunk& txs_body() NOEXCEPT
    {
        return txs_body_.buffer();
    }

    // Indexes.

    system::data_chunk& candidate_head() NOEXCEPT
    {
        return candidate_head_.buffer();
    }

    system::data_chunk& confirmed_head() NOEXCEPT
    {
        return confirmed_head_.buffer();
    }

    system::data_chunk& strong_head() NOEXCEPT
    {
        return strong_head_.buffer();
    }

    // Caches.

    system::data_chunk& ecdsa0_head() NOEXCEPT
    {
        return ecdsa0_head_.buffer();
    }

    ////system::data_chunk& ecdsa_body_correlate() NOEXCEPT
    ////{
    ////    return ecdsa0_body_.correlate.buffer();
    ////}

    ////system::data_chunk& ecdsa_body_digest() NOEXCEPT
    ////{
    ////    return ecdsa0_body_.digest.buffer();
    ////}

    ////system::data_chunk& ecdsa_body_compressed() NOEXCEPT
    ////{
    ////    return ecdsa0_body_.compressed.buffer();
    ////}

    ////system::data_chunk& ecdsa_body_signature() NOEXCEPT
    ////{
    ////    return ecdsa0_body_.signature.buffer();
    ////}

    system::data_chunk& schnorr0_head() NOEXCEPT
    {
        return schnorr0_head_.buffer();
    }

    ////system::data_chunk& schnorr_body_correlate() NOEXCEPT
    ////{
    ////    return schnorr0_body_.correlate.buffer();
    ////}

    ////system::data_chunk& schnorr_body_digest() NOEXCEPT
    ////{
    ////    return schnorr0_body_.digest.buffer();
    ////}

    ////system::data_chunk& schnorr_body_xonly() NOEXCEPT
    ////{
    ////    return schnorr0_body_.xonly.buffer();
    ////}

    ////system::data_chunk& schnorr_body_signature() NOEXCEPT
    ////{
    ////    return schnorr0_body_.signature.buffer();
    ////}

    system::data_chunk& scan_head() NOEXCEPT
    {
        return scan_head_.buffer();
    }

    ////system::data_chunk& scan_body_correlate() NOEXCEPT
    ////{
    ////    return scan_body_.correlate.buffer();
    ////}

    ////system::data_chunk& scan_body_prefix() NOEXCEPT
    ////{
    ////    return scan_body_.prefix.buffer();
    ////}

    ////system::data_chunk& scan_body_compressed() NOEXCEPT
    ////{
    ////    return scan_body_.compressed.buffer();
    ////}

    system::data_chunk& duplicate_head() NOEXCEPT
    {
        return duplicate_head_.buffer();
    }

    system::data_chunk& duplicate_body() NOEXCEPT
    {
        return duplicate_body_.buffer();
    }

    system::data_chunk& prevalid0_head() NOEXCEPT
    {
        return prevalid0_head_.buffer();
    }

    system::data_chunk& prevalid0_body() NOEXCEPT
    {
        return prevalid0_body_.buffer();
    }

    system::data_chunk& prevout_head() NOEXCEPT
    {
        return prevout_head_.buffer();
    }

    system::data_chunk& prevout_body() NOEXCEPT
    {
        return prevout_body_.buffer();
    }

    system::data_chunk& state_head() NOEXCEPT
    {
        return state_head_.buffer();
    }

    system::data_chunk& pool_head() NOEXCEPT
    {
        return pool_head_.buffer();
    }

    system::data_chunk& pool_body() NOEXCEPT
    {
        return pool_body_.buffer();
    }

    system::data_chunk& spends_head() NOEXCEPT
    {
        return spends_head_.buffer();
    }

    system::data_chunk& spends_body() NOEXCEPT
    {
        return spends_body_.buffer();
    }

    void set_spends_full(bool full) NOEXCEPT
    {
        spends_body_.set_full(full);
    }

    void set_spends_index_full(bool full) NOEXCEPT
    {
        spends_index_head_.set_full(full);
    }

    system::data_chunk& rig_head() NOEXCEPT
    {
        return rig_head_.buffer();
    }

    system::data_chunk& rig_body() NOEXCEPT
    {
        return rig_body_.buffer();
    }

    system::data_chunk& worker_head() NOEXCEPT
    {
        return worker_head_.buffer();
    }

    system::data_chunk& worker_body() NOEXCEPT
    {
        return worker_body_.buffer();
    }

    system::data_chunk& share_head() NOEXCEPT
    {
        return share_head_.buffer();
    }

    system::data_chunk& share_body() NOEXCEPT
    {
        return share_body_.buffer();
    }

    // Optionals.

    system::data_chunk& filter_bk_head() NOEXCEPT
    {
        return filter_bk_head_.buffer();
    }

    system::data_chunk& filter_bk_body() NOEXCEPT
    {
        return filter_bk_body_.buffer();
    }

    system::data_chunk& filter_tx_head() NOEXCEPT
    {
        return filter_tx_head_.buffer();
    }

    system::data_chunk& filter_tx_body() NOEXCEPT
    {
        return filter_tx_body_.buffer();
    }
};

using query_accessor = query<store<chunk_storages>>;

inline bool put_pooled(chunk_store& store, const tx_link& tx, uint64_t fee,
    size_t height, uint32_t weight=0) NOEXCEPT
{
    const auto link = store.pool.allocate(1);
    const table::pool_total total{ {}, fee, weight, 0 };
    const auto high = system::possible_narrow_cast<uint32_t>(height);
    auto guard = store.pool.get_memory();
    if (!guard || !store.pool.totals.put(link, total) ||
        !store.pool.heights.put(link, table::pool_scalar{ {}, high }))
        return false;

    guard.reset();
    return store.pool.put(link, tx, table::pool::record{});
}

} // namespace test

#endif