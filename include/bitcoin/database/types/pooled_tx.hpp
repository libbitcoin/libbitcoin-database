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
#ifndef LIBBITCOIN_DATABASE_TYPES_POOLED_TX_HPP
#define LIBBITCOIN_DATABASE_TYPES_POOLED_TX_HPP

#include <unordered_map>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/tables/tables.hpp>
#include <bitcoin/database/types/fee_rate.hpp>
#include <bitcoin/database/types/type.hpp>

namespace libbitcoin {
namespace database {

/// Validated tx fee and sigops, with each input's parent tx and coinbase.
/// Caller sizes prevouts to tx input count before reading.
struct pooled_tx
{
    struct prevout
    {
        table::transaction::link parent{};
        bool coinbase{};
    };

    uint64_t fee{};
    size_t sigops{};
    std::vector<prevout> prevouts{};
};

/// Template txs in order, witness leaves of their block and fee sum.
struct pool_template
{
    std::vector<table::transaction::link::integer> links{};
    system::hashes witness_leaves{};
    uint64_t fees{};
};

using pool_templates = std::vector<pool_template>;

/// Template tx witness hash and totals, with positions of its parents.
struct template_tx
{
    system::hash_digest wtxid{};
    uint64_t fee{};
    size_t sigops{};
    std::vector<size_t> parents{};
};

using template_txs = std::vector<template_tx>;

/// Pool row of tx, with its totals.
struct pooled_row
{
    table::pool::link::integer link{};
    table::transaction::link::integer tx{};
    system::pool::algorithm::totals_t totals{};
};

using pooled_rows = std::vector<pooled_row>;

/// Value of an output, with its tx (terminal if confirmed) and its spenders
/// that are not confirmed.
struct pool_receipt
{
    table::transaction::link::integer tx{};
    uint64_t value{};
    tx_links spenders{};
};

using pool_receipts = std::vector<pool_receipt>;

/// Conflict outcome presented by a pool query of receipts.
enum class pool_outcome : uint8_t
{
    /// Outcome of least value to receipts.
    pessimistic,

    /// Outcome of greatest value to receipts.
    optimistic,

    /// Outcome chosen by template.
    expected
};

/// State of a pooled tx, with its fee and time.
struct pool_state
{
    tx_state state{};
    uint64_t fee{};
    uint32_t time{};
};

using pool_states = std::unordered_map<table::transaction::link::integer,
    pool_state>;

/// Confirmable tx with its time.
struct pool_time
{
    table::transaction::link::integer tx{};
    uint32_t time{};
};

using pool_times = std::vector<pool_time>;

/// Position of an output in a result, with its tx (terminal if confirmed) and
/// its spenders that are not confirmed.
struct pending_output
{
    /// Txs and spenders of the outputs.
    static inline tx_links to_txs(
        const std::vector<pending_output>& outputs) NOEXCEPT
    {
        tx_links out{};
        for (const auto& output: outputs)
        {
            if (output.tx != table::transaction::link::terminal)
                out.push_back(output.tx);

            out.insert(out.end(), output.spenders.cbegin(),
                output.spenders.cend());
        }

        return out;
    }

    /// Tx is confirmed or confirmable, and no spender is confirmable.
    inline bool retained(const pool_states& states) const NOEXCEPT
    {
        const auto confirmable = [&](auto link) NOEXCEPT
        {
            const auto pooled = states.find(link);
            return pooled != states.cend() &&
                pooled->second.state == tx_state::confirmable;
        };

        return (tx == table::transaction::link::terminal || confirmable(tx)) &&
            std::none_of(spenders.cbegin(), spenders.cend(), confirmable);
    }

    size_t index{};
    table::transaction::link::integer tx{ table::transaction::link::terminal };
    tx_links spenders{};
};

using pending_outputs = std::vector<pending_output>;

/// Confirmable tx, with row totals, height, time, relatives and their totals.
struct pool_entry
{
    table::transaction::link::integer tx{};
    system::hash_digest wtxid{};
    system::pool::algorithm::totals_t totals{};
    size_t height{};
    uint32_t time{};
    tx_links parents{};
    tx_links children{};
    fee_totals ancestors{};
    fee_totals descendants{};
};

using pool_entries = std::vector<pool_entry>;

/// Pooled txs of a conflict component, complete if within maximum members,
/// with the members of its outcomes of least and greatest value to receipts,
/// exact if every outcome is weighed, and of the outcome chosen by template.
struct pool_component
{
    tx_links txs{};
    bool complete{};
    bool exact{};
    tx_links pessimistic{};
    tx_links optimistic{};
    tx_links expected{};
};

using pool_components = std::vector<pool_component>;

/// Accessors held across spans over pool columns and index heads.
struct pool_guards
{
    memory pool{};
    memory pool_index{};
    memory spends_index{};
};

/// Archived spender of a point and offset of its spending input.
struct point_spender
{
    table::transaction::link::integer tx{};
    system::pool::algorithm::link_t offset{};
};

using point_spenders = std::vector<point_spender>;

/// Pool columns with txs appended as candidates.
struct pool_graph
{
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    using links_t = std::vector<link_t>;

    link_t table_rows{};
    link_t table_inputs{};
    links_t cells{};
    links_t children{};
    std::vector<algorithm::edges_t> edges{};
    std::vector<algorithm::totals_t> totals{};
    links_t rows{};
    links_t siblings{};
    links_t rivals{};
    std::vector<algorithm::bridge_t> child_bridges{};
    std::vector<algorithm::bridge_t> rival_bridges{};
    links_t candidates{};
    std::unordered_map<system::hash_digest, link_t> positions{};
    std::unordered_map<system::chain::point, link_t> points{};
    algorithm::graph_t graph{};
    std::vector<bool> conflicted{};
};

/// Component over a limit, with wtxid of each pooled member.
struct pool_limit
{
    enum class check : uint8_t
    {
        none,
        collect,
        relate,
        ancestry,
        outcomes
    };

    check failed{};
    size_t candidate{};
    size_t outcomes{};
    system::pool::algorithm::totals_t sum{};
    system::pool::algorithm::component_t component{};
    system::hashes wtxids{};
};

} // namespace database
} // namespace libbitcoin

#endif
