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
#ifndef LIBBITCOIN_DATABASE_TEST_MOCKS_MAP_STORE_HPP
#define LIBBITCOIN_DATABASE_TEST_MOCKS_MAP_STORE_HPP

#include <filesystem>
#include "../test.hpp"

namespace test {

// nop event handler.
const auto events = [](auto, auto){};

// fault lock file path from directory.
inline std::filesystem::path fault_lock_file(std::filesystem::path path)
{
    path /= schema::locks::fault;
    path += schema::ext::lock;
    return path;
}

// flush lock file path from directory.
inline std::filesystem::path flush_lock_file(std::filesystem::path path)
{
    path /= schema::locks::flush;
    path += schema::ext::lock;
    return path;
}

// store<mmap> test accessor.
class map_store
  : public store<database::mmap>
{
public:
    using path = std::filesystem::path;
    using store<database::mmap>::store;

    // backup internals

    inline code backup_() NOEXCEPT
    {
        return backup([](auto, auto) {});
    }

    inline code dump_(const path& folder) NOEXCEPT
    {
        return dump(folder, [](auto, auto) {});
    }

    inline code restore_() NOEXCEPT
    {
        return restore([](auto, auto) {});
    }

    inline void set_current_(bool current) NOEXCEPT
    {
        return set_current(current);
    }

    inline bool is_current_() const NOEXCEPT
    {
        return is_current();
    }

    inline const settings& configuration() const NOEXCEPT
    {
        return configuration_;
    }

    // Archives.

    inline const path& header_head_file() const NOEXCEPT
    {
        return header_head_.file();
    }

    inline const path& header_body_file() const NOEXCEPT
    {
        return header_body_.file();
    }

    inline const path& input_head_file() const NOEXCEPT
    {
        return input_head_.file();
    }

    inline const path& input_body_file() const NOEXCEPT
    {
        return input_body_.file();
    }

    inline const path& output_head_file() const NOEXCEPT
    {
        return output_head_.file();
    }

    inline const path& output_body_file() const NOEXCEPT
    {
        return output_body_.file();
    }

    inline const path& ins_head_file() const NOEXCEPT
    {
        return ins_head_.file();
    }

    inline const path& ins_body_file() const NOEXCEPT
    {
        return ins_body_.file();
    }

    inline const path& outs_head_file() const NOEXCEPT
    {
        return outs_head_.file();
    }

    inline const path& outs_body_file() const NOEXCEPT
    {
        return outs_body_->file();
    }

    inline const path& tx_head_file() const NOEXCEPT
    {
        return tx_head_.file();
    }

    inline const path& tx_body_file() const NOEXCEPT
    {
        return tx_body_.file();
    }

    inline const path& txs_head_file() const NOEXCEPT
    {
        return txs_head_.file();
    }

    inline const path& txs_body_file() const NOEXCEPT
    {
        return txs_body_.file();
    }

    // Indexes.

    inline const path& candidate_head_file() const NOEXCEPT
    {
        return candidate_head_.file();
    }

    inline const path& confirmed_head_file() const NOEXCEPT
    {
        return confirmed_head_.file();
    }

    inline const path& strong_head_file() const NOEXCEPT
    {
        return strong_head_.file();
    }

    inline const path& duplicate_head_file() const NOEXCEPT
    {
        return duplicate_head_.file();
    }

    inline const path& duplicate_body_file() const NOEXCEPT
    {
        return duplicate_body_.file();
    }

    inline const path& state_head_file() const NOEXCEPT
    {
        return state_head_.file();
    }

    inline const path& wtxid_head_file() const NOEXCEPT
    {
        return wtxid_head_.file();
    }

    inline const path& wtxid_body_file() const NOEXCEPT
    {
        return wtxid_body_.file();
    }

    // Caches.

    inline const path& ecdsa0_head_file() const NOEXCEPT
    {
        return ecdsa0_head_.file();
    }

    ////inline const path& ecdsa_body_correlate_file() const NOEXCEPT
    ////{
    ////    return ecdsa0_body_.correlate.file();
    ////}

    ////inline const path& ecdsa_body_digest_file() const NOEXCEPT
    ////{
    ////    return ecdsa0_body_.digest.file();
    ////}

    ////inline const path& ecdsa_body_compressed_file() const NOEXCEPT
    ////{
    ////    return ecdsa0_body_.compressed.file();
    ////}

    ////inline const path& ecdsa_body_signature_file() const NOEXCEPT
    ////{
    ////    return ecdsa0_body_.signature.file();
    ////}

    inline const path& schnorr0_head_file() const NOEXCEPT
    {
        return schnorr0_head_.file();
    }

    ////inline const path& schnorr_body_correlate_file() const NOEXCEPT
    ////{
    ////    return schnorr0_body_.correlate.file();
    ////}

    ////inline const path& schnorr_body_digest_file() const NOEXCEPT
    ////{
    ////    return schnorr0_body_.digest.file();
    ////}

    ////inline const path& schnorr_body_xonly_file() const NOEXCEPT
    ////{
    ////    return schnorr0_body_.xonly.file();
    ////}

    ////inline const path& schnorr_body_signature_file() const NOEXCEPT
    ////{
    ////    return schnorr0_body_.signature.file();
    ////}

    inline const path& scan_head_file() const NOEXCEPT
    {
        return scan_head_.file();
    }

    inline size_t scan_frontier_() const NOEXCEPT
    {
        return scan_body_.frontier();
    }

    inline size_t scan_logical_() const NOEXCEPT
    {
        return scan_body_.size();
    }

    ////inline const path& scan_body_correlate_file() const NOEXCEPT
    ////{
    ////    return scan_body_.correlate.file();
    ////}

    ////inline const path& scan_body_prefix_file() const NOEXCEPT
    ////{
    ////    return scan_body_.prefix.file();
    ////}

    ////inline const path& scan_body_compressed_file() const NOEXCEPT
    ////{
    ////    return scan_body_.compressed.file();
    ////}

    inline const path& envelope_head_file() const NOEXCEPT
    {
        return envelope_head_.file();
    }

    inline const path& prevalid0_head_file() const NOEXCEPT
    {
        return prevalid0_head_.file();
    }

    inline const path& prevalid0_body_file() const NOEXCEPT
    {
        return prevalid0_body_.file();
    }

    inline const path& prevout_head_file() const NOEXCEPT
    {
        return prevout_head_.file();
    }

    inline const path& prevout_body_file() const NOEXCEPT
    {
        return prevout_body_.file();
    }

    inline const path& pool_head_file() const NOEXCEPT
    {
        return pool_head_.file();
    }

    inline const path& pool_body_file() const NOEXCEPT
    {
        return pool_body_.file();
    }

    inline const path& spends_head_file() const NOEXCEPT
    {
        return spends_head_.file();
    }

    inline const path& spends_body_file() const NOEXCEPT
    {
        return spends_body_.file();
    }

    inline const path& rig_head_file() const NOEXCEPT
    {
        return rig_head_.file();
    }

    inline const path& rig_body_file() const NOEXCEPT
    {
        return rig_body_.file();
    }

    inline const path& worker_head_file() const NOEXCEPT
    {
        return worker_head_.file();
    }

    inline const path& worker_body_file() const NOEXCEPT
    {
        return worker_body_.file();
    }

    inline const path& share_head_file() const NOEXCEPT
    {
        return share_head_.file();
    }

    inline const path& share_body_file() const NOEXCEPT
    {
        return share_body_.file();
    }

    // Optionals.

    inline const path& filter_bk_head_file() const NOEXCEPT
    {
        return filter_bk_head_.file();
    }

    inline const path& filter_bk_body_file() const NOEXCEPT
    {
        return filter_bk_body_.file();
    }

    inline const path& filter_tx_head_file() const NOEXCEPT
    {
        return filter_tx_head_.file();
    }

    inline const path& filter_tx_body_file() const NOEXCEPT
    {
        return filter_tx_body_.file();
    }

    // Locks.

    inline const path& fault_lock_file() const NOEXCEPT
    {
        return fault_lock_.file();
    }

    inline const path& flush_lock_file() const NOEXCEPT
    {
        return flush_lock_.file();
    }

    inline const path& process_lock_file() const NOEXCEPT
    {
        return process_lock_.file();
    }

    inline std::shared_timed_mutex& transactor_mutex() NOEXCEPT
    {
        return transactor_mutex_;
    }
};

} // namespace test

#endif