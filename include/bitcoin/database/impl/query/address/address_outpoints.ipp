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
#ifndef LIBBITCOIN_DATABASE_QUERY_ADDRESS_OUTPOINTS_IPP
#define LIBBITCOIN_DATABASE_QUERY_ADDRESS_OUTPOINTS_IPP

#include <atomic>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// Address outpoints.
// ----------------------------------------------------------------------------
// Address table is populated during transaction archival.

// server/native
// Only confirmable outputs that are not spent.
TEMPLATE
code CLASS::get_unconfirmed_unspent_outpoints(const stopper& cancel,
    outpoints& out, const hash_digest& key, size_t limit,
    bool turbo) const NOEXCEPT
{
    out.clear();
    outs_link cursor{};
    output_links links{};
    if (const code ec = to_address_outputs(cancel, cursor, links, key, limit))
        return ec;

    return parallel_outpoint_transform(cancel, turbo, out, links,
        [this](const output_link& link, auto& cancel, auto& fail) NOEXCEPT
        {
            if (cancel || fail || !pool.is_confirmable_tx(to_output_tx(link)) ||
                is_spent(link))
                return outpoint{};

            const auto point = get_outpoint(link);
            if (!point.point().is_valid())
                fail = true;

            return point;
        });
}

// server/native
TEMPLATE
code CLASS::get_confirmed_unspent_outpoints(const stopper& cancel,
    outpoints& out, const hash_digest& key, size_t limit,
    bool turbo) const NOEXCEPT
{
    out.clear();
    outs_link cursor{};
    output_links links{};
    if (const code ec = to_address_outputs(cancel, cursor, links, key, limit))
        return ec;

    return parallel_outpoint_transform(cancel, turbo, out, links,
        [this](const output_link& link, auto& cancel, auto& fail) NOEXCEPT
        {
            // !is_confirmed_unspent must be filtered out.
            if (cancel || fail || !is_confirmed_unspent(link))
                return outpoint{};

            const auto point = get_outpoint(link);
            if (!point.point().is_valid())
                fail = true;

            return point;
        });
}

// unused
TEMPLATE
code CLASS::get_minimum_unspent_outpoints(const stopper& cancel,
    outpoints& out, const hash_digest& key, uint64_t minimum, size_t limit,
    bool turbo) const NOEXCEPT
{
    out.clear();
    outs_link cursor{};
    output_links links{};
    if (const code ec = to_address_outputs(cancel, cursor, links, key, limit))
        return ec;

    return parallel_outpoint_transform(cancel, turbo, out, links,
        [this, minimum](const output_link& link, auto& cancel, auto& fail) NOEXCEPT
        {
            // !is_confirmed_unspent must be filtered out.
            if (cancel || fail || !is_confirmed_unspent(link))
                return outpoint{};

            uint64_t value{};
            if (!get_value(value, link))
            {
                fail = true;
                return outpoint{};
            }

            // Must be filtered out.
            if (value < minimum)
                return outpoint{};

            const auto point = get_outpoint(link);
            if (!point.point().is_valid())
                fail = true;

            return point;
        });
}

// server/native
// Confirmed and confirmable outputs.
TEMPLATE
code CLASS::get_address_outpoints(const stopper& cancel, outpoints& out,
    const hash_digest& key, size_t limit, bool turbo) const NOEXCEPT
{
    out.clear();
    outs_link cursor{};
    output_links links{};
    if (const code ec = to_address_outputs(cancel, cursor, links, key, limit))
        return ec;

    return parallel_outpoint_transform(cancel, turbo, out, links,
        [this](const output_link& link, auto& cancel, auto& fail) NOEXCEPT
        {
            if (cancel || fail)
                return outpoint{};

            const auto state = pool.get_tx_state(to_output_tx(link));
            if (state != tx_state::confirmed &&
                state != tx_state::confirmable)
                return outpoint{};

            const auto point = get_outpoint(link);
            if (!point.point().is_valid())
                fail = true;

            return point;
        });
}

// utilities
// ----------------------------------------------------------------------------
// private/static

TEMPLATE
template <typename Functor>
code CLASS::parallel_outpoint_transform(const stopper& cancel, bool turbo,
    outpoints& out, const output_links& links, Functor&& functor) NOEXCEPT
{
    const auto policy = poolstl::execution::par_if(turbo, parallel_floor);
    stopper fail{};

    out.clear();
    out.resize(links.size());

    std::transform(policy, links.cbegin(), links.cend(), out.begin(),
        [&functor, &cancel, &fail](const auto& link) NOEXCEPT
        {
            return functor(link, cancel, fail);
        });

    if (fail)
        return error::integrity;

    if (cancel)
        return error::query_canceled;

    // Remove default/null points.
    out.erase(std::remove_if(out.begin(), out.end(),
        [](const auto& outpoint) NOEXCEPT
        {
            return outpoint.point().is_null();
        }), out.end());

    // Sort (arbitrary - by index and then binary hash) and remove duplicates.
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return error::success;
}

} // namespace database
} // namespace libbitcoin

#endif
