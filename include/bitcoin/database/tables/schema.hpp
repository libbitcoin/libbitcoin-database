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
#ifndef LIBBITCOIN_DATABASE_TABLES_SCHEMA_HPP
#define LIBBITCOIN_DATABASE_TABLES_SCHEMA_HPP

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/primitives/primitives.hpp>
#include <bitcoin/database/tables/names.hpp>

#define TABLE_COLUMN(group, table, bytes) \
struct table \
{ \
    static constexpr size_t align = false; \
    static constexpr size_t pk = schema::outs::pk; \
    using link = schema::outs::link; \
    static constexpr size_t minsize = bytes; \
    static constexpr size_t minrow = minsize; \
    static constexpr size_t size = minsize; \
    static constexpr auto suffix = schema::group::table; \
    bool operator==(const table&) const NOEXCEPT = default; \
}

namespace libbitcoin {
namespace database {
namespace schema {

/// The store schema version, stored as the first envelope value.
/// 4.0.0.0 Versioned envelope.
/// 4.0.1.0 Header work column, spends table, pool id columns, and the
///         validated_bk/validated_tx to state/pool table renames.
/// 4.0.2.0 Header work reduced to 16 bytes, milestone (formerly merged into
///         parent pk) and compact in a new header flags byte.
/// 4.0.3.0 Second bank of ecdsa, schnorr, and prevalid batch tables.
/// 4.0.4.0 Silent payment start height in the envelope.
/// 4.0.5.0 Batch and silent payment tables as correlate and row columns.
/// 4.0.6.0 Silent payment batch banks and scan table.
/// 4.0.7.0 Pool witness hash index (wtxid), state and duplicate as indexes.
/// 4.0.8.0 Batch and scan tables as columns, with output prefix tables.
/// 4.0.9.0 Block state as a headmap of flags.
/// 4.0.10.0 Pool arrival time.
/// 4.0.11.0 Scan start index by taproot header.
/// 4.0.12.0 Association, milestone and checkpoint as block state flags.
/// 4.0.13.0 Scanned and filtered block state flags, presilent batch tables.
/// 4.0.14.0 Scan table head of scan starts, scan and tx counts at the latch.
/// 4.0.15.0 Wtxid buckets and filter k in the envelope.
/// 4.0.16.0 Strong headmap.
/// 4.0.17.0 Signet fork and challenge in the envelope.
/// 4.0.18.0 Network in the envelope.
/// 4.0.19.0 Single byte interval depth in the envelope.
/// 4.0.20.0 Bip30 deactivate and reactivate removed from the envelope.
/// 4.0.21.0 Bip9 deployments in the envelope.
/// 4.0.22.0 Bip54 timewarp fork in the envelope.
/// 4.0.23.0 Bip54 timespan fork in the envelope.
/// 4.0.24.0 Bip54 sigops fork in the envelope.
/// 4.0.25.0 Bip54 txsize fork in the envelope.
/// 4.0.26.0 Bip54 coinbase fork in the envelope.
/// 4.0.27.0 Bip9 active checkpoints removed from the envelope.
/// 4.0.28.0 Fork activation heights in the envelope.
/// 4.0.29.0 Fork activation groups in the envelope.
/// 4.0.30.0 Pool totals and edges columns, pool index heads.
/// 4.0.31.0 Pool flags, heights and medians columns (from the pool record).
/// 4.0.32.0 Require witness in the envelope.
/// 4.0.33.0 Pruned flags merged into the tx and txs heavy sizes.
/// 4.0.34.0 Pool top in the envelope.
/// 4.0.35.0 Pool totals weight in place of virtual size.
/// 4.0.36.0 Bip9 bit3 version and deployment, deployments without bit.
/// 4.0.37.0 Rig, worker and share tables.
/// 4.0.38.0 Rig rows published by connected, three service bits (emptied).
/// 4.0.39.0 Rig and worker hashmaps of sequential keys (recreated).
/// 4.0.40.0 Bit4 forks, bip9 bit4 version and deployment in envelope.
/// 4.0.41.0 Hashcover fork in envelope.
/// 4.0.42.0 Worker payout by script hash (recreated).
/// 4.0.43.0 Duplicate link of four bytes, head cell of eight.
/// 4.0.44.0 P-521 fork in envelope.
/// 4.0.45.0 Hashcover fork removed from envelope.
constexpr std::array<uint32_t, 4> version{ 4, 0, 45, 0 };

/// The oldest store schema migrated to version.
constexpr std::array<uint32_t, 4> migratable{ 4, 0, 30, 0 };

/// Values.
/// -----------------------------------------------------------------------
constexpr size_t bit = 1;       // single bit flag.
constexpr size_t code = 1;      // block state flags.
constexpr size_t size = 3;      // tx/block size/weight.
constexpr size_t height_ = 3;   // height record.
constexpr size_t count_ = 2;    // txs/block count, inputs/block count.
constexpr size_t index = 3;     // input/output index.
constexpr size_t sigops = 3;    // signature op count.
constexpr size_t flags = 4;     // fork flags.
constexpr size_t work = 16;     // cumulative work.
constexpr size_t prefix = 8;    // silent payment output prefix.
constexpr size_t hash = system::hash_size;

/// Primary keys.
/// -----------------------------------------------------------------------
constexpr size_t dup = 4;       // ->duplicate
constexpr size_t put = 5;       // ->input/output slab.
constexpr size_t ins_ = 4;      // ->point|ins record.
constexpr size_t outs_ = 4;     // ->outs (puts) record.
constexpr size_t spends_ = 4;   // ->spends record.
constexpr size_t prevout_ = 5;  // ->prevout slab.
constexpr size_t txs_ = 5;      // ->txs slab.
constexpr size_t tx = 4;        // ->tx record.
constexpr size_t block = 3;     // ->header record.
constexpr size_t pool_ = 4;     // ->pool record.
constexpr size_t rig_ = 4;      // ->rig record.
constexpr size_t worker_ = 4;   // ->worker record.
constexpr size_t share_ = 4;    // ->share record.
constexpr size_t filter_ = 5;   // ->filter record.
constexpr size_t doubles_ = 4;  // doubles bucket (no actual keys).

/// Archive tables.
/// -----------------------------------------------------------------------

// size_t `cell` sets the hashmap/headmap bucket size (minimum link size).
// bool `align` causes arraymap bucket size to be expanded to nearest word.
// Memory fencing used (vs. mutex) when array/hashmap bucket is word sized.

// record hashmap
struct header
{
    static constexpr size_t sk = schema::hash;
    static constexpr size_t pk = schema::block;
    using link = linkage<pk, sub1(to_bits(pk))>; // reduced for strong merge.
    using key = system::data_array<sk>;
    static constexpr size_t minsize =
        schema::flags +         // context.flags
        schema::height_ +       // context.height
        sizeof(uint32_t) +      // context.mtp
        pk +                    // parent.pk
        sizeof(uint32_t) +      // version
        sizeof(uint32_t) +      // timestamp
        sizeof(uint32_t) +      // bits
        sizeof(uint32_t) +      // nonce
        schema::hash +          // merkle root
        schema::work +          // work (cumulative)
        sizeof(uint8_t);        // header flags (milestone, compact)
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = sizeof(unsigned_type<link::size>);
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 79u);
    static_assert(minrow == 114u);
    static_assert(link::size == 3u);
    static_assert(cell == 4u);
    bool operator==(const header&) const NOEXCEPT = default;
};

// record hashmap
struct transaction
{
    static constexpr size_t sk = schema::hash;
    static constexpr size_t pk = schema::tx;
    using link = linkage<pk, sub1(to_bits(pk))>; // reduced for prevout merge.
    using key = system::data_array<sk>;
    static constexpr size_t minsize =
        ////schema::bit +       // coinbase (merged into light)
        schema::size +          // light
        schema::size +          // heavy
        ////schema::bit +       // pruned (merged into heavy)
        sizeof(uint32_t) +      // locktime
        sizeof(uint32_t) +      // version
        schema::index +         // inputs count
        schema::index +         // outputs count
        schema::ins_ +          // first contiguous input (same link as point)
        schema::outs_;          // first contiguous output
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = link::size;
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 28u);
    static_assert(minrow == 64u);
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    bool operator==(const transaction&) const NOEXCEPT = default;
};

// blob
struct input
{
    static constexpr size_t sk = zero;
    static constexpr size_t pk = schema::put;
    using link = linkage<pk, to_bits(pk)>;
    static constexpr size_t minsize =
        one +                   // script size (variable)
        one;                    // witness size (variable)
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = max_size_t;
    static constexpr auto suffix = "input"_t;
    static_assert(minsize == 2u);
    static_assert(minrow == 2u);
    static_assert(link::size == 5u);
    bool operator==(const input&) const NOEXCEPT = default;
};

// blob
struct output
{
    static constexpr size_t sk = zero;
    static constexpr size_t pk = schema::put;
    using link = linkage<pk, sub1(to_bits(pk))>; // reduced for outs merge.
    static constexpr size_t minsize =
        schema::transaction::pk +   // parent->tx (address navigation)
        one +                       // value (variable)
        one;                        // script size (variable)
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = max_size_t;
    static constexpr auto suffix = "output"_t;
    static_assert(minsize == 6u);
    static_assert(minrow == 6u);
    static_assert(link::size == 5u);
    bool operator==(const output&) const NOEXCEPT = default;
};

// record multimap aggregate (point spine with sequence column)
struct ins
{
    static constexpr size_t pk = schema::ins_;
    using link = linkage<pk, to_bits(pk)>;
    using key = system::chain::point;
    static constexpr size_t sk = schema::hash + schema::index;
    static constexpr size_t minsize =
        zero;                   // empty row
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = sizeof(uint64_t);
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 0u);
    static_assert(minrow == 39u);
    static_assert(link::size == 4u);
    static_assert(cell == 8u);
    bool operator==(const ins&) const NOEXCEPT = default;
};

// ins sequence column
struct ins_sequence
{
    static constexpr size_t pk = ins::pk;
    using link = ins::link;
    static constexpr size_t minsize =
        sizeof(uint32_t) +      // sequence
        schema::input::pk +     // input->script|witness
        schema::transaction::pk;// parent->tx (spend navigation)
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr auto suffix = "sequence"_t;
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 13u);
    static_assert(minrow == 13u);
    static_assert(link::size == 4u);
    bool operator==(const ins_sequence&) const NOEXCEPT = default;
};

// record multimap spine (optional head, output script hash key)
struct address
{
    static constexpr size_t sk = zero;
    static constexpr size_t pk = schema::outs_;
    using link = linkage<pk, to_bits(pk)>;
    using key = keys::search<sk>;
    static constexpr size_t minsize =
        zero;                   // empty row
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = link::size;
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 0u);
    static_assert(minrow == 4u);
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    bool operator==(const address&) const NOEXCEPT = default;
};

// address column (output fk)
struct outs
{
    static constexpr size_t pk = schema::outs_;
    using link = linkage<pk, to_bits(pk)>;
    static constexpr size_t minsize =
        ////schema::bit +       // excluded (merged into output fk)
        schema::output::pk;
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr auto suffix = "outs"_t;
    static_assert(minsize == 5u);
    static_assert(minrow == 5u);
    static_assert(link::size == 4u);
    bool operator==(const outs&) const NOEXCEPT = default;
};

// slab arraymap
struct txs
{
    static constexpr size_t align = false;
    static constexpr size_t pk = schema::txs_;
    using link = linkage<pk, to_bits(pk)>;
    static constexpr size_t minsize =
        schema::size +          // light
        schema::size +          // heavy
        count_ +                // txs
        schema::transaction::pk;// coinbase tx
        ////schema::bit +       // is interval (merged into light)
        ////schema::bit +       // pruned (merged into heavy)
        ////0 | schema::hash +  // interval hash (each 2048th block)
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = max_size_t;
    static_assert(minsize == 12u);
    static_assert(minrow == 12u);
    static_assert(link::size == 5u);
    bool operator==(const txs&) const NOEXCEPT = default;
};

/// Index tables.
/// ---------------------------------------------------------------------------

// headmap (candidate and confirmed)
struct height
{
    static constexpr size_t pk = schema::header::pk;
    using link = schema::header::link;
    static constexpr size_t minsize =
        schema::header::pk;
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = sizeof(unsigned_type<link::size>);
    static constexpr auto suffix = "height"_t;
    static_assert(minsize == 3u);
    static_assert(minrow == 3u);
    static_assert(link::size == 3u);
    static_assert(cell == 4u);
    bool operator==(const height&) const NOEXCEPT = default;
};

// headmap (signed header fk by tx fk)
struct strong
{
    static constexpr size_t pk = schema::transaction::pk;
    using link = schema::transaction::link;
    using value = schema::header::link::integer;
    static constexpr size_t minsize =
        ////schema::bit +     // positive (merged bit into header::pk)
        schema::header::pk;
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = sizeof(value);
    static constexpr size_t cell = sizeof(value);
    static_assert(minsize == 3u);
    static_assert(minrow == 3u);
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    bool operator==(const strong&) const NOEXCEPT = default;
};

/// Cache tables.
/// ---------------------------------------------------------------------------

// array
TABLE_COLUMN(caches, ecdsa_correlate, one + count_ + schema::header::pk);
TABLE_COLUMN(caches, ecdsa_digest, system::hash_size);
TABLE_COLUMN(caches, ecdsa_compressed, system::ec_compressed_size);
TABLE_COLUMN(caches, ecdsa_signature, system::ec_signature_size);

// array
TABLE_COLUMN(caches, schnorr_correlate, schema::header::pk);
TABLE_COLUMN(caches, schnorr_digest, system::hash_size);
TABLE_COLUMN(caches, schnorr_xonly, system::ec_xonly_size);
TABLE_COLUMN(caches, schnorr_signature, system::ec_signature_size);

// array
struct scan_prefix
{
    static constexpr size_t pk = schema::outs::pk;
    using link = schema::outs::link;
    static constexpr size_t minsize = schema::prefix;
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr auto suffix = "prefix"_t;
    bool operator==(const scan_prefix&) const NOEXCEPT = default;
};

// array
TABLE_COLUMN(indexes, scan_correlate, schema::transaction::pk);
TABLE_COLUMN(indexes, scan_point, system::ec_compressed_size);
TABLE_COLUMN(indexes, scan_outputs, scan_prefix::pk + schema::index);

// array (same as scan_prefix)
using silent_prefix = scan_prefix;

// array
TABLE_COLUMN(caches, silent_correlate, schema::transaction::pk);
TABLE_COLUMN(caches, silent_sum, system::ec_compressed_size);
TABLE_COLUMN(caches, silent_hash, system::ec_secret_size);
TABLE_COLUMN(caches, silent_outputs, silent_prefix::pk + schema::index);

// array (same as candidate and confirmed)
using prevalid = height;

// headmap slab (envelope)
struct envelope
{
    static constexpr size_t pk = sizeof(uint16_t);
    using link = linkage<pk>;
    static constexpr size_t minsize = zero;
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = max_size_t;
    static constexpr size_t cell = max_size_t;
    static constexpr auto suffix = "envelope"_t;
    bool operator==(const envelope&) const NOEXCEPT = default;
};

// record hashmap
struct duplicate
{
    // This could be compressed to store fks once we start tx relay.
    static constexpr size_t pk = schema::dup;
    using link = linkage<pk, to_bits(pk)>;
    using key = system::chain::point;
    static constexpr size_t sk = schema::hash + schema::index;
    static constexpr size_t minsize =
        zero;
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = sizeof(uint64_t);
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 0u);
    static_assert(minrow == 39u);
    static_assert(link::size == 4u);
    static_assert(cell == 8u);
};

// record hashmap (duplicate of schema 4.0.42 and earlier)
struct duplicate_4_0_42
{
    static constexpr size_t pk = 3;
    using link = linkage<pk, to_bits(pk)>;
    using key = system::chain::point;
    static constexpr size_t sk = schema::hash + schema::index;
    static constexpr size_t minsize =
        zero;
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = sizeof(uint32_t);
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 0u);
    static_assert(minrow == 38u);
    static_assert(link::size == 3u);
    static_assert(cell == 4u);
};

// slab arraymap
struct prevout
{
    static constexpr size_t align = false;
    static constexpr size_t pk = schema::prevout_;
    using link = linkage<pk, to_bits(pk)>;
    static constexpr size_t minsize =
        ////schema::bit +         // coinbase (merged into transaction::pk).
        one +                     // conflict-count (variable)
        schema::transaction::pk + // prevout_tx
        one;                      // sequence (variable)
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = max_size_t;
    static_assert(minsize == 6u);
    static_assert(minrow == 6u);
    static_assert(link::size == 5u);
};

// headmap (values)
struct state
{
    static constexpr size_t pk = schema::block;
    using link = linkage<pk, to_bits(pk)>;
    using value = uint8_t;
    static constexpr size_t minsize =
        schema::code;
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = minsize;
    static_assert(minsize == 1u);
    static_assert(minrow == 1u);
    static_assert(link::size == 3u);
    static_assert(cell == 1u);
    bool operator==(const state&) const NOEXCEPT = default;
};

// record hashmap (sk:4), with transaction identifier word columns.
struct pool
{
    static constexpr size_t sk = schema::transaction::pk;
    static constexpr size_t pk = schema::pool_;
    using link = linkage<pk, to_bits(pk)>;
    using key = system::data_array<sk>;
    static constexpr size_t witness_lanes = 4;
    using witness_lane = unsigned_type<schema::hash / witness_lanes>;
    static constexpr size_t minsize =
        sizeof(uint32_t);       // time
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = link::size;
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 4u);
    static_assert(minrow == 12u);
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    static_assert(witness_lanes * sizeof(witness_lane) == schema::hash);
    bool operator==(const pool&) const NOEXCEPT = default;
};

// pool columns (records aligned with the pool spine).
TABLE_COLUMN(caches, pool_id0, sizeof(pool::witness_lane));
TABLE_COLUMN(caches, pool_id1, sizeof(pool::witness_lane));
TABLE_COLUMN(caches, pool_id2, sizeof(pool::witness_lane));
TABLE_COLUMN(caches, pool_id3, sizeof(pool::witness_lane));
static_assert(is_same_type<pool_id0::link, pool::link>);

// pool scan columns, word aligned (fee, size, sigops; spends, inputs).
TABLE_COLUMN(caches, pool_totals, sizeof(uint64_t) + two * sizeof(uint32_t));
TABLE_COLUMN(caches, pool_edges, schema::spends_ + sizeof(uint32_t));
static_assert(pool_totals::size == 16u);
static_assert(pool_edges::size == 8u);

// pool context columns, word aligned (flags, height, median time past).
TABLE_COLUMN(caches, pool_flags, sizeof(uint32_t));
TABLE_COLUMN(caches, pool_heights, sizeof(uint32_t));
TABLE_COLUMN(caches, pool_medians, sizeof(uint32_t));
static_assert(pool_flags::size == schema::flags);

// headmaps (values), indexed by pool link:
// state and label of row, and first input spending row.
struct pool_index
{
    static constexpr size_t pk = schema::pool_;
    using link = linkage<pk, to_bits(pk)>;
    using value = uint32_t;
    static constexpr size_t minsize = sizeof(value);
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = minsize;
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    bool operator==(const pool_index&) const NOEXCEPT = default;
};

// record hashmap (sk:0), records aligned by link with the pool.
struct wtxid
{
    static constexpr size_t sk = zero;
    static constexpr size_t pk = schema::pool_;
    using link = linkage<pk, to_bits(pk)>;
    using key = keys::search<sk>;
    static constexpr size_t minsize =
        zero;                   // empty row
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = link::size;
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 0u);
    static_assert(minrow == 4u);
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    bool operator==(const wtxid&) const NOEXCEPT = default;
};
static_assert(is_same_type<wtxid::link, pool::link>);

// record nomap
struct spends
{
    static constexpr size_t pk = schema::spends_;
    using link = linkage<pk, to_bits(pk)>;
    static constexpr size_t minsize =
        schema::transaction::pk;// parent->tx|coinbase
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr auto suffix = "spends"_t;
    static_assert(minsize == 4u);
    static_assert(minrow == 4u);
    static_assert(link::size == 4u);
    bool operator==(const spends&) const NOEXCEPT = default;
};

// headmaps (values), indexed by spends link: pool row spent by input, next
// input spending same row, and next input spending same point.
struct spends_index
{
    static constexpr size_t pk = schema::spends_;
    using link = linkage<pk, to_bits(pk)>;
    using value = uint32_t;
    static constexpr size_t minsize = sizeof(value);
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = minsize;
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    bool operator==(const spends_index&) const NOEXCEPT = default;
};
static_assert(is_same_type<spends::link, pool::link>);

// record hashmap (sk:4), of keys in sequence.
struct rig
{
    static constexpr size_t sk = sizeof(uint32_t);
    static constexpr size_t pk = schema::rig_;
    using link = linkage<pk, to_bits(pk)>;
    using key = system::data_array<sk>;
    static constexpr size_t extranonce = 16;
    static constexpr size_t client = 31;
    static constexpr size_t address = 16;
    static constexpr size_t minsize =
        sizeof(uint32_t) +      // rejected
        sizeof(uint32_t) +      // connected
        one +                   // active
        one +                   // flags
        one +                   // extranonce size
        extranonce +
        client +
        address +
        sizeof(uint16_t);       // port
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = link::size;
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 76u);
    static_assert(minrow == 84u);
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    bool operator==(const rig&) const NOEXCEPT = default;
};

// record hashmap (sk:8), of keys in sequence.
struct worker
{
    static constexpr size_t sk = sizeof(uint64_t);
    static constexpr size_t pk = schema::worker_;
    using link = linkage<pk, to_bits(pk)>;
    using key = system::data_array<sk>;
    static constexpr size_t name = 64;
    static constexpr size_t minsize =
        schema::rig::sk +       // rig key
        schema::hash +          // payout script hash
        name;
    static constexpr size_t minrow = pk + sk + minsize;
    static constexpr size_t size = minsize;
    static constexpr size_t cell = link::size;
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 100u);
    static_assert(minrow == 112u);
    static_assert(link::size == 4u);
    static_assert(cell == 4u);
    bool operator==(const worker&) const NOEXCEPT = default;
};

// record nomap
struct share
{
    static constexpr size_t pk = schema::share_;
    using link = linkage<pk, to_bits(pk)>;
    static constexpr size_t minsize =
        schema::worker::sk +    // worker key
        sizeof(uint32_t) +      // target
        sizeof(uint32_t) +      // time
        one +                   // outcome
        schema::header::pk;     // header_fk
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr auto suffix = "share"_t;
    static_assert(minsize == 20u);
    static_assert(minrow == 20u);
    static_assert(link::size == 4u);
    bool operator==(const share&) const NOEXCEPT = default;
};

/// Optional tables.
/// ---------------------------------------------------------------------------

// record arraymap
struct filter_bk
{
    static constexpr size_t align = false;
    static constexpr size_t pk = schema::header::pk;
    using link = linkage<pk, to_bits(pk)>;
    static constexpr size_t minsize =
        schema::hash +
        schema::hash;
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = minsize;
    static constexpr link count() NOEXCEPT { return 1; }
    static_assert(minsize == 64u);
    static_assert(minrow == 64u);
    static_assert(link::size == 3u);
};

// slab arraymap
struct filter_tx
{
    static constexpr size_t align = false;
    static constexpr size_t pk = schema::filter_;
    using link = linkage<pk, to_bits(pk)>;
    static constexpr size_t minsize =
        one;
    static constexpr size_t minrow = minsize;
    static constexpr size_t size = max_size_t;
    static inline link count() NOEXCEPT;
    static_assert(minsize == 1u);
    static_assert(minrow == 1u);
    static_assert(link::size == 5u);
};

} // namespace schema
} // namespace database
} // namespace libbitcoin

#undef TABLE_COLUMN

#endif
