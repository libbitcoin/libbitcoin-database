/**
 * Copyright (c) 2011-2027 libbitcoin developers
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
#ifndef LIBBITCOIN_DATABASE_QUERY_CONSENSUS_FORKS_IPP
#define LIBBITCOIN_DATABASE_QUERY_CONSENSUS_FORKS_IPP

#include <mutex>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// get_confirmed
// ----------------------------------------------------------------------------

TEMPLATE
height_link CLASS::get_confirmed_height(const header_link& link) const NOEXCEPT
{
    if (const auto height = get_height(link); !height.is_terminal())
    {
        // The block is confirmed (by height).
        if (store_.confirmed.at(height) == link)
            return height;
    }

    return {};
}

// fork readers.
// ----------------------------------------------------------------------------
// Each branch is linked by parent, so it is consistent across reorganization.

// node/snapshot (via is_coalesced())
TEMPLATE
size_t CLASS::get_fork() const NOEXCEPT
{
    size_t height{};
    get_fork_(height);
    return height;
}

// server/native
TEMPLATE
header_links CLASS::get_branch_tops() const NOEXCEPT
{
    using namespace system;
    using link_t = header_link::integer;
    const auto top = std::max(get_top_candidate(), get_top_confirmed());
    const auto records = header_records();

    // A height of more than one header is forked, as is any above the tops.
    size_t height{};
    std::vector<bool> seen(add1(top), false);
    std::vector<bool> forked(add1(top), false);
    for (size_t record{}; record < records; ++record)
    {
        const auto link = possible_narrow_cast<link_t>(record);
        if (!is_committed_header(link) || !get_height(height, link) ||
            height > top)
            continue;

        if (seen.at(height))
            forked.at(height) = true;
        else
            seen.at(height) = true;
    }

    std::unordered_set<link_t> forks{};
    for (size_t record{}; record < records; ++record)
    {
        const auto link = possible_narrow_cast<link_t>(record);
        if (is_committed_header(link) && get_height(height, link) &&
            (height > top || forked.at(height)))
            forks.insert(link);
    }

    // A child follows its parent, so the last link of a branch is its top.
    header_links tops{};
    for (auto record = records; is_nonzero(record) && !forks.empty();)
    {
        const auto link = possible_narrow_cast<link_t>(--record);
        if (!forks.contains(link))
            continue;

        tops.push_back(link);
        for (auto next = link; is_nonzero(forks.erase(next));)
            next = to_parent(next).value;
    }

    std::erase_if(tops, [&](const auto& link) NOEXCEPT
    {
        return is_candidate_header(link) || is_confirmed_block(link);
    });

    return tops;
}

// node/organizer
TEMPLATE
header_links CLASS::get_candidate_fork(size_t& fork_point) const NOEXCEPT
{
    // Reservation may limit allocation to most common single block scenario.
    header_links out{};
    out.reserve(one);

    auto parent = get_fork_(fork_point);
    auto height = add1(fork_point);
    auto link = to_candidate(height);
    while (!link.is_terminal() && to_parent(link) == parent)
    {
        out.push_back(link);
        parent = link;
        link = to_candidate(++height);
    }

    return out;
}

// node/organizer
TEMPLATE
header_links CLASS::get_confirmed_fork(const header_link& fork) const NOEXCEPT
{
    if (fork.is_terminal())
        return {};

    // Reservation may limit allocation to most common single block scenario.
    header_links out{};
    out.reserve(one);

    // Verify fork block is still confirmed and get its height.
    auto height = get_height(fork);
    if (to_confirmed(height) != fork)
        return out;

    // First link above fork.
    auto parent = fork;
    auto link = to_confirmed(++height);
    while (!link.is_terminal() && to_parent(link) == parent)
    {
        out.push_back(link);
        parent = link;
        link = to_confirmed(++height);
    }

    return out;
}

// node/confirmer
TEMPLATE
header_states CLASS::get_validated_fork(size_t& fork_point) const NOEXCEPT
{
    // Reservation may limit allocation to most common scenario.
    header_states out{};
    out.reserve(one);

    auto parent = get_fork_(fork_point);
    auto height = add1(fork_point);
    auto link = to_candidate(height);
    while (!link.is_terminal() && to_parent(link) == parent)
    {
        const auto state = get_block_state(link);
        if (!database::is_associated(state) ||
            !database::is_scanned(state) ||
            !database::is_filtered(state))
            break;

        if (!database::is_bypass(state) && !database::is_validated(state))
            break;

        out.emplace_back(link, state);
        parent = link;
        link = to_candidate(++height);
    }

    return out;
}

// utility
// ----------------------------------------------------------------------------
// private

// The highest confirmed block that is also candidate, by confirmed parent.
TEMPLATE
header_link CLASS::get_fork_(size_t& height) const NOEXCEPT
{
    // Walk link back to first indexed header (for reorg safety).
    height = get_top_confirmed();
    auto link = to_confirmed(height);
    while (link.is_terminal())
        link = to_confirmed(--height);

    while (!link.is_terminal() && to_candidate(height) != link)
    {
        link = to_parent(link);
        --height;
    }

    return link;
}

// The commit byte of a header row, null if link is not of a row.
TEMPLATE
std::atomic<uint8_t>* CLASS::to_header_commit(const memory& ptr,
    const header_link& link) NOEXCEPT
{
    using namespace system;
    if (!ptr || link.is_terminal())
        return nullptr;

    const auto row = possible_narrow_cast<size_t>(link.value);
    const auto offset = row * schema::header::minrow +
        table::header::commit_offset;

    if (is_limited<ptrdiff_t>(offset) ||
        possible_narrow_sign_cast<ptrdiff_t>(offset) >= ptr.size())
        return nullptr;

    return pointer_cast<std::atomic<uint8_t>>(ptr.offset(offset));
}

// A header row is written whole before it is committed.
TEMPLATE
bool CLASS::is_committed_header(const header_link& link) const NOEXCEPT
{
    const auto ptr = store_.header.get_memory();
    const auto commit = to_header_commit(ptr, link);
    return !is_null(commit) &&
        !is_zero(commit->load(std::memory_order_acquire));
}

} // namespace database
} // namespace libbitcoin

#endif
