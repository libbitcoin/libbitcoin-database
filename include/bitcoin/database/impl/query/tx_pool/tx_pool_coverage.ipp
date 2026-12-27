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

TEMPLATE
code CLASS::get_pool_coverage(bool& out,
    const system::chain::transaction_cptrs& txs,
    const std::vector<bool>& stored, const context& ctx, uint64_t rate,
    const pool_totals& limit) const NOEXCEPT
{
    out = false;
    if (!store_.pool.enabled())
    {
        out = true;
        return error::success;
    }

    pool_graph graph{};
    std::vector<size_t> measured{};
    for (size_t index{}; index < txs.size(); ++index)
    {
        if (stored.at(index))
            continue;

        if (!get_pool_candidate(graph, *txs.at(index), ctx))
            return error::integrity;

        measured.push_back(sub1(graph.candidates.size()));
    }

    return get_pool_coverage(out, graph, {}, measured, rate, limit);
}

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
code CLASS::get_pool_coverage(bool& out, const pool_graph& graph,
    const std::vector<size_t>& given, const std::vector<size_t>& measured,
    uint64_t rate, const pool_totals& limit) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    using views_t = algorithm::views_t;
    constexpr auto none = algorithm::none;
    out = false;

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

    std::vector<link_t> present{};
    std::vector<link_t> candidates{};
    present.reserve(given.size() + measured.size());
    candidates.reserve(measured.size());
    for (const auto at: given)
        present.push_back(graph.candidates.at(at));

    for (const auto at: measured)
    {
        present.push_back(graph.candidates.at(at));
        candidates.push_back(graph.candidates.at(at));
    }

    // A candidate with an absent parent cannot be confirmed.
    for (const auto candidate: candidates)
    {
        const auto offset = candidate - rows;
        const auto slice = algorithm::from_column(graph.edges.at(offset));
        for (auto at = slice.first; at < slice.first + slice.count; ++at)
        {
            const auto input = at - inputs;
            const auto parent = algorithm::from_column(graph.rows.at(input));
            if (parent == none || parent >= rows)
                continue;

            const auto cell = algorithm::from_column(g.table.cells[parent]);
            if (algorithm::is_absent(cell))
                return error::success;
        }
    }

    for (auto& cell: g.extra.cells)
        cell = algorithm::to_column(algorithm::absent);

    algorithm::initialize(g, present);

    // Our pool is one view, holding every row but the measured candidates.
    constexpr views_t ours{ one };
    const std::array<uint64_t, one> rates{ rate };
    const std::unordered_set<link_t> lacked(candidates.begin(),
        candidates.end());

    const algorithm::pools_t pools{ ours, rates, limit,
        store_.bytes_per_sigop(), store_.maximum_outcomes() };

    const auto coverage = algorithm::coverage(g, candidates, pools,
        [&](link_t row) NOEXCEPT
        {
            return lacked.contains(row) ? views_t{} : ours;
        });

    if (is_nonzero(coverage.limited))
        return error::pool_limit;

    out = is_nonzero(coverage.covered);
    return error::success;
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
bool CLASS::get_pool_relay(pooled_rows& out, std::vector<uint64_t>& lacking,
    uint64_t& covered, const tx_links& links, uint64_t slots,
    const std::span<const uint64_t>& marks,
    const std::span<const uint64_t>& rates,
    const pool_totals& limit) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    using views_t = algorithm::views_t;
    out.clear();
    lacking.clear();
    covered = {};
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

    const algorithm::pools_t pools{ slots, rates, limit,
        store_.bytes_per_sigop(), store_.maximum_outcomes() };

    const auto coverage = algorithm::coverage(g, rows, pools,
        [&](link_t row) NOEXCEPT
        {
            return row < marks.size() ? marks[row] : views_t{};
        });

    std::vector<std::pair<link_t, views_t>> lacked{};
    lacked.reserve(coverage.ancestry.size());
    for (size_t at{}; at < coverage.ancestry.size(); ++at)
        if (is_nonzero(coverage.lacks.at(at)))
            lacked.emplace_back(coverage.ancestry.at(at),
                coverage.lacks.at(at));

    covered = coverage.covered;
    std::sort(lacked.begin(), lacked.end());
    out.reserve(lacked.size());
    lacking.reserve(lacked.size());
    for (const auto& [row, lack]: lacked)
    {
        const tx_link tx{ store_.pool.get_key(guards.pool, pool_link{ row }) };
        lacking.push_back(lack);
        const auto totals = algorithm::from_column(g.table.totals[row]);
        out.push_back({ row, tx.value, totals });
    }

    return true;
}

TEMPLATE
bool CLASS::get_pool_limit(pool_limit& out, const pool_graph& graph,
    const std::vector<size_t>& measured,
    const pool_totals& limit) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using check = pool_limit::check;
    out = {};

    {
        pool_guards guards{};
        auto g = graph.graph;
        if (!get_pool_columns(g.table, guards))
            return false;

        for (const auto at: measured)
        {
            pool_totals sum{};
            algorithm::component_t component{};
            auto failed = check::none;
            if (!algorithm::collect(component, g, graph.candidates.at(at)))
                failed = check::collect;
            else if (!algorithm::relate(component, g))
                failed = check::relate;
            else if (is_nonzero(component.contests) &&
                !algorithm::ancestry(sum, g, component, limit))
                failed = check::ancestry;
            else if (is_zero(store_.maximum_outcomes()))
                failed = check::outcomes;

            if (failed == check::none)
                continue;

            const auto related = failed == check::ancestry ||
                failed == check::outcomes;

            out.failed = failed;
            out.candidate = at;
            out.outcomes = related ? algorithm::outcomes(component) : zero;
            out.sum = sum;
            out.component = component;
            break;
        }
    }

    out.wtxids.reserve(out.component.count);
    for (size_t at{}; at < out.component.count; ++at)
    {
        const auto row = out.component.rows.at(at);
        out.wtxids.push_back(row < graph.table_rows ?
            get_pooled_wtxid_(pool_link{ row }) : hash_digest{});
    }

    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
