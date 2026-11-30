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
#ifndef LIBBITCOIN_DATABASE_STORE_RECONFIGURE_IPP
#define LIBBITCOIN_DATABASE_STORE_RECONFIGURE_IPP

#include <algorithm>
#include <ranges>
#include <unordered_map>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// public
// Soft forks of stored envelope brought to those configured. Evaluation reads
// only, failure once store is changed leaves fault and flush locks.
TEMPLATE
code CLASS::reconfigure(const system::settings& configured,
    const event_handler& handler) NOEXCEPT
{
    using namespace system;
    uint32_t added{};
    uint32_t removed{};
    database::envelope::get_changes(added, removed, envelope_.forks,
        configured.forks);

    if (is_zero(bit_or(added, removed)))
        return error::success;

    if (!envelope_.require_witness &&
        is_nonzero(bit_and(added, database::envelope::witness_rules)))
        return error::reconfigure_witness;

    auto bitcoin = configured;
    bitcoin.forks = database::envelope::set_changes(envelope_.forks,
        configured.forks);

    reflags changes{};
    activations activated{};
    if (const auto ec = evaluate_forks(changes, activated, bitcoin, added,
        removed, handler))
        return ec;

    if (!fault_lock_.try_lock())
        return error::fault_lock;

    auto ec = purge_snapshots();
    if (!ec)
        ec = apply_forks(changes, activated, added, removed, handler);

    if (!ec)
    {
        handler(event_t::migrate_table, table_t::envelope_table);
        envelope_.forks = bitcoin.forks;
        ec = put_envelope(envelope_);
    }

    if (!ec && !fault_lock_.try_unlock())
        ec = error::fault_unlock;

    return ec;
}

// protected
// Each branch top chased to its candidate ancestor, then chain state advanced
// over candidates, with each branch advanced from state of its ancestor.
TEMPLATE
code CLASS::evaluate_forks(reflags& out, activations& activated,
    const system::settings& bitcoin, uint32_t added, uint32_t removed,
    const event_handler& handler) NOEXCEPT
{
    using namespace system;
    using state = chain::chain_state;
    query<CLASS> reader{ *this };

    auto tops = reader.get_branch_tops();
    const auto confirmed_top = reader.to_top_confirmed();
    if (!reader.is_candidate_header(confirmed_top))
        tops.push_back(confirmed_top);

    std::unordered_map<size_t, std::vector<header_links>> branches{};
    for (const auto top: tops)
    {
        header_links branch{};
        header_link link{ top };
        while (!reader.is_candidate_header(link))
        {
            if (link.is_terminal())
                return error::reconfigure_evaluate;

            branch.push_back(link);
            link = reader.to_parent(link);
        }

        size_t height{};
        if (!reader.get_height(height, link))
            return error::reconfigure_evaluate;

        branches[height].push_back(std::move(branch));
    }

    const auto mask = bit_or(added, removed);
    const auto interval = bitcoin.retargeting_interval();
    const auto evaluate = [&](bool& failed, const state& current,
        const chain::header& header, const header_link& link) NOEXCEPT
    {
        context stored{};
        if (!reader.get_context(stored, link))
            return false;

        const uint32_t flags{ stored.flags };
        const auto gained = bit_and(added,
            bit_and(current.flags(), bit_not(flags)));
        const auto lost = bit_and(removed,
            bit_and(flags, bit_not(current.flags())));

        failed = failed || (is_nonzero(added) &&
            header.accept(current.context(), interval));

        if (failed || is_nonzero(bit_or(gained, lost)))
            out.push_back({ link.value, gained, lost, failed });

        return true;
    };

    const auto top = reader.get_top_candidate();
    auto current = reader.get_candidate_chain_state(bitcoin, zero);
    if (!current)
        return error::reconfigure_evaluate;

    bool failed{};
    handler(event_t::migrate_table, table_t::header_table);
    for (size_t height{}; height <= top; ++height)
    {
        const auto link = reader.to_candidate(height);
        const auto candidate_header = reader.get_header(link);
        if (!candidate_header)
            return error::reconfigure_evaluate;

        // Genesis context is not that of its chain state, and never changes.
        const auto previous = current->flags();
        if (is_nonzero(height))
        {
            current = to_shared<state>(*current, *candidate_header, bitcoin);
            if (!evaluate(failed, *current, *candidate_header, link))
                return error::reconfigure_evaluate;
        }

        // Flags activated together are stored together.
        const auto gained = bit_and(current->flags(), bit_not(previous));
        const auto lost = bit_and(previous, bit_not(current->flags()));
        if (is_nonzero(bit_and(mask, bit_or(gained, lost))))
            activated.push_back({ link.value, gained, lost });

        if (const auto it = branches.find(height); it != branches.end())
        {
            for (const auto& branch: it->second)
            {
                auto fork = current;
                auto invalid = failed;
                for (const auto fk: std::views::reverse(branch))
                {
                    const auto child = reader.get_header(fk);
                    if (!child)
                        return error::reconfigure_evaluate;

                    fork = to_shared<state>(*fork, *child, bitcoin);
                    if (!evaluate(invalid, *fork, *child, fk))
                        return error::reconfigure_evaluate;
                }
            }
        }

        if (is_zero(add1(height) % progress_interval))
            handler(event_t::advance_table, table_t::header_table);
    }

    // A header of two branches is evaluated with each.
    const auto less = [](const reflag& left, const reflag& right) NOEXCEPT
    {
        return left.link < right.link;
    };

    const auto same = [](const reflag& left, const reflag& right) NOEXCEPT
    {
        return left.link == right.link;
    };

    std::ranges::sort(out, less);
    const auto duplicates = std::ranges::unique(out, same);
    out.erase(duplicates.begin(), duplicates.end());
    return error::success;
}

// protected
// Chains popped to below a failed header, and confirmed to below a block to
// be validated, confirmed or scanned again. Block that gains a rule loses its
// state under that rule, and one that loses a rule is no longer unconfirmable.
// Pool is of the popped chain, so is dropped with it.
TEMPLATE
code CLASS::apply_forks(const reflags& changes, const activations& activated,
    uint32_t added, uint32_t removed, const event_handler& handler) NOEXCEPT
{
    using namespace system;
    using namespace system::chain;
    using state_t = table::state::clear;
    constexpr uint32_t confirmation = flags::bip68_rule;
    constexpr uint32_t scanning = flags::bip341_rule;
    constexpr uint32_t validation =
        flags::bip16_rule | flags::bip34_rule | flags::bip65_rule |
        flags::bip66_rule | flags::bip68_rule | flags::bip112_rule |
        flags::bip113_rule | flags::bip141_rule | flags::bip143_rule |
        flags::bip147_rule | flags::bip42_rule | flags::bip341_rule |
        flags::bip342_rule | flags::bip54_sigops_rule |
        flags::bip54_txsize_rule | flags::bip54_coinbase_rule;

    query<CLASS> writer{ *this };

    auto confirmed_height = max_size_t;
    auto candidate_height = max_size_t;
    for (const auto& change: changes)
    {
        size_t height{};
        const header_link link{ change.link };
        if (!writer.get_height(height, link))
            return error::reconfigure_write;

        if (is_zero(height))
            continue;

        if (change.failed && writer.is_candidate_header(link))
            candidate_height = std::min(candidate_height, height);

        // A bypassed block is not validated, so only its scan is revisited.
        const auto scan = height >= envelope_.silent_start_height ?
            scanning : 0u;
        const auto bypass = is_bypass(writer.get_block_state(link));
        const auto revisit = bypass ? scan :
            validation | confirmation | scan;

        if ((change.failed || is_nonzero(bit_and(change.gained, revisit))) &&
            writer.is_confirmed_block(link))
            confirmed_height = std::min(confirmed_height, height);
    }

    size_t row{};
    handler(event_t::migrate_table, table_t::confirmed_table);
    const auto popped = writer.get_top_confirmed() >= confirmed_height;
    while (writer.get_top_confirmed() >= confirmed_height)
    {
        if (!writer.pop_confirmed())
            return error::reconfigure_pop;

        if (is_zero(++row % progress_interval))
            handler(event_t::advance_table, table_t::confirmed_table);
    }

    handler(event_t::migrate_table, table_t::candidate_table);
    while (writer.get_top_candidate() >= candidate_height)
        if (!writer.pop_candidate())
            return error::reconfigure_pop;

    if (popped && pool.enabled())
    {
        handler(event_t::migrate_table, table_t::pool_table);
        if (!pool.drop() || !spends.drop() || !wtxid.drop() ||
            !pool_index.truncate(0) || !spends_index.truncate(0) ||
            !set_pool_top(header_link::terminal))
            return error::reconfigure_pool;
    }

    // Rows rewritten in place, so body mapped rewritable (staged body is
    // append-only, its settled rows read-only).
    handler(event_t::unload_file, table_t::header_body);
    auto ec = header_body_.restage(false);
    handler(event_t::load_file, table_t::header_body);
    if (ec)
        return ec;

    row = zero;
    handler(event_t::migrate_table, table_t::header_body);
    handler(event_t::migrate_table, table_t::state_table);
    for (const auto& change: changes)
    {
        if (ec)
            break;

        if (is_zero(++row % progress_interval))
            handler(event_t::advance_table, table_t::state_table);

        const header_link link{ change.link };
        table::header::record record{};
        if (!header.get(link, record))
        {
            ec = error::reconfigure_write;
            break;
        }

        const uint32_t stored{ record.ctx.flags };
        const auto flags = bit_or(change.gained,
            bit_and(stored, bit_not(change.lost)));

        record.ctx.flags = possible_narrow_cast<context::flag_t::integer>(flags);
        if (!header.set(link, header.get_key(link), record))
        {
            ec = error::reconfigure_write;
            break;
        }

        if (is_zero(record.ctx.height))
            continue;

        uint8_t clear{};
        const auto key = writer.to_state(link);
        const auto current = static_cast<block_state>(state.at(key));
        if (!is_bypass(current))
        {
            if (is_nonzero(bit_and(change.gained, validation)))
                clear = bit_or<uint8_t>(clear, block_state::valid);

            if (is_nonzero(bit_and(change.gained, confirmation)))
                clear = bit_or<uint8_t>(clear, block_state::confirmable);
        }

        // Silent payments are indexed from the start height.
        if (is_nonzero(bit_and(change.gained, scanning)) &&
            record.ctx.height >= envelope_.silent_start_height)
            clear = bit_or<uint8_t>(clear, block_state::scanned);

        if (is_nonzero(change.lost) && is_unconfirmable(current))
            clear = bit_or<uint8_t>(clear, validation_states);

        if (is_nonzero(clear) && !state.set(key, state_t{ {}, clear }))
            ec = error::reconfigure_write;
        else if (change.failed && !writer.set_block_unconfirmable(link))
            ec = error::reconfigure_write;
    }

    handler(event_t::unload_file, table_t::header_body);
    const auto restaged = header_body_.restage(true);
    handler(event_t::load_file, table_t::header_body);
    if (ec || restaged)
        return ec ? ec : restaged;

    // Silent payments are indexed under taproot, and no row is of a block.
    if (is_nonzero(bit_and(removed, scanning)))
    {
        handler(event_t::migrate_table, table_t::scan_table);
        handler(event_t::migrate_table, table_t::scan_prefix_table);
        if (!scan.drop() || !scan_prefix.drop())
            return error::reconfigure_write;

        envelope_.scan_frontier = zero;
        scan_frontier_.store(zero, std::memory_order_relaxed);
    }

    if (!writer.clear_activation(bit_or(added, removed)))
        return error::reconfigure_write;

    for (const auto& item: activated)
        if (!writer.clear_activation(item.lost) ||
            !writer.set_activation(item.gained, header_link{ item.link }))
            return error::reconfigure_write;

    return error::success;
}

} // namespace database
} // namespace libbitcoin

#endif
