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
#include "../test.hpp"
#include "pooling.hpp"

namespace test {

using namespace system;
using namespace system::chain;

transaction to_spend(const hash_digest& hash, uint64_t value) NOEXCEPT
{
    const input input{ point{ hash, 0 }, script{}, max_uint32 };
    return
    {
        1_u32,
        inputs{ input },
        outputs{ output{ value, script{} } },
        0_u32
    };
}

const hash_digest& genesis_coinbase() NOEXCEPT
{
    static const auto hash = genesis.transactions_ptr()->front()->hash(false);
    return hash;
}

transaction to_brood(uint32_t count, uint64_t value) NOEXCEPT
{
    const input input{ point{ genesis_coinbase(), 0 }, script{}, max_uint32 };
    return
    {
        1_u32,
        inputs{ input },
        outputs(count, output{ value, script{} }),
        0_u32
    };
}

transaction to_pay(const hash_digest& hash, uint64_t value) NOEXCEPT
{
    const input input{ point{ hash, 0 }, script{}, max_uint32 };
    const script pay{ { { opcode::nop } } };
    return { 1_u32, inputs{ input }, outputs{ output{ value, pay } }, 0_u32 };
}

const hash_digest& pay_address() NOEXCEPT
{
    static const auto hash = script{ { { opcode::nop } } }.hash();
    return hash;
}

bool archive_pool(query_t& query, const transaction& tx,
    uint32_t height) NOEXCEPT
{
    const auto stored = query.set(tx);
    const auto link = query.to_tx(tx.hash(false));
    const database::context ctx{ bip113, height, 9 };
    return stored && query.pool.set_pooled(link, tx, ctx, 0);
}

block to_block(const transaction& tx) NOEXCEPT
{
    const point null_point{ null_hash, point::null_index };
    const input null{ null_point, script{}, max_uint32 };
    const output reward{ 42_u64, script{} };
    const transaction coinbase
    {
        1_u32,
        inputs{ null },
        outputs{ reward },
        0_u32
    };
    const header header
    {
        1_u32,
        genesis.hash(),
        null_hash,
        1_u32,
        2_u32,
        3_u32
    };
    return { header, { coinbase, tx } };
}

database::header_link archive_confirm(query_t& query,
    const transaction& tx) NOEXCEPT
{
    const auto block = to_block(tx);
    const database::context ctx{ 0, 1, 0 };
    const auto stored = query.set(block, ctx, {}, false, true);
    const auto link = query.to_header(block.hash());
    const auto candidate = stored && query.push_candidate(link);
    const auto confirmed = candidate && query.push_confirmed(link, true);
    const auto applied = confirmed && query.pool.set_pool_block(link, true);
    return applied ? link : database::header_link{};
}

bool pool_populated(query_t& query, const transaction& tx,
    uint32_t height) NOEXCEPT
{
    return query.populate_without_metadata(tx) &&
        archive_pool(query, tx, height);
}

bool pool_children(query_t& query, const hash_digest& hash, uint32_t count,
    uint64_t value) NOEXCEPT
{
    for (uint32_t index{}; index < count; ++index)
    {
        const input input{ point{ hash, index }, script{}, max_uint32 };
        const transaction child
        {
            1_u32,
            inputs{ input },
            outputs{ output{ value, script{} } },
            0_u32
        };

        if (!pool_populated(query, child))
            return false;
    }

    return true;
}

uint32_t pool_cell(query_t& query, store_t& store,
    const transaction& tx) NOEXCEPT
{
    const auto row = store.pool.first(query.to_tx(tx.hash(false)));
    return store.pool_index.cells.at(row.value);
}

bool pool_candidate(transaction_cptrs& out, query_t& query,
    const transaction& tx) NOEXCEPT
{
    out.push_back(to_shared(tx));
    return query.populate_with_metadata(*out.back(), true, true);
}

// History filtered by pool states of its txs not confirmed.
static database::code filter(query_t& query, database::histories& out,
    const database::tx_links& unconfirmed) NOEXCEPT
{
    database::pool_states states{};
    if (!query.pool.get_pool_states(states, unconfirmed, true))
        return database::error::integrity;

    return database::history::filter_sort_and_dedup(out, unconfirmed, states) ?
        database::error::success : database::error::integrity;
}

// Pool states of the txs and spenders of pending outputs.
static database::code get_states(database::pool_states& out, query_t& query,
    const database::pending_outputs& pending) NOEXCEPT
{
    return query.pool.get_pool_states(out,
        database::pending_output::to_txs(pending), true) ?
        database::error::success : database::error::integrity;
}

database::code get_history(query_t& query, const stopper& cancel,
    database::height_link& cursor, database::histories& out,
    const hash_digest& key, size_t limit, bool turbo) NOEXCEPT
{
    database::tx_links unconfirmed{};
    if (const auto ec = query.get_history(cancel, cursor, out, unconfirmed,
        key, limit, turbo))
        return ec;

    return filter(query, out, unconfirmed);
}

database::code get_unconfirmed_history(query_t& query, const stopper& cancel,
    database::histories& out, const hash_digest& key, size_t limit,
    bool turbo) NOEXCEPT
{
    database::tx_links unconfirmed{};
    if (const auto ec = query.get_unconfirmed_history(cancel, out, unconfirmed,
        key, limit, turbo))
        return ec;

    return filter(query, out, unconfirmed);
}

database::history get_tx_history(query_t& query,
    const database::tx_link& link) NOEXCEPT
{
    database::tx_links unconfirmed{};
    database::histories out{ query.get_tx_history(unconfirmed, link) };
    filter(query, out, unconfirmed);
    return out.empty() ? database::history
    {
        .position = database::history::unconfirmed_position
    } : out.front();
}

database::histories get_spenders_history(query_t& query,
    const point& prevout) NOEXCEPT
{
    database::tx_links unconfirmed{};
    auto out = query.get_spenders_history(unconfirmed, prevout);
    filter(query, out, unconfirmed);
    return out;
}

database::histories get_spenders_history(query_t& query,
    const hash_digest& key, uint32_t index) NOEXCEPT
{
    return get_spenders_history(query, point{ key, index });
}

database::code get_unspent(query_t& query, const stopper& cancel,
    database::unspent_outputs& out, const hash_digest& key, size_t limit,
    bool turbo) NOEXCEPT
{
    database::pool_states states{};
    database::pending_outputs pending{};
    if (const auto ec = query.get_unspent(cancel, out, pending, key, limit,
        turbo))
        return ec;

    if (const auto ec = get_states(states, query, pending))
        return ec;

    using unspent = database::unspent_output;
    return unspent::filter_sort_and_dedup(out, pending, states) ?
        database::error::success : database::error::integrity;
}

database::code get_unconfirmed_unspent(query_t& query, const stopper& cancel,
    database::unspent_outputs& out, const hash_digest& key, size_t limit,
    bool turbo) NOEXCEPT
{
    database::pool_states states{};
    database::pending_outputs pending{};
    if (const auto ec = query.get_unconfirmed_unspent(cancel, out, pending,
        key, limit, turbo))
        return ec;

    if (const auto ec = get_states(states, query, pending))
        return ec;

    using unspent = database::unspent_output;
    return unspent::filter_sort_and_dedup(out, pending, states) ?
        database::error::success : database::error::integrity;
}

database::code get_address_outpoints(query_t& query, const stopper& cancel,
    database::outpoints& out, const hash_digest& key, size_t limit,
    bool turbo) NOEXCEPT
{
    database::pool_states states{};
    database::pending_outputs pending{};
    if (const auto ec = query.get_address_outpoints(cancel, out, pending, key,
        limit, turbo))
        return ec;

    if (const auto ec = get_states(states, query, pending))
        return ec;

    return query.filter_outpoints(out, pending, states) ?
        database::error::success : database::error::integrity;
}

database::code get_unconfirmed_unspent_outpoints(query_t& query,
    const stopper& cancel, database::outpoints& out, const hash_digest& key,
    size_t limit, bool turbo) NOEXCEPT
{
    database::pool_states states{};
    database::pending_outputs pending{};
    if (const auto ec = query.get_unconfirmed_unspent_outpoints(cancel, out,
        pending, key, limit, turbo))
        return ec;

    if (const auto ec = get_states(states, query, pending))
        return ec;

    return query.filter_outpoints(out, pending, states) ?
        database::error::success : database::error::integrity;
}

bool get_silent_matches(query_t& query, database::silent_matches& out,
    const stopper& cancel, const scan::batch::receiver& keys, size_t first,
    size_t last, size_t start, size_t stop, bool time) NOEXCEPT
{
    database::tx_links unconfirmed{};
    database::pool_states states{};
    return query.get_silent_matches(out, unconfirmed, cancel, keys, first,
        last, start, stop, time) &&
        query.pool.get_pool_states(states, unconfirmed, true) &&
        query.filter_silent_matches(out, unconfirmed, states);
}

} // namespace test
