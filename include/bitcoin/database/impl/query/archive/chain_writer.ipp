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
#ifndef LIBBITCOIN_DATABASE_QUERY_ARCHIVE_CHAIN_WRITER_IPP
#define LIBBITCOIN_DATABASE_QUERY_ARCHIVE_CHAIN_WRITER_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {
    
// bool returns
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::set(const header& header, const chain_context& ctx,
    const uint256_t& work, bool milestone) NOEXCEPT
{
    return !set_code(header, ctx, work, milestone);
}

TEMPLATE
bool CLASS::set(const header& header, const context& ctx,
    const uint256_t& work, bool milestone) NOEXCEPT
{
    return !set_code(header, ctx, work, milestone);
}

TEMPLATE
bool CLASS::set(const block& block, const chain_context& ctx,
    const uint256_t& work, bool milestone, bool strong) NOEXCEPT
{
    return !set_code(block, ctx, work, milestone, strong);
}

TEMPLATE
bool CLASS::set(const block& block, const context& ctx,
    const uint256_t& work, bool milestone, bool strong) NOEXCEPT
{
    return !set_code(block, ctx, work, milestone, strong);
}

TEMPLATE
bool CLASS::set(const transaction& tx) NOEXCEPT
{
    return !set_code(tx);
}

TEMPLATE
bool CLASS::set(const block& block, bool strong, bool bypass,
    bool prune) NOEXCEPT
{
    // This sets only the txs of a block with header/context already archived.
    return !set_code(block, strong, bypass, prune);
}

// set transaction
// ----------------------------------------------------------------------------

TEMPLATE
code CLASS::set_code(const transaction& tx) NOEXCEPT
{
    tx_link unused{};
    return set_code(unused, tx);
}

TEMPLATE
code CLASS::set_code(tx_link& out_fk, const transaction& tx) NOEXCEPT
{
    bool unused{};
    return set_code(out_fk, unused, tx);
}

TEMPLATE
code CLASS::set_code(tx_link& out_fk, bool& pooled,
    const transaction& tx) NOEXCEPT
{
    pooled = false;
    if (store_.is_pooling())
    {
        if (out_fk = to_pooled(tx); !out_fk.is_terminal())
        {
            pooled = true;
            return error::success;
        }
    }

    constexpr auto txs = system::possible_narrow_cast<tx_link::integer>(one);

    // ========================================================================
    const auto scope = get_transactor();

    // Allocate tx record.
    if (out_fk = store_.tx.allocate(txs); out_fk.is_terminal())
        return error::tx_tx_allocate;

    const auto ec = set_code(out_fk, tx, false, false);
    if (ec)
        store_.tx.abandon(out_fk, txs);

    return ec;
    // ========================================================================
}

TEMPLATE
tx_link CLASS::to_pooled(const transaction& tx) const NOEXCEPT
{
    // The same tx duplicates all of its points, so the first is sufficient.
    if (tx.is_empty() || tx.is_coinbase() ||
        !store_.ins.exists(tx.inputs_ptr()->front()->point()))
        return {};

    // A duplicate with another witness is not the same tx for validation.
    for (const auto& link: to_duplicates(tx.get_hash(false)))
        if (is_witness_match(link, tx))
            return link;

    return {};
}

TEMPLATE
code CLASS::set_code(const tx_link& tx_fk, const transaction& tx,
    bool bypass, bool prune) NOEXCEPT
{
    // This is the only multitable write query (except initialize/genesis).

    if (tx.is_empty())
        return error::tx_empty;

    using namespace system;
    using ix = linkage<schema::index>;
    const auto& ins = tx.inputs_ptr();
    const auto& ous = tx.outputs_ptr();
    const auto inputs = possible_narrow_cast<ix::integer>(ins->size());
    const auto outputs = possible_narrow_cast<ix::integer>(ous->size());
    const auto coinbase = tx.is_coinbase();

    // Allocate contiguously and store inputs.
    input_link in_fk{};
    if (!store_.input.put_link(in_fk,
        table::input::put_ref{ {}, tx, prune }))
        return error::tx_input_put;

    // Allocate contiguously and store outputs.
    output_link out_fk{};
    if (!store_.output.put_link(out_fk,
        table::output::put_ref{ {}, tx_fk, tx }))
        return error::tx_output_put;

    ins_link ins_start{};
    outs_link outs_start{};
    const auto abandon = [&](const code& ec) NOEXCEPT
    {
        store_.ins.abandon(ins_start, inputs);
        store_.outs.abandon(outs_start, outputs);
        return ec;
    };

    // Allocate ins/point rows and contiguously store input links.
    // Point elements set into same rows following tx set, below.
    auto ins_fk = store_.ins.allocate(inputs);
    if (ins_fk.is_terminal())
        return error::tx_ins_put;

    ins_start = ins_fk;

    // Ins put is unguarded, the accessor guards its rows against remap.
    auto insert = store_.ins.get_memory();
    if (!insert || !store_.ins.sequence.put(ins_fk,
        table::ins_sequence::put_ref{ {}, in_fk, tx_fk, tx, prune }))
        return abandon(error::tx_ins_put);

    insert.reset();

    // Allocate outs/address rows and contiguously store output links.
    // Address spine elements committed into same rows, below.
    auto outs_fk = store_.outs.allocate(outputs);
    if (outs_fk.is_terminal())
        return abandon(error::tx_outs_put);

    outs_start = outs_fk;

    // Outs put is unguarded, the accessor guards its rows against remap.
    auto outsert = store_.outs.template get_memory<one>();
    if (!outsert || !store_.outs.puts.put(outs_fk,
        table::outs::put_ref{ {}, out_fk, tx }))
        return abandon(error::tx_outs_put);

    outsert.reset();

    // Create tx record.
    // Commit is deferred for point/address index consistency.
    if (!store_.tx.set(tx_fk, tx.get_hash(false), table::transaction::put_ref
    {
        {},
        tx,
        inputs,
        outputs,
        ins_fk,
        outs_fk,
        prune
    }))
    {
        return abandon(error::tx_tx_set);
    }

    // Commit points (hashmap).
    if (coinbase)
    {
        // Should only be one input, but generalized anyway.
        for (const auto& in: *ins)
            if (!store_.ins.put(ins_fk++, in->point(),
                table::ins_point::record{}))
                return abandon(error::tx_null_point_put);
    }
    else
    {
        // If dirty, must guard against duplicates. Dirty is caused by disk,
        // full, disorganized or reorganized block, and tx pooling. Set true at
        // runtime by any of these and in case of header table with multiple
        // rows at startup. disorg/reorg indicated by candidate pop. Must be set
        // after tx.set and before tx.commit, since searchable and produces
        // association to tx.link, and also integral part of tx.
        if (store_.is_dirty() || !bypass)
        {
            // Collect duplicates to store in duplicate table.
            std::vector<chain::point> twins{};
            auto ptr = store_.ins.get_memory();
            for (const auto& in: *ins)
            {
                bool duplicate{};
                if (!store_.ins.put(duplicate, ptr, ins_fk++, in->point(),
                    table::ins_point::record{}))
                    return abandon(error::tx_point_put);

                if (duplicate)
                    twins.push_back(in->point());
            }

            ptr.reset();

            for (const auto& twin: twins)
                if (!store_.duplicate.exists(twin))
                    if (!store_.duplicate.put(twin, table::duplicate::record{}))
                        return abandon(error::tx_duplicate_put);
        }
        else
        {
            auto ptr = store_.ins.get_memory();
            for (const auto& in: *ins)
                if (!store_.ins.put(ptr, ins_fk++, in->point(),
                    table::ins_point::record{}))
                    return abandon(error::tx_point_put);

            ptr.reset();
        }
    }

    // Commit address index records (hashmap, rows shared with outs).
    if (address_enabled())
    {
        auto ad_fk = outs_fk;
        const auto ptr = store_.outs.get_memory();
        for (const auto& output: *ous)
            if (!store_.outs.commit(ptr, ad_fk++, { output->script().hash() }))
                return abandon(error::tx_address_put);
    }

    // Commit tx to search (hashmap).
    // tx.get_hash() assumes cached or is not thread safe.
    const auto committed = store_.tx.commit(tx_fk, tx.get_hash(false));
    return committed ? error::success : abandon(error::tx_tx_commit);
}

// set header
// ----------------------------------------------------------------------------

TEMPLATE
code CLASS::set_code(const header& header, const context& ctx,
    const uint256_t& work, bool milestone) NOEXCEPT
{
    header_link unused{};
    return set_code(unused, header, ctx, work, milestone);
}

TEMPLATE
code CLASS::set_code(const header& header, const chain_context& ctx,
    const uint256_t& work, bool milestone) NOEXCEPT
{
    header_link unused{};
    return set_code(unused, header, ctx, work, milestone);
}

TEMPLATE
code CLASS::set_code(header_link& out_fk, const header& header,
    const chain_context& ctx, const uint256_t& work, bool milestone,
    bool compact) NOEXCEPT
{
    return set_code(out_fk, header, context::from(ctx), work, milestone,
        compact);
}

TEMPLATE
code CLASS::set_code(header_link& out_fk, const header& header,
    const context& ctx, const uint256_t& work, bool milestone,
    bool compact) NOEXCEPT
{
    // header.get_hash() assumes cached or is not thread safe.
    const auto& key = header.get_hash();

    if (!table::header::is_storable(work))
        return error::header_work;

    // Parent must be missing iff its hash is null.
    const auto& previous = header.previous_block_hash();
    const auto parent_fk = to_header(previous);
    if (parent_fk.is_terminal() != (previous == system::null_hash))
        return system::error::orphan_block;

    // Bypass states, and completion states that are not required.
    using namespace system;
    uint8_t flags{};
    if (milestone)
        flags = bit_or<uint8_t>(flags, block_state::milestoned);
    if (ctx.height <= store_.get_envelope().top_checkpoint.height())
        flags = bit_or<uint8_t>(flags, block_state::checkpointed);
    if (!is_silent(ctx))
        flags = bit_or<uint8_t>(flags, block_state::scanned);
    if (!filter_enabled())
        flags = bit_or<uint8_t>(flags, block_state::filtered);

    // ========================================================================
    const auto scope = get_transactor();

    // Clean single allocation failure (e.g. disk full).
    if (!store_.state.set(to_state(store_.header.count()),
        table::state::replace{ {}, flags }))
        return error::header_state_put;

    // Clean single allocation failure (e.g. disk full).
    out_fk = store_.header.set_link(key, table::header::put_ref
    {
        {},
        ctx,
        compact,
        parent_fk,
        header,
        work,
        table::header::to_uncommitted(header.bits())
    });

    if (out_fk.is_terminal())
        return error::header_put;

    // Commit row to scans and then to search.
    const auto ptr = store_.header.get_memory();
    const auto commit = to_header_commit(ptr, out_fk);
    if (is_null(commit))
        return error::header_put;

    commit->store(table::header::to_commit(header.bits()),
        std::memory_order_release);

    return store_.header.commit(ptr, out_fk, key) ? error::success :
        error::header_put;
    // ========================================================================
}

// set full block
// ----------------------------------------------------------------------------
// strong is set for checkpointed blocks only, as they are always strong chain.

TEMPLATE
code CLASS::set_code(const block& block, const context& ctx,
    const uint256_t& work, bool milestone, bool strong) NOEXCEPT
{
    header_link unused{};
    return set_code(unused, block, ctx, work, milestone, strong);
}

TEMPLATE
code CLASS::set_code(const block& block, const chain_context& ctx,
    const uint256_t& work, bool milestone, bool strong) NOEXCEPT
{
    header_link unused{};
    return set_code(unused, block, ctx, work, milestone, strong);
}

TEMPLATE
code CLASS::set_code(header_link& out_fk, const block& block,
    const chain_context& ctx, const uint256_t& work, bool milestone,
    bool strong) NOEXCEPT
{
    return set_code(out_fk, block, context::from(ctx), work, milestone,
        strong);
}

TEMPLATE
code CLASS::set_code(header_link& out_fk, const block& block,
    const context& ctx, const uint256_t& work, bool milestone,
    bool strong) NOEXCEPT
{
    const auto ec = set_code(out_fk, block.header(), ctx, work, milestone);
    return ec ? ec : set_code(block, out_fk, strong, strong || milestone,
        ctx.height);
}

// set txs from block
// ----------------------------------------------------------------------------
// Sets only txs of block with header/context already archived. Block MUST be
// kept in scope until all transactions are written. ~block() releases all
// memory for parts of itself, due to custom allocator.

TEMPLATE
code CLASS::set_code(const block& block, bool strong, bool bypass,
    bool prune) NOEXCEPT
{
    header_link unused{};
    return set_code(unused, block, strong, bypass, prune);
}

TEMPLATE
code CLASS::set_code(header_link& out_fk, const block& block, bool strong,
    bool bypass, bool prune) NOEXCEPT
{
    out_fk = to_header(block.get_hash());
    if (out_fk.is_terminal())
        return error::txs_header;

    size_t height{};
    if (!get_height(height, out_fk))
        return error::txs_height;

    return set_code(block, out_fk, strong, bypass, height, prune);
}

TEMPLATE
code CLASS::set_code(const block& block, const header_link& key,
    bool strong, bool bypass, size_t height, bool prune) NOEXCEPT
{
    using namespace system;
    if (key.is_terminal())
        return error::txs_header;

    auto txs = block.transactions();
    if (is_zero(txs))
        return error::txs_empty;

    tx_links links(txs, tx_link::terminal);
    if (store_.is_pooling())
    {
        auto it = links.begin();
        for (const auto& tx: *block.transactions_ptr())
            if (*it = to_pooled(*tx); *it++ != tx_link::terminal)
                --txs;
    }

    // Optional hash, only has value on height intervals.
    auto interval = create_interval(key, height);

    using count = linkage<schema::count_>::integer;
    const auto light = block.serialized_size(false);
    const auto heavy = block.serialized_size(true);

    // ========================================================================
    const auto scope = get_transactor();

    const auto rows = possible_narrow_cast<count>(txs);
    const auto start = store_.tx.allocate(rows);
    if (start.is_terminal())
        return error::tx_tx_allocate;

    // A coinbase is never pruned, so neither is a block of only its coinbase.
    code ec{};
    auto fk = start;
    auto it = links.begin();
    for (const auto& tx: *block.transactions_ptr())
    {
        if (*it == tx_link::terminal)
        {
            const auto pruned = prune && !tx->is_coinbase();
            if ((ec = set_code(fk, *tx, bypass, pruned)))
            {
                store_.tx.abandon(start, rows);
                return ec;
            }

            *it = fk++;
        }

        ++it;
    }

    const auto& all = *block.transactions_ptr();
    const auto pruned = prune && std::any_of(all.begin(), all.end(),
        [](const auto& tx) NOEXCEPT { return !tx->is_coinbase(); });
    return set_txs(key, std::move(links), light, heavy, std::move(interval),
        strong, pruned);
    // ========================================================================
}

TEMPLATE
code CLASS::set_code(const header_link& key, const tx_links& links,
    bool strong) NOEXCEPT
{
    if (key.is_terminal())
        return error::txs_header;

    if (links.empty())
        return error::txs_empty;

    size_t height{};
    if (!get_height(height, key))
        return error::txs_height;

    using namespace system;
    auto light = header::serialized_size() + variable_size(links.size());
    auto heavy = light;
    for (const auto& link: links)
    {
        size_t tx_light{}, tx_heavy{};
        if (!get_tx_sizes(tx_light, tx_heavy, link))
            return error::integrity;

        light = ceilinged_add(light, tx_light);
        heavy = ceilinged_add(heavy, tx_heavy);
    }

    // Optional hash, only has value on height intervals.
    auto interval = create_interval(key, height);

    // ========================================================================
    const auto scope = get_transactor();
    const auto pruned = is_pruned_tx(tx_link{ links.front() });
    return set_txs(key, tx_links{ links }, light, heavy, std::move(interval),
        strong, pruned);
    // ========================================================================
}

// protected
TEMPLATE
code CLASS::set_txs(const header_link& key, tx_links&& links, size_t light,
    size_t heavy, hash_option&& interval, bool strong, bool pruned) NOEXCEPT
{
    using namespace system;
    using bytes = linkage<schema::size>::integer;
    constexpr auto positive = true;

    // Heavy is never less than light.
    if (!table::txs::is_storable(heavy))
        return error::txs_size;

    // Transactor assures cannot be restored without txs, as required to unset.
    if (strong && !set_strong(key, links, positive))
        return error::txs_confirm;

    // Header link is the key for the txs table.
    // Clean single allocation failure (e.g. disk full).
    if (!store_.txs.put(to_txs(key), table::txs::slab
    {
        {},
        possible_narrow_cast<bytes>(light),
        possible_narrow_cast<bytes>(heavy),
        std::move(links),
        std::move(interval),
        pruned
    }))
        return error::txs_txs_put;

    // Clean single allocation failure (e.g. disk full).
    return store_.state.set(to_state(key), table::state::merge
    {
        {},
        block_state::associated
    }) ? error::success : error::txs_state_put;
}

} // namespace database
} // namespace libbitcoin

#endif
