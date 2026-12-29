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
#ifndef LIBBITCOIN_DATABASE_QUERY_TX_POOL_COVERAGE_IPP
#define LIBBITCOIN_DATABASE_QUERY_TX_POOL_COVERAGE_IPP

#include <unordered_map>
#include <unordered_set>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// Candidates are rows and inputs numbered from table counts. Parent among
// candidates is found by hash, pooled parent by link, and any other parent is
// none. Input joins ring of a pooled spender of its point by a bridge from that
// input, or a ring of candidate spenders if there is none.
TEMPLATE
bool CLASS::get_pool_candidate(pool_graph& out, const transaction& tx,
    const context& ctx) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    constexpr auto none = algorithm::none;

    struct spend
    {
        link_t parent{ algorithm::none };
        link_t mate{ algorithm::none };
        tx_link parent_tx{};
        point_spenders spenders{};
    };

    const auto& ins = *tx.inputs_ptr();
    bool conflicted{};
    std::vector<spend> spends{};
    spends.reserve(ins.size());
    for (const auto& in: ins)
    {
        const auto& point = in->point();
        auto& spent = spends.emplace_back();
        spent.parent_tx = tx_link{ in->metadata.parent_tx };
        const auto it = out.positions.find(point.hash());
        if (it != out.positions.end())
            spent.parent = it->second;
        else if (in->metadata.parent_tx == max_uint32)
            spent.parent_tx = query_.to_tx(point.hash());

        bool conflict{};
        get_point_spenders(spent.spenders, conflict, point, {}, false);
        conflicted |= conflict;
    }

    {
        pool_guards guards{};
        algorithm::columns_t table{};
        if (!get_pool_columns(table, guards))
            return false;

        if (out.candidates.empty())
        {
            out.table_rows = possible_narrow_cast<link_t>(
                table.cells.size());
            out.table_inputs = possible_narrow_cast<link_t>(
                table.rows.size());
        }

        for (auto& spent: spends)
        {
            if (spent.parent == none && !spent.parent_tx.is_terminal())
            {
                const auto fk = store_.pool.first(guards.pool,
                    spent.parent_tx);

                if (!fk.is_terminal())
                    spent.parent = possible_narrow_cast<link_t>(fk.value);
            }

            if (!get_pooled_spender(spent.mate, guards.pool, spent.spenders))
                return false;
        }
    }

    const auto rows = out.table_rows;
    const auto inputs = out.table_inputs;
    const auto row = possible_narrow_cast<link_t>(rows +
        out.candidates.size());

    auto input = possible_narrow_cast<link_t>(inputs + out.rows.size());
    const auto bip16 = ctx.is_enabled(chain::flags::bip16_rule);
    const auto bip141 = ctx.is_enabled(chain::flags::bip141_rule);
    const auto count = possible_narrow_cast<link_t>(ins.size());
    const auto sigops = tx.signature_operations(bip16, bip141);
    out.positions.emplace(tx.get_hash(false), row);
    out.candidates.push_back(row);
    out.conflicted.push_back(conflicted);
    out.cells.push_back(algorithm::to_column(algorithm::absent));
    out.children.push_back(algorithm::to_column(none));
    out.edges.push_back(algorithm::to_column(
        algorithm::edges_t{ input, count }));

    out.totals.push_back(algorithm::to_column(algorithm::totals_t
    {
        tx.fee(),
        possible_narrow_cast<uint32_t>(tx.weight()),
        possible_narrow_cast<uint32_t>(sigops)
    }));

    auto spent = spends.cbegin();
    for (const auto& in: ins)
    {
        const auto& point = in->point();
        const auto parent = spent->parent;
        const auto mate = spent->mate;
        out.rows.push_back(algorithm::to_column(parent));
        out.siblings.push_back(algorithm::to_column(none));
        out.rivals.push_back(algorithm::to_column(none));

        if (parent != none && parent < rows)
        {
            out.child_bridges.push_back({ parent, input });
        }
        else if (parent != none)
        {
            auto& head = out.children.at(parent - rows);
            out.siblings.back() = head;
            head = algorithm::to_column(input);
        }

        if (mate != none)
        {
            out.rivals.back() = algorithm::to_column(mate);
            out.rival_bridges.push_back({ mate, input });
        }
        else if (const auto at = out.points.find(point);
            at == out.points.end())
        {
            out.points.emplace(point, input);
        }
        else
        {
            auto& ring = out.rivals.at(at->second - inputs);
            const auto vacant = (algorithm::from_column(ring) == none);
            out.rivals.back() = vacant ? algorithm::to_column(at->second) : ring;

            ring = algorithm::to_column(input);
        }

        ++input;
        ++spent;
    }

    out.graph.extra =
    {
        out.cells, out.children, out.edges, out.totals,
        out.rows, out.siblings, out.rivals
    };

    out.graph.children = out.child_bridges;
    out.graph.rivals = out.rival_bridges;
    return true;
}

TEMPLATE
code CLASS::get_pool_related(std::vector<size_t>& out,
    const pool_graph& graph, const pool_totals& limit) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (graph.candidates.empty())
        return error::success;

    pool_guards guards{};
    auto g = graph.graph;
    if (!get_pool_columns(g.table, guards))
        return error::integrity;

    algorithm::initialize(g, graph.candidates);
    std::vector<link_t> found{};
    const auto last = graph.candidates.back();
    const std::span<const link_t> self{ &last, one };
    if (!algorithm::package(found, g, self, limit.weight,
        store_.bytes_per_sigop()))
        return error::pool_limit;

    for (const auto row: found)
        if (row >= graph.table_rows && row != last)
            out.push_back(row - graph.table_rows);

    return error::success;
}

TEMPLATE
bool CLASS::get_pool_lack(pool_lack& lack, std::vector<size_t>& out,
    const pool_graph& graph, uint64_t rate) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    constexpr auto none = algorithm::none;
    out.clear();
    if (graph.candidates.empty() || graph.conflicted.back())
        return false;

    const auto slice = algorithm::from_column(graph.edges.back());
    for (auto at = slice.first; at < slice.first + slice.count; ++at)
    {
        const auto input = at - graph.table_inputs;
        const auto parent = algorithm::from_column(graph.rows.at(input));
        if (algorithm::from_column(graph.rivals.at(input)) != none ||
            (parent != none && parent < graph.table_rows))
            return false;

        if (parent != none)
            out.push_back(parent - graph.table_rows);
    }

    return algorithm::lacks(lack, algorithm::from_column(graph.totals.back()),
        rate, store_.bytes_per_sigop());
}

TEMPLATE
code CLASS::get_pool_change(bool& out, pool_change& change,
    const pool_kept& kept, const pool_graph& graph,
    const std::vector<size_t>& measured, uint64_t rate,
    const pool_totals& limit) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    constexpr auto none = algorithm::none;
    out = false;
    change = {};

    // A point of the candidates spent by a confirmed tx cannot be confirmed.
    for (const auto at: measured)
        if (graph.conflicted.at(at))
            return error::success;

    pool_guards guards{};
    auto g = graph.graph;
    if (!get_pool_columns(g.table, guards))
        return error::integrity;

    const auto rows = possible_narrow_cast<link_t>(g.table.cells.size());
    const auto inputs = possible_narrow_cast<link_t>(g.table.rows.size());

    std::vector<link_t> candidates{};
    candidates.reserve(measured.size());
    for (const auto at: measured)
        candidates.push_back(graph.candidates.at(at));

    const std::unordered_set<link_t> arriving(candidates.begin(),
        candidates.end());

    const auto absent = [&](link_t parent) NOEXCEPT
    {
        if (parent < rows)
            return algorithm::is_absent(algorithm::from_column(
                g.table.cells[parent]));

        return !arriving.contains(parent) &&
            (parent >= kept.templates.size() ||
                kept.templates[parent] == algorithm::unpooled);
    };

    // A candidate with an absent parent cannot be confirmed.
    for (const auto candidate: candidates)
    {
        const auto offset = candidate - rows;
        const auto slice = algorithm::from_column(graph.edges.at(offset));
        for (auto at = slice.first; at < slice.first + slice.count; ++at)
        {
            const auto input = at - inputs;
            const auto parent = algorithm::from_column(graph.rows.at(input));
            if (parent != none && absent(parent))
                return error::success;
        }
    }

    for (auto& cell: g.extra.cells)
        cell = algorithm::to_column(algorithm::absent);

    out = algorithm::decide(change, kept, g, candidates, rate, limit,
        store_.bytes_per_sigop());

    return error::success;
}

TEMPLATE
bool CLASS::get_pool_kept(size_t& out, pool_kept& kept, uint64_t rate,
    const pool_totals& limit) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    out = zero;
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::graph_t g{};
    if (!get_pool_columns(g.table, guards))
        return false;

    out = algorithm::renew(kept, g, rate, limit, store_.bytes_per_sigop());
    return true;
}

TEMPLATE
bool CLASS::get_pool_kept(size_t& out, pool_kept& kept,
    const std::span<const uint64_t>& marks, uint64_t slots, uint64_t rate,
    const pool_totals& limit) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    out = zero;
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::graph_t g{};
    if (!get_pool_columns(g.table, guards))
        return false;

    out = algorithm::renew(kept, g, rate, limit, store_.bytes_per_sigop(),
        [&](algorithm::link_t row) NOEXCEPT
        {
            return row < marks.size() &&
                is_nonzero(bit_and(marks[row], slots));
        });

    return true;
}

TEMPLATE
bool CLASS::get_pool_relay(pool_relays& out,
    const std::span<pool_kept>& kept, const tx_links& links, uint64_t slots,
    const std::span<const uint64_t>& rates,
    const pool_totals& limit) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::graph_t g{};
    if (!get_pool_columns(g.table, guards))
        return false;

    std::vector<link_t> rows{};
    rows.reserve(links.size());
    for (const tx_link link: links)
    {
        const auto fk = store_.pool.first(guards.pool, link);
        if (fk.is_terminal())
            return false;

        rows.push_back(possible_narrow_cast<link_t>(fk.value));
    }

    pooled_rows open{};
    size_t whole{};
    uint64_t weight{};
    std::vector<pooled_rows> templates{};

    // Template over limit ends at its last whole row, or as is if it has none.
    const auto end = [&]() NOEXCEPT
    {
        const auto size = is_zero(whole) ? open.size() : whole;
        const auto last = std::next(open.begin(), to_signed(size));
        templates.emplace_back(open.begin(), last);
        open.erase(open.begin(), last);
        whole = zero;
        weight = zero;
        for (const auto& row: open)
            weight += row.totals.weight;
    };

    // Row is whole if no row to it is paid by one after it.
    const auto add = [&](link_t row, bool paid) NOEXCEPT
    {
        const tx_link tx{ store_.pool.get_key(guards.pool, pool_link{ row }) };
        const auto totals = algorithm::from_column(g.table.totals[row]);
        while (!open.empty() && weight + totals.weight > limit.weight)
            end();

        weight += totals.weight;
        open.push_back({ row, tx.value, totals });
        if (paid)
            whole = open.size();
    };

    algorithm::change_t change{};

    // Refusals are carried where rows ascend.
    algorithm::refusals_t refusals{};
    if (std::is_sorted(rows.begin(), rows.end()))
        refusals.resize(rows.size());

    for (auto left = slots; is_nonzero(left);)
    {
        const auto slot = right_zeros(left);
        const auto word = bit_right<uint64_t>(slot);
        left = bit_xor(left, word);
        auto& held = kept[slot];
        const auto pooled = [&](link_t row) NOEXCEPT
        {
            return row < held.templates.size() &&
                held.templates[row] != algorithm::unpooled;
        };

        for (size_t index{}; index < rows.size(); ++index)
        {
            const auto row = rows[index];
            const auto cell = algorithm::from_column(g.table.cells[row]);
            if (!algorithm::is_present(cell) || pooled(row))
                continue;

            if (!algorithm::decide(change, refusals, held, g, rows, index,
                rates[slot], limit, store_.bytes_per_sigop()))
                continue;

            // Rows changed ascend, and include rows kept before.
            link_t payer{};
            for (size_t at{}; at < change.rows.size(); ++at)
            {
                const auto changed = change.rows[at];
                if (pooled(changed))
                    continue;

                for (const auto& payment: change.payments[at])
                    if (!pooled(payment.payer))
                        payer = std::max(payer, payment.payer);

                add(changed, changed >= payer);
            }

            algorithm::commit(held, change);
        }

        if (!open.empty())
            templates.push_back(std::move(open));

        if (!templates.empty())
            out.push_back({ slot, std::move(templates) });

        open.clear();
        templates.clear();
        whole = zero;
        weight = zero;

        std::fill(refusals.begin(), refusals.end(),
            algorithm::refusal_t{});
    }

    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
