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
#ifndef LIBBITCOIN_DATABASE_QUERY_ARCHIVE_WIRE_WRITER_IPP
#define LIBBITCOIN_DATABASE_QUERY_ARCHIVE_WIRE_WRITER_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// set transaction_view
// ----------------------------------------------------------------------------
// Only multitable write query (except initialize/genesis). Caller holds
// transactor and all table accessors, with all table rows preallocated by block
// writer. No allocation may occur under accessors.

TEMPLATE
code CLASS::set_code(std::vector<point>& twins, const accessors& ptrs,
    const allocation& fks, const transaction_view& tx, bool bypass,
    bool prune) NOEXCEPT
{
    using namespace system;
    using ix = linkage<schema::index>;

    // View parser treats empty as invalid, so there is no empty state.
    // Condition should never be hit (deserialization fails).
    if (!tx.is_valid())
        return error::tx_empty;

    const auto inputs = possible_narrow_cast<ix::integer>(tx.inputs());
    const auto outputs = possible_narrow_cast<ix::integer>(tx.outputs());
    const auto coinbase = tx.is_coinbase();

    // Contiguously store inputs (preallocated).
    if (!store_.input.put(ptrs.input, fks.in_fk,
        table::input::put_view{ {}, tx, prune }))
        return error::tx_input_put;

    // Contiguously store outputs (preallocated).
    if (!store_.output.put(ptrs.output, fks.out_fk,
        table::output::put_view{ {}, fks.tx_fk, tx }))
        return error::tx_output_put;

    // Contiguously store input links (preallocated, rows shared with points).
    // Point elements set into same rows following tx set, below.
    // Caller's ins accessor guards raw sequence writes against remap.
    if (!store_.ins.sequence.put(fks.ins_fk,
        table::ins_sequence::put_view{ {}, fks.in_fk, fks.tx_fk, tx, prune }))
        return error::tx_ins_put;

    // Contiguously store output links (preallocated, rows shared with address
    // spine). Caller's outs accessor guards against remap.
    if (!store_.outs.puts.put(fks.outs_fk,
        table::outs::put_view{ {}, fks.out_fk, tx }))
        return error::tx_outs_put;

    // Create tx record (preallocated).
    // Commit is deferred for point/address index consistency.
    if (!store_.tx.set(ptrs.tx, fks.tx_fk, tx.hash(false),
        table::transaction::put_view
        {
            {},
            tx,
            inputs,
            outputs,
            fks.ins_fk,
            fks.outs_fk,
            prune
        }))
    {
        return error::tx_tx_set;
    }

    auto ins_fk = fks.ins_fk;
    auto ins = tx.get_inputs_stream();
    read::bytes::fast isource{ ins };

    // Commit points (hashmap).
    if (coinbase)
    {
        // Should only be one input, but generalized anyway.
        for (size_t in{}; in < inputs; ++in)
        {
            // Should always be a null point - but could be invalid.
            if (!store_.ins.put(ptrs.ins, ins_fk++, chain::point(isource),
                table::ins_point::record{}))
                return error::tx_null_point_put;

            // Skip script and sequence.
            isource.skip_bytes(isource.read_size());
            isource.skip_bytes(sizeof(uint32_t));
        }
    }
    else
    {
        if (store_.is_dirty() || !bypass)
        {
            // Collect duplicates for deferred store in duplicate table.
            for (size_t in{}; in < inputs; ++in)
            {
                bool duplicate{};
                if (!store_.ins.put(duplicate, ptrs.ins, ins_fk++,
                    chain::point(isource), table::ins_point::record{}))
                    return error::tx_point_put;

                if (duplicate)
                {
                    isource.rewind_bytes(chain::point::serialized_size());
                    twins.push_back(chain::point(isource));
                }

                // Skip script and sequence.
                isource.skip_bytes(isource.read_size());
                isource.skip_bytes(sizeof(uint32_t));
            }
        }
        else
        {
            for (size_t in{}; in < inputs; ++in)
            {
                if (!store_.ins.put(ptrs.ins, ins_fk++, chain::point(isource),
                    table::ins_point::record{}))
                    return error::tx_point_put;

                // Skip script and sequence.
                isource.skip_bytes(isource.read_size());
                isource.skip_bytes(sizeof(uint32_t));
            }
        }
    }

    BC_ASSERT(isource);
    if (!isource)
        return error::tx_null_point_put;

    // Commit address index records (hashmap, rows shared with outs).
    if (address_enabled())
    {
        auto ad_fk = fks.outs_fk;
        auto outs = tx.get_outputs_stream();
        read::bytes::fast osource{ outs };

        for (size_t out{}; out < outputs; ++out)
        {
            osource.skip_bytes(sizeof(uint64_t));
            const auto bytes = osource.read_size();

            if (!store_.outs.commit(ptrs.outs, ad_fk++,
                { sha256_hash(osource.read_bytes(bytes)) }))
                return error::tx_address_put;
        }

        BC_ASSERT(osource);
        if (!osource)
            return error::tx_address_put;
    }

    // Commit tx to search (hashmap).
    const auto committed = store_.tx.commit(ptrs.tx, fks.tx_fk, tx.hash(false));
    return committed ? error::success : error::tx_tx_commit;
}

TEMPLATE
tx_link CLASS::to_pooled(const transaction_view& tx) const NOEXCEPT
{
    using namespace system;

    // The same tx duplicates all of its points, so the first is sufficient.
    if (tx.is_coinbase())
        return {};

    auto ins = tx.get_inputs_stream();
    read::bytes::fast isource{ ins };
    if (!store_.ins.exists(chain::point(isource)))
        return {};

    // One tx with distinct witnesses can both validate unconfirmed, so guard.
    for (const auto& link: to_duplicates(tx.hash(false)))
        if (is_witness_match(link, tx))
            return link;

    return {};
}

// set txs from block
// ----------------------------------------------------------------------------
// Sets only txs of block with header/context already archived. Block MUST be
// kept in scope until all transactions are written. ~block() releases all
// memory for parts of itself, due to custom allocator.

TEMPLATE
code CLASS::set_code(const block_view& block, bool strong, bool bypass,
    bool prune) NOEXCEPT
{
    header_link unused{};
    return set_code(unused, block, strong, bypass, prune);
}

TEMPLATE
code CLASS::set_code(header_link& out_fk, const block_view& block,
    bool strong, bool bypass, bool prune) NOEXCEPT
{
    out_fk = to_header(block.hash());
    if (out_fk.is_terminal())
        return error::txs_header;

    size_t height{};
    if (!get_height(height, out_fk))
        return error::txs_height;

    return set_code(block, out_fk, strong, bypass, height, prune);
}

TEMPLATE
code CLASS::set_code(const block_view& block, const header_link& key,
    bool strong, bool bypass, size_t height, bool prune) NOEXCEPT
{
    using namespace system;
    using in_t = input_link::integer;
    using out_t = output_link::integer;
    using ins_t = ins_link::integer;
    using outs_t = outs_link::integer;

    if (key.is_terminal())
        return error::txs_header;

    auto txs = block.transactions();
    if (is_zero(txs))
        return error::txs_empty;

    // Sum full block allocation for each table from cached view metadata.
    // Output rows are parent fk prefixed (see table::output::put_view).
    size_t points{};
    size_t outputs{};
    size_t input_bytes{};
    size_t output_bytes{};
    const auto pooling = store_.is_pooling();
    const auto& views = block.views();
    tx_links links(txs, tx_link::terminal);
    auto it = links.begin();
    for (const auto& tx: views)
    {
        if (pooling)
            *it = to_pooled(tx);

        if (*it++ != tx_link::terminal)
        {
            --txs;
            continue;
        }

        points += tx.inputs();
        outputs += tx.outputs();
        input_bytes += tx.input_table_size(prune && !tx.is_coinbase());
        output_bytes += tx.outputs() * tx_link::size + tx.output_table_size();
    }

    // Optional hash, only has value on height intervals.
    auto interval = create_interval(key, height);
    
    using count = linkage<schema::count_>::integer;
    const auto light = block.serialized_size(false);
    const auto heavy = block.serialized_size(true);

    // ========================================================================
    const auto scope = get_transactor();

    // Allocate all block rows for each table (one allocation lock each).
    allocation start{};
    const auto abandon = [&](const code& ec) NOEXCEPT
    {
        store_.tx.abandon(start.tx_fk, possible_narrow_cast<count>(txs));
        store_.input.abandon(start.in_fk,
            possible_narrow_cast<in_t>(input_bytes));
        store_.output.abandon(start.out_fk,
            possible_narrow_cast<out_t>(output_bytes));
        store_.ins.abandon(start.ins_fk, possible_narrow_cast<ins_t>(points));
        store_.outs.abandon(start.outs_fk,
            possible_narrow_cast<outs_t>(outputs));
        return ec;
    };

    start.tx_fk = store_.tx.allocate(possible_narrow_cast<count>(txs));
    if (start.tx_fk.is_terminal())
        return error::tx_tx_allocate;

    start.in_fk = store_.input.allocate(
        possible_narrow_cast<in_t>(input_bytes));
    if (start.in_fk.is_terminal())
        return abandon(error::tx_input_put);

    start.out_fk = store_.output.allocate(
        possible_narrow_cast<out_t>(output_bytes));
    if (start.out_fk.is_terminal())
        return abandon(error::tx_output_put);

    start.ins_fk = store_.ins.allocate(
        possible_narrow_cast<ins_t>(points));
    if (start.ins_fk.is_terminal())
        return abandon(error::tx_ins_put);

    start.outs_fk = store_.outs.allocate(
        possible_narrow_cast<outs_t>(outputs));
    if (start.outs_fk.is_terminal())
        return abandon(error::tx_outs_put);

    auto fks = start;

    // Guard all tables against remap for duration of block write.
    // No table may be allocated while any of these accessors are held.
    accessors ptrs{};
    ptrs.tx = store_.tx.get_memory();
    ptrs.ins = store_.ins.get_memory();
    ptrs.outs = address_enabled() ? store_.outs.get_memory() :
        store_.outs.template get_memory<one>();
    ptrs.input  = store_.input.get_memory();
    ptrs.output = store_.output.get_memory();

    if (!ptrs.input ||
        !ptrs.output ||
        !ptrs.ins ||
        !ptrs.outs ||
        !ptrs.tx)
        return abandon(error::unloaded_file);

    // Write all txs into their preallocated rows (write order preserved).
    code ec{};
    std::vector<point> twins{};
    it = links.begin();
    for (const auto& tx: views)
    {
        if (*it == tx_link::terminal)
        {
            const auto pruned = prune && !tx.is_coinbase();
            if ((ec = set_code(twins, ptrs, fks, tx, bypass, pruned)))
                return abandon(ec);

            const auto in_bytes = tx.input_table_size(pruned);

            // Output rows are parent fk prefixed (see table::output::put_view).
            const auto out_bytes = tx.outputs() * tx_link::size +
                tx.output_table_size();

            *it = fks.tx_fk++;
            fks.ins_fk  += possible_narrow_cast<ins_t>(tx.inputs());
            fks.outs_fk += possible_narrow_cast<outs_t>(tx.outputs());
            fks.in_fk   += possible_narrow_cast<in_t>(in_bytes);
            fks.out_fk  += possible_narrow_cast<out_t>(out_bytes);
        }

        ++it;
    }

    // Release all accessors (subsequent writes allocate).
    ptrs.tx.reset();
    ptrs.ins.reset();
    ptrs.outs.reset();
    ptrs.input.reset();
    ptrs.output.reset();

    // As few duplicates are expected, duplicate domain is only 2^16.
    // Return of tx_duplicate_put implies link domain has overflowed.
    for (const auto& twin: twins)
        if (!store_.duplicate.exists(twin))
            if (!store_.duplicate.put(twin, table::duplicate::record{}))
                return error::tx_duplicate_put;

    const auto pruned = prune && std::any_of(views.begin(), views.end(),
        [](const auto& tx) NOEXCEPT { return !tx.is_coinbase(); });
    return set_txs(key, std::move(links), light, heavy, std::move(interval),
        strong, pruned);
    // ========================================================================
}

} // namespace database
} // namespace libbitcoin

#endif
