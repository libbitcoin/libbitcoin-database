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
#ifndef LIBBITCOIN_DATABASE_QUERY_EXTENT_IPP
#define LIBBITCOIN_DATABASE_QUERY_EXTENT_IPP

#include <numeric>
#include <bitcoin/database/define.hpp>

#define DEFINE_SIZES(name) \
TEMPLATE \
size_t CLASS::name##_size() const NOEXCEPT \
{ \
return name##_head_size() + name##_body_size(); \
} \
TEMPLATE \
size_t CLASS::name##_head_size() const NOEXCEPT \
{ \
return store_.name.head_size(); \
} \
TEMPLATE \
size_t CLASS::name##_body_size() const NOEXCEPT \
{ \
    return store_.name.body_size(); \
}

#define DEFINE_BUCKETS(name) \
TEMPLATE \
size_t CLASS::name##_buckets() const NOEXCEPT \
{ \
    return store_.name.buckets(); \
}

#define DEFINE_HEADMAP_BUCKETS(name) \
TEMPLATE \
size_t CLASS::name##_buckets() const NOEXCEPT \
{ \
    return store_.name.count(); \
}

#define DEFINE_RECORDS(name) \
TEMPLATE \
size_t CLASS::name##_records() const NOEXCEPT \
{ \
    return store_.name.count(); \
}

namespace libbitcoin {
namespace database {

// Store extent.
// ----------------------------------------------------------------------------

TEMPLATE
size_t CLASS::store_size() const NOEXCEPT
{
    return store_body_size() + store_head_size();
}

TEMPLATE
size_t CLASS::archive_size() const NOEXCEPT
{
    return archive_body_size() + archive_head_size();
}

TEMPLATE
size_t CLASS::archive_body_size() const NOEXCEPT
{
    return header_body_size()
        + output_body_size()
        + input_body_size()
        + ins_body_size()
        + outs_body_size()
        + txs_body_size()
        + tx_body_size();
}

TEMPLATE
size_t CLASS::store_body_size() const NOEXCEPT
{
    return archive_body_size()
        + candidate_body_size()
        + confirmed_body_size()
        + strong_body_size()
        + scan_body_size()
        + scan_prefix_body_size()
        + ecdsa0_body_size()
        + ecdsa1_body_size()
        + schnorr0_body_size()
        + schnorr1_body_size()
        + silent0_body_size()
        + silent1_body_size()
        + silent0_prefix_body_size()
        + silent1_prefix_body_size()
        + duplicate_body_size()
        + prevalid0_body_size()
        + prevalid1_body_size()
        + presilent0_body_size()
        + presilent1_body_size()
        + prevout_body_size()
        + state_body_size()
        + pool_body_size()
        + spends_body_size()
        + wtxid_body_size()
        + rig_body_size()
        + worker_body_size()
        + share_body_size()
        + filter_bk_body_size()
        + filter_tx_body_size();
}

TEMPLATE
size_t CLASS::archive_head_size() const NOEXCEPT
{
    return header_head_size()
        + output_head_size()
        + input_head_size()
        + ins_head_size()
        + outs_head_size()
        + txs_head_size()
        + tx_head_size();
}

TEMPLATE
size_t CLASS::store_head_size() const NOEXCEPT
{
    return archive_head_size()
        + candidate_head_size()
        + confirmed_head_size()
        + strong_head_size()
        + scan_head_size()
        + scan_prefix_head_size()
        + ecdsa0_head_size()
        + ecdsa1_head_size()
        + schnorr0_head_size()
        + schnorr1_head_size()
        + silent0_head_size()
        + silent1_head_size()
        + silent0_prefix_head_size()
        + silent1_prefix_head_size()
        + duplicate_head_size()
        + prevalid0_head_size()
        + prevalid1_head_size()
        + presilent0_head_size()
        + presilent1_head_size()
        + prevout_head_size()
        + state_head_size()
        + pool_head_size()
        + spends_head_size()
        + wtxid_head_size()
        + rig_head_size()
        + worker_head_size()
        + share_head_size()
        + filter_bk_head_size()
        + filter_tx_head_size();
}

// Sizes.
// ----------------------------------------------------------------------------

DEFINE_SIZES(header)
DEFINE_SIZES(output)
DEFINE_SIZES(input)
DEFINE_SIZES(ins)
DEFINE_SIZES(outs)
DEFINE_SIZES(txs)
DEFINE_SIZES(tx)

DEFINE_SIZES(candidate)
DEFINE_SIZES(confirmed)
DEFINE_SIZES(strong)
DEFINE_SIZES(scan)
DEFINE_SIZES(scan_prefix)
DEFINE_SIZES(ecdsa0)
DEFINE_SIZES(ecdsa1)
DEFINE_SIZES(schnorr0)
DEFINE_SIZES(schnorr1)
DEFINE_SIZES(silent0)
DEFINE_SIZES(silent1)
DEFINE_SIZES(silent0_prefix)
DEFINE_SIZES(silent1_prefix)
DEFINE_SIZES(duplicate)
DEFINE_SIZES(prevalid0)
DEFINE_SIZES(prevalid1)
DEFINE_SIZES(presilent0)
DEFINE_SIZES(presilent1)
DEFINE_SIZES(prevout)
DEFINE_SIZES(state)
DEFINE_SIZES(pool)
DEFINE_SIZES(spends)
DEFINE_SIZES(wtxid)
DEFINE_SIZES(rig)
DEFINE_SIZES(worker)
DEFINE_SIZES(share)
DEFINE_SIZES(filter_bk)
DEFINE_SIZES(filter_tx)

// Buckets (hashmap + arraymap + headmap).
// ----------------------------------------------------------------------------

DEFINE_BUCKETS(header)
DEFINE_BUCKETS(ins)
DEFINE_BUCKETS(outs)
DEFINE_BUCKETS(txs)
DEFINE_BUCKETS(tx)

DEFINE_HEADMAP_BUCKETS(candidate)
DEFINE_HEADMAP_BUCKETS(confirmed)
DEFINE_HEADMAP_BUCKETS(strong)
DEFINE_BUCKETS(scan)
DEFINE_HEADMAP_BUCKETS(state)
DEFINE_BUCKETS(duplicate)
DEFINE_BUCKETS(prevout)
DEFINE_BUCKETS(pool)
DEFINE_BUCKETS(wtxid)
DEFINE_BUCKETS(rig)
DEFINE_BUCKETS(worker)
DEFINE_BUCKETS(filter_bk)
DEFINE_BUCKETS(filter_tx)

// Records (arrays).
// ----------------------------------------------------------------------------

DEFINE_RECORDS(header)
DEFINE_RECORDS(ins)
DEFINE_RECORDS(outs)
DEFINE_RECORDS(tx)

DEFINE_RECORDS(scan)
DEFINE_RECORDS(scan_prefix)
DEFINE_RECORDS(ecdsa0)
DEFINE_RECORDS(ecdsa1)
DEFINE_RECORDS(schnorr0)
DEFINE_RECORDS(schnorr1)
DEFINE_RECORDS(silent0)
DEFINE_RECORDS(silent1)
DEFINE_RECORDS(silent0_prefix)
DEFINE_RECORDS(silent1_prefix)
DEFINE_RECORDS(duplicate)
DEFINE_RECORDS(prevalid0)
DEFINE_RECORDS(prevalid1)
DEFINE_RECORDS(presilent0)
DEFINE_RECORDS(presilent1)
DEFINE_RECORDS(pool)
DEFINE_RECORDS(spends)
DEFINE_RECORDS(wtxid)
DEFINE_RECORDS(rig)
DEFINE_RECORDS(worker)
DEFINE_RECORDS(share)
DEFINE_RECORDS(filter_bk)

// Counters (archive slabs).
// ----------------------------------------------------------------------------
// Also txs, ins and outs, but these can be derived instead
// of counted. txs elements equivalent to header_records,
// ins elements is inputs, outs elements is outputs.

TEMPLATE
size_t CLASS::input_count(const tx_link& link) const NOEXCEPT
{
    table::transaction::get_put_counts tx{};
    if (!store_.tx.get(link, tx))
        return {};

    return tx.ins_count;
}

TEMPLATE
size_t CLASS::output_count(const tx_link& link) const NOEXCEPT
{
    table::transaction::get_put_counts tx{};
    if (!store_.tx.get(link, tx))
        return {};

    return tx.outs_count;
}

TEMPLATE
counts CLASS::put_counts(const tx_link& link) const NOEXCEPT
{
    table::transaction::get_put_counts tx{};
    if (!store_.tx.get(link, tx))
        return {};

    return { tx.ins_count, tx.outs_count };
}

TEMPLATE
size_t CLASS::input_count(const tx_links& txs) const NOEXCEPT
{
    constexpr auto parallel = poolstl::execution::par;
    const auto fn = [this](auto tx) NOEXCEPT { return input_count(tx); };
    return std::reduce(parallel, txs.cbegin(), txs.cend(), zero, fn);
}

TEMPLATE
size_t CLASS::output_count(const tx_links& txs) const NOEXCEPT
{
    constexpr auto parallel = poolstl::execution::par;
    const auto fn = [this](auto tx) NOEXCEPT { return output_count(tx); };
    return std::reduce(parallel, txs.cbegin(), txs.cend(), zero, fn);
}

TEMPLATE
counts CLASS::put_counts(const tx_links& txs) const NOEXCEPT
{
    return { input_count(txs), output_count(txs) };
}

TEMPLATE
bool CLASS::address_enabled() const NOEXCEPT
{
    // The optional outs head is the address search enablement.
    return store_.outs.enabled();
}

TEMPLATE
bool CLASS::filter_enabled() const NOEXCEPT
{
    return store_.get_envelope().provide_filters;
}

TEMPLATE
bool CLASS::silent_enabled() const NOEXCEPT
{
    return store_.get_envelope().silent_start_height != max_uint32;
}

TEMPLATE
size_t CLASS::silent_start_height() const NOEXCEPT
{
    return store_.get_envelope().silent_start_height;
}

// A block is indexed from the start height once taproot is active.
TEMPLATE
bool CLASS::is_silent(const context& ctx) const NOEXCEPT
{
    return ctx.height >= silent_start_height() &&
        ctx.is_enabled(system::chain::flags::bip341_rule);
}

TEMPLATE
bool CLASS::is_silent(const header_link& link, size_t height) const NOEXCEPT
{
    context ctx{};
    return height >= silent_start_height() && get_context(ctx, link) &&
        is_silent(ctx);
}

} // namespace database
} // namespace libbitcoin

#undef DEFINE_SIZES
#undef DEFINE_BUCKETS
#undef DEFINE_RECORDS

#endif
