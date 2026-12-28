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
#ifndef LIBBITCOIN_DATABASE_QUERY_NAVIGATE_REVERSE_IPP
#define LIBBITCOIN_DATABASE_QUERY_NAVIGATE_REVERSE_IPP

#include <atomic>
#include <ranges>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// block->block[parent]
// ----------------------------------------------------------------------------
// Presumed to guarantee consistency as headers are not duplicated by node.

TEMPLATE
header_link CLASS::to_parent(const header_link& link) const NOEXCEPT
{
    table::header::get_parent_fk header{};
    if (!store_.header.get(link, header))
        return {};

    // Terminal implies genesis (no parent).
    return header.parent_fk;
}

TEMPLATE
header_link CLASS::to_candidate_child(const header_link& link) const NOEXCEPT
{
    size_t height{};
    if (!get_height(height, link))
        return {};

    const auto child = to_candidate(add1(height));
    return (to_parent(child) == link) ? child : header_link{};
}

TEMPLATE
header_link CLASS::to_confirmed_child(const header_link& link) const NOEXCEPT
{
    size_t height{};
    if (!get_height(height, link))
        return {};

    const auto child = to_confirmed(add1(height));
    return (to_parent(child) == link) ? child : header_link{};
}

// address->outputs[receivers]
// ----------------------------------------------------------------------------
// Can be multiple spenders of same output (due to conflicts) and multiple
// instances of output under distinct links (due to tx dups).

TEMPLATE
code CLASS::to_touched_txs(tx_links& out,
    const output_links& outputs) const NOEXCEPT
{
    const stopper cancel{};
    return to_touched_txs(cancel, out, outputs);
}

TEMPLATE
code CLASS::to_touched_txs(const stopper& cancel, tx_links& out,
    const output_links& outputs) const NOEXCEPT
{
    tx_links parents{};
    parents.reserve(outputs.size());
    for (const auto& output: outputs)
    {
        if (cancel)
            return error::query_canceled;

        if (const auto tx = to_output_tx(output); tx.is_terminal())
            return error::integrity;
        else
            parents.push_back(tx);
    }

    return to_touched_txs(cancel, out, outputs, parents, false);
}

TEMPLATE
code CLASS::to_touched_txs(const stopper& cancel, tx_links& out,
    const output_links& outputs, const tx_links& parents,
    bool turbo) const NOEXCEPT
{
    BC_ASSERT(outputs.size() == parents.size());
    using namespace system;
    stopper fail{};

    // Each output resolves to its parent tx followed by its spending txs.
    // Orders are reversed due to expected tx_links reversal, for faster sort.
    const auto push = [&](tx_links& txs, size_t first, size_t last) NOEXCEPT
    {
        for (auto index = last; index > first; --index)
        {
            if (cancel || fail)
                return;

            const tx_link parent{ parents.at(sub1(index)) };
            const output_link output{ outputs.at(sub1(index)) };
            txs.push_back(parent);

            const auto spenders = to_output_spenders(parent, output);
            for (const auto& input: std::views::reverse(spenders))
            {
                const auto tx = to_input_tx(input);
                if (tx.is_terminal())
                {
                    fail = true;
                    return;
                }

                txs.push_back(tx);
            }
        }
    };

    out.clear();
    out.reserve(two * outputs.size());

    // Outputs of two ranges or fewer are resolved without tasks.
    const auto ranges = ceilinged_divide(outputs.size(), parallel_floor);
    const auto parallel = turbo && ranges > two;
    std::vector<tx_links> touched(parallel ? ranges : zero);
    if (parallel)
    {
        std::vector<size_t> starts(ranges);
        std::iota(starts.begin(), starts.end(), zero);
        std::for_each(poolstl::execution::par, starts.cbegin(), starts.cend(),
            [&](size_t range) NOEXCEPT
            {
                const auto first = range * parallel_floor;
                const auto last = std::min(outputs.size(),
                    first + parallel_floor);

                push(touched.at(range), first, last);
            });
    }
    else
    {
        push(out, zero, outputs.size());
    }

    if (fail)
        return error::integrity;

    if (cancel)
        return error::query_canceled;

    for (const auto& txs: std::views::reverse(touched))
        out.insert(out.end(), txs.begin(), txs.end());

    return error::success;
}

TEMPLATE
code CLASS::to_address_outputs(const stopper& cancel, outs_link& cursor,
    output_links& out, const hash_digest& key, size_t limit) const NOEXCEPT
{
    tx_links parents{};
    return to_address_outputs(cancel, cursor, out, parents, key, limit);
}

TEMPLATE
code CLASS::to_address_outputs(const stopper& cancel, outs_link& cursor,
    output_links& out, tx_links& parents, const hash_digest& key,
    size_t limit) const NOEXCEPT
{
    out.clear();
    parents.clear();
    if (!address_enabled())
        return error::table_disabled;

    if (is_zero(limit))
        limit = max_size_t;

    // Limit bounds candidates, verified following iterator disposal.
    // Iterator guards aggregate, so puts is read unguarded.
    code deferred{ error::success };
    output_links candidates{};
    auto found = cursor.is_terminal();
    const auto end = cursor;
    auto it = store_.outs.it({ key });
    for (cursor = it.get(); it; ++it)
    {
        if (cancel)
            return error::query_canceled;

        if (it.get() == end)
        {
            found = true;
            break;
        }

        // TODO: co-bucket rows consume the limit, so a collision with a large
        // TODO: address truncates an unrelated small one.
        if (is_zero(limit--))
        {
            deferred = error::depth_limited;
            break;
        }

        table::outs::get_output put{};
        if (!store_.outs.puts.get_raw(*it, put))
            return error::integrity;

        candidates.push_back(put.out_fk);
    }

    it.reset();
    if (!deferred && !found)
        deferred = error::invalid_cursor;

    // Verify candidates by hashing their scripts in place.
    // Parallelizable, though marshalling may exceed the benefit even if cold.
    const auto ptr = store_.output.get_memory();
    table::output::match_script_hash output{ {}, key };
    for (const auto& candidate: candidates)
    {
        if (cancel)
            return error::query_canceled;

        if (!store_.output.raw(ptr, candidate, output))
            return error::integrity;

        if (output.match)
        {
            out.push_back(candidate);
            parents.push_back(output.parent_fk);
        }
    }

    return deferred;
}

// input|output|prevout->tx[parent]
// ----------------------------------------------------------------------------

TEMPLATE
tx_link CLASS::to_input_tx(const ins_link& link) const NOEXCEPT
{
    table::ins_sequence::get_parent ins{};
    if (!store_.ins.sequence.get(link, ins))
        return {};

    return ins.parent_fk;
}

TEMPLATE
tx_link CLASS::to_output_tx(const output_link& link) const NOEXCEPT
{
    table::output::get_parent out{};
    if (!store_.output.get(link, out))
        return {};

    return out.parent_fk;
}

TEMPLATE
tx_link CLASS::to_prevout_tx(const ins_link& link) const NOEXCEPT
{
    return to_tx(get_point_hash(link));
}

// output->inputs[spenders]
// ----------------------------------------------------------------------------
// get_spenders(point) is deduped, but to_spenders(output) is not, it returns
// links to ALL spenders of output including duplicates and double spends.
// Allows result to be navigated via to_block() to find any strong spend.

TEMPLATE
ins_links CLASS::to_spenders(const output_link& link) const NOEXCEPT
{
    table::output::get_parent out{};
    if (!store_.output.get(link, out))
        return {};

    // This results in two reads to the tx table, so could be optimized.
    return to_spenders(out.parent_fk, to_output_index(out.parent_fk, link));
}

TEMPLATE
ins_links CLASS::to_spenders(const tx_link& output_tx,
    uint32_t output_index) const NOEXCEPT
{
    return to_spenders(get_tx_key(output_tx), output_index);
}

TEMPLATE
ins_links CLASS::to_output_spenders(const tx_link& output_tx,
    const output_link& link) const NOEXCEPT
{
    return to_spenders(output_tx, to_output_index(output_tx, link));
}

TEMPLATE
ins_links CLASS::to_spenders(const hash_digest& point_hash,
    uint32_t output_index) const NOEXCEPT
{
    return to_spenders({ point_hash, output_index });
}

TEMPLATE
ins_links CLASS::to_spenders(const point& point) const NOEXCEPT
{
    // Avoid returning spend links for coinbase inputs (not spenders).
    if (point.is_null())
        return {};

    ins_links points{};
    for (auto it = store_.ins.it(point); it; ++it)
        points.push_back(*it);

    return points;
}

// tx.hash->txs (all instances of same tx by hash)
// ----------------------------------------------------------------------------

TEMPLATE
tx_links CLASS::to_duplicates(const hash_digest& tx_hash) const NOEXCEPT
{
    tx_links out{};
    for (auto it = store_.tx.it(tx_hash); it; ++it)
        out.push_back(*it);

    return out;
}

// tx->block[strong]
// ----------------------------------------------------------------------------
// protected (logically hazardous)

// to_block() is ONLY association from tx link to its associating block.
// Terminal when link is not of associated instance of "same" transaction. Tx
// links in txs association are always consistent with strong association, as
// strong is set using txs links.

TEMPLATE
header_link CLASS::to_block(const tx_link& link) const NOEXCEPT
{
    const auto strong = store_.strong.at(link);
    if (!table::strong::positive(strong))
        return {};

    return table::strong::header_fk(strong);
}

TEMPLATE
header_link CLASS::to_block(const memory& strong,
    const tx_link& link) const NOEXCEPT
{
    const auto value = store_.strong.at(strong, link);
    if (!table::strong::positive(value))
        return {};

    return table::strong::header_fk(value);
}

// utilities
// ----------------------------------------------------------------------------
// protected (presumed to not be externally useful)

TEMPLATE
uint32_t CLASS::to_input_index(const tx_link& parent_fk,
    const ins_link& point_fk) const NOEXCEPT
{
    uint32_t index{};
    for (const auto& in_fk: to_points(parent_fk))
    {
        if (in_fk == point_fk) return index;
        ++index;
    }

    return point::null_index;
}

TEMPLATE
uint32_t CLASS::to_output_index(const tx_link& parent_fk,
    const output_link& output_fk) const NOEXCEPT
{
    uint32_t index{};
    for (const auto& out_fk: to_outputs(parent_fk))
    {
        if (out_fk == output_fk) return index;
        ++index;
    }

    return point::null_index;
}

} // namespace database
} // namespace libbitcoin

#endif
