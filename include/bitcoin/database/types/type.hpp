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
#ifndef LIBBITCOIN_DATABASE_TYPES_TYPE_HPP
#define LIBBITCOIN_DATABASE_TYPES_TYPE_HPP

#include <atomic>
#include <optional>
#include <unordered_map>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/tables/tables.hpp>

namespace libbitcoin {
namespace database {

/// Common table aliases.
/// ---------------------------------------------------------------------------

/// Singles.
using height_link = table::height::link;
using header_link = table::header::link;
using output_link = table::output::link;
using input_link = table::input::link;
using outs_link = table::outs::link;
using ins_link = table::ins::link;
using tx_link = table::transaction::link;
using filter_link = table::filter_tx::link;
using strong_link = table::strong::link;
using ecdsa_link = table::ecdsa_correlate::link;
using schnorr_link = table::schnorr_correlate::link;
using scan_link = table::scan_correlate::link;
using silent_link = table::silent_correlate::link;
using prefix_link = table::scan_prefix::link;
using silent_prefix = table::scan_prefix::integral;
using pool_link = table::pool::link;
using spends_link = table::spends::link;
using rig_link = table::rig::link;
using worker_link = table::worker::link;
using share_link = table::share::link;

/// Multiples.
using header_links = std::vector<header_link::integer>;
using tx_links = std::vector<tx_link::integer>;
using input_links = std::vector<input_link::integer>;
using output_links = std::vector<output_link::integer>;
using ins_links = std::vector<ins_link::integer>;
using pool_links = std::vector<pool_link::integer>;
using spends_links = std::vector<spends_link::integer>;
using rig_id = uint32_t;
using worker_id = uint64_t;
using rig_ids = std::vector<rig_id>;
using rig_links = std::vector<rig_link::integer>;
using worker_links = std::vector<worker_link::integer>;
using share_links = std::vector<share_link::integer>;
using ins_key = table::ins::key;

/// Point index (uint32_t).
using index = table::transaction::ix::integer;

/// Common std aliases.
/// ---------------------------------------------------------------------------

using hash_option = std::optional<hash_digest>;

/// Common system aliases.
/// ---------------------------------------------------------------------------

using filter = system::data_chunk;
using data_chunk = system::data_chunk;
using silent_handler = system::scan::batch::handler;

/// Common system::chain aliases.
/// ---------------------------------------------------------------------------

using checkpoint = system::chain::checkpoint;
using inpoint = system::chain::point;
using inpoints = std::vector<inpoint>;
using outpoint = system::chain::outpoint;
using outpoints = std::vector<outpoint>;

/// Existence of a tx relative to the confirmed chain: in a confirmed block,
/// pooled and able to confirm, pooled and not able to confirm, or neither.
enum class tx_state : uint8_t
{
    unknown,
    confirmed,
    confirmable,
    unconfirmable
};

/// Custom data carriers.
/// ---------------------------------------------------------------------------
/// Also: position, header_state, fee_rate, span, unspent, history.

using heights = std::vector<size_t>;
using sizes = std::pair<size_t, size_t>;
using counts = std::pair<size_t, size_t>;
using threshold = std::pair<size_t, tx_link::integer>;
using thresholds = std::vector<threshold>;
using compact_matches = std::vector<std::pair<size_t, pool_link::integer>>;
using silent_match = std::tuple<size_t, hash_digest, system::ec_compressed>;
using silent_matches = std::vector<silent_match>;

/// A tx hash with the address keys of the outputs it funds or spends, and
/// the outputs it spends.
struct address_touch
{
    hash_digest hash{};
    hashes keys{};
    output_links spends{};
};

using address_touches = std::vector<address_touch>;

} // namespace database
} // namespace libbitcoin

#endif
