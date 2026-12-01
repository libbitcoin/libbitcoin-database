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

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/tables/tables.hpp>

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
    table::pool::link::integer row{};
    table::transaction::link::integer tx{};
    system::pool::algorithm::totals_t totals{};
};

using pooled_rows = std::vector<pooled_row>;

/// Value of an output, with pool rows of its tx (terminal if confirmed) and
/// of its confirmable spenders.
struct pool_receipt
{
    table::pool::link::integer row{};
    uint64_t value{};
    std::vector<table::pool::link::integer> spenders{};
};

using pool_receipts = std::vector<pool_receipt>;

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
    bool conflicted{};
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
