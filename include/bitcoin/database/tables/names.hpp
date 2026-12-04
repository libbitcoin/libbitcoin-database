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
#ifndef LIBBITCOIN_DATABASE_TABLES_NAMES_HPP
#define LIBBITCOIN_DATABASE_TABLES_NAMES_HPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {
namespace schema {

/// These should be ASCII only.

namespace dir
{
    constexpr auto heads = "heads";
    constexpr auto primary = "primary";
    constexpr auto secondary = "secondary";
    constexpr auto temporary = "temporary";
}

namespace archive
{
    constexpr auto header = "archive_header";
    constexpr auto input = "archive_input";
    constexpr auto output = "archive_output";
    constexpr auto ins = "archive_ins";
    constexpr auto outs = "archive_outs";
    constexpr auto tx = "archive_tx";
    constexpr auto txs = "archive_txs";
}

namespace indexes
{
    // aggregate
    constexpr auto scan = "index_scan";
    constexpr auto scan_correlate = "identity"_t;
    constexpr auto scan_point = "point"_t;
    constexpr auto scan_outputs = "outputs"_t;

    // array
    constexpr auto scan_prefix = "index_scan_prefix";

    constexpr auto candidate = "index_candidate";
    constexpr auto confirmed = "index_confirmed";
    constexpr auto duplicate = "index_duplicate";
    constexpr auto state = "index_state";
    constexpr auto strong = "index_strong";
    constexpr auto wtxid = "index_wtxid";
}

namespace caches
{
    // aggregate
    constexpr auto ecdsa0 = "batch_ecdsa0";
    constexpr auto ecdsa1 = "batch_ecdsa1";
    constexpr auto ecdsa_digest = "message"_t;
    constexpr auto ecdsa_compressed = "key"_t;
    constexpr auto ecdsa_signature = "signature"_t;
    constexpr auto ecdsa_correlate = "identity"_t;

    // aggregate
    constexpr auto schnorr0 = "batch_schnorr0";
    constexpr auto schnorr1 = "batch_schnorr1";
    constexpr auto schnorr_digest = "message"_t;
    constexpr auto schnorr_xonly = "key"_t;
    constexpr auto schnorr_signature = "signature"_t;
    constexpr auto schnorr_correlate = "identity"_t;

    // aggregate
    constexpr auto silent0 = "batch_silent0";
    constexpr auto silent1 = "batch_silent1";
    constexpr auto silent_correlate = "identity"_t;
    constexpr auto silent_sum = "sum"_t;
    constexpr auto silent_hash = "hash"_t;
    constexpr auto silent_outputs = "outputs"_t;

    // array
    constexpr auto silent0_prefix = "batch_silent0_prefix";
    constexpr auto silent1_prefix = "batch_silent1_prefix";

    constexpr auto envelope = "envelope";
    constexpr auto prevalid0 = "batch_prevalid0";
    constexpr auto prevalid1 = "batch_prevalid1";
    constexpr auto presilent0 = "batch_presilent0";
    constexpr auto presilent1 = "batch_presilent1";
    constexpr auto prevout = "cache_prevout";
    constexpr auto pool = "cache_pool";
    constexpr auto pool_id0 = "id0"_t;
    constexpr auto pool_id1 = "id1"_t;
    constexpr auto pool_id2 = "id2"_t;
    constexpr auto pool_id3 = "id3"_t;
    constexpr auto pool_totals = "totals"_t;
    constexpr auto pool_edges = "edges"_t;
    constexpr auto pool_flags = "flags"_t;
    constexpr auto pool_heights = "heights"_t;
    constexpr auto pool_medians = "medians"_t;
    constexpr auto pool_cells = "cells"_t;
    constexpr auto pool_children = "children"_t;
    constexpr auto spends = "cache_spends";
    constexpr auto spends_rows = "rows"_t;
    constexpr auto spends_siblings = "siblings"_t;
    constexpr auto spends_rivals = "rivals"_t;
    constexpr auto rig = "cache_rig";
    constexpr auto worker = "cache_worker";
    constexpr auto share = "cache_share";
}

namespace optionals
{
    constexpr auto filter_bk = "option_filter_bk";
    constexpr auto filter_tx = "option_filter_tx";
}

namespace locks
{
    constexpr auto fault = "fault";
    constexpr auto flush = "flush";
    constexpr auto process = "process";
}

namespace ext
{
    constexpr auto head = ".head";
    constexpr auto data = ".data";
    constexpr auto lock = ".lock";
}

} // namespace schema
} // namespace database
} // namespace libbitcoin

#endif
