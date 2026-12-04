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
#ifndef LIBBITCOIN_DATABASE_QUERY_TX_POOL_CONFIRMABLE_IPP
#define LIBBITCOIN_DATABASE_QUERY_TX_POOL_CONFIRMABLE_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

TEMPLATE
tx_links CLASS::to_confirmable_parents(const tx_link& link) const NOEXCEPT
{
    return to_confirmable_relatives(link, true, false);
}

TEMPLATE
tx_links CLASS::to_confirmable_children(const tx_link& link) const NOEXCEPT
{
    return to_confirmable_relatives(link, false, false);
}

TEMPLATE
tx_links CLASS::to_confirmable_ancestors(const tx_link& link) const NOEXCEPT
{
    return to_confirmable_relatives(link, true, true);
}

TEMPLATE
tx_links CLASS::to_confirmable_descendants(const tx_link& link) const NOEXCEPT
{
    return to_confirmable_relatives(link, false, true);
}

TEMPLATE
bool CLASS::get_ancestor_totals(fee_totals& out,
    const tx_link& link) const NOEXCEPT
{
    return get_confirmable_totals(out, link, true);
}

TEMPLATE
bool CLASS::get_descendant_totals(fee_totals& out,
    const tx_link& link) const NOEXCEPT
{
    return get_confirmable_totals(out, link, false);
}

TEMPLATE
code CLASS::get_confirmable_txs(tx_links& out) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return error::success;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return error::integrity;

    const auto rows = possible_narrow_cast<link_t>(columns.cells.size());
    for (link_t row{}; row < rows; ++row)
    {
        const auto cell = algorithm::from_column(columns.cells[row]);
        if (!algorithm::is_present(cell))
            continue;

        out.push_back(tx_link{ store_.pool.get_key(guards.pool,
            pool_link{ row }) });
    }

    return error::success;
}

TEMPLATE
code CLASS::get_confirmable_times(pool_times& out) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return error::success;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return error::integrity;

    const auto rows = possible_narrow_cast<link_t>(columns.cells.size());
    for (link_t row{}; row < rows; ++row)
    {
        const auto cell = algorithm::from_column(columns.cells[row]);
        if (!algorithm::is_present(cell))
            continue;

        table::pool::record pooled{};
        if (!store_.pool.get(guards.pool, pool_link{ row }, pooled))
            return error::integrity;

        const tx_link tx{ store_.pool.get_key(guards.pool, pool_link{ row }) };
        out.push_back({ tx.value, pooled.time });
    }

    return error::success;
}

TEMPLATE
code CLASS::get_pooled_ancestry(pooled_rows& out,
    const tx_links& links) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return error::success;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return error::integrity;

    std::vector<link_t> pending{};
    pending.reserve(links.size());
    for (const tx_link link: links)
    {
        const auto row = store_.pool.first(guards.pool, link);
        if (row.is_terminal())
            return error::integrity;

        pending.push_back(possible_narrow_cast<link_t>(row.value));
    }

    std::unordered_set<link_t> seen{};
    while (!pending.empty())
    {
        const auto row = pending.back();
        pending.pop_back();
        if (!seen.insert(row).second)
            continue;

        const auto edges = algorithm::from_column(columns.edges[row]);
        const auto end = edges.first + edges.count;
        for (auto input = edges.first; input < end; ++input)
        {
            const auto parent = algorithm::from_column(columns.rows[input]);
            if (parent == algorithm::none)
                continue;

            const auto cell = algorithm::from_column(columns.cells[parent]);
            if (!algorithm::is_boundary(cell))
                pending.push_back(parent);
        }

        const tx_link tx{ store_.pool.get_key(guards.pool, pool_link{ row }) };
        out.push_back({ row, tx.value,
            algorithm::from_column(columns.totals[row]) });
    }

    std::ranges::sort(out, {}, &pooled_row::row);
    return error::success;
}

TEMPLATE
code CLASS::get_confirmable_fees(fee_rates& out) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return error::success;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return error::integrity;

    const auto rows = possible_narrow_cast<link_t>(columns.cells.size());
    for (link_t row{}; row < rows; ++row)
    {
        const auto cell = algorithm::from_column(columns.cells[row]);
        if (!algorithm::is_present(cell))
            continue;

        const auto totals = algorithm::from_column(columns.totals[row]);
        const size_t height = algorithm::from_column(columns.heights[row]);
        const auto bytes = ceilinged_divide<size_t>(totals.weight,
            chain::light_weight_factor);
        out.push_back({ bytes, totals.fee, height });
    }

    return error::success;
}

// A receipt is funded in an outcome that includes its tx, and spent in one
// that also includes a spender of it. That of a confirmed tx is funded by the
// chain, so only its spend is counted. Its spenders are rivals, so at most one
// is included, and value of an outcome is the sum of a weight of each member:
// what it receives less what it spends. Rival spenders are of one component,
// as is a row with its descendants, so a receipt is of at most one. Component
// over the limit funds none and spends each confirmed, or funds each and
// spends none.
TEMPLATE
code CLASS::get_unconfirmed_totals(address_totals& worst, address_totals& best,
    size_t& txs, const pool_receipts& receipts,
    size_t maximum_outcomes) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    using mask_t = algorithm::mask_t;
    constexpr auto none = algorithm::none;
    worst = {};
    best = {};
    txs = {};
    if (!store_.pool.enabled())
        return error::success;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return error::integrity;

    // Label of the row if present, labeled false if not in a component.
    const auto rows = columns.cells.size();
    const auto present = [&](link_t& label, bool& labeled,
        pool_link::integer row) NOEXCEPT
    {
        if (row >= rows)
            return false;

        label = algorithm::from_column(columns.cells[row]);
        labeled = algorithm::is_labeled(label);
        return algorithm::is_present(label);
    };

    const auto to_row = [&](tx_link::integer tx) NOEXCEPT
    {
        return store_.pool.first(guards.pool, tx_link{ tx }).value;
    };

    const auto fund = [](address_totals& totals, uint64_t value) NOEXCEPT
    {
        ++totals.funded_count;
        totals.funded_value = ceilinged_add(totals.funded_value, value);
    };

    const auto spend = [](address_totals& totals, uint64_t value) NOEXCEPT
    {
        ++totals.spent_count;
        totals.spent_value = ceilinged_add(totals.spent_value, value);
    };

    struct item { link_t row; bool pooled; uint64_t value; pool_links spenders; };
    std::map<link_t, std::vector<item>> components{};
    std::vector<pool_link::integer> counted{};
    for (const auto& receipt: receipts)
    {
        link_t label{};
        bool labeled{};
        const auto pooled = receipt.tx != tx_link::terminal;
        const auto row = pooled ? to_row(receipt.tx) : pool_link::terminal;
        if (pooled && !present(label, labeled, row))
            continue;

        if (pooled)
            counted.push_back(row);

        auto spent = false;
        auto component = labeled ? label : none;
        item next
        {
            labeled ? possible_narrow_cast<link_t>(row) : none,
            pooled,
            receipt.value,
            {}
        };

        for (const auto spender: receipt.spenders)
        {
            const auto from = to_row(spender);
            if (!present(label, labeled, from))
                continue;

            spent = true;
            counted.push_back(from);
            if (!labeled)
                continue;

            component = label;
            next.spenders.push_back(possible_narrow_cast<link_t>(from));
        }

        if (component != none)
        {
            components[component].push_back(std::move(next));
            continue;
        }

        if (pooled)
        {
            fund(worst, receipt.value);
            fund(best, receipt.value);
        }

        if (spent)
        {
            spend(worst, receipt.value);
            spend(best, receipt.value);
        }
    }

    std::sort(counted.begin(), counted.end());
    counted.erase(std::unique(counted.begin(), counted.end()), counted.end());
    txs = counted.size();

    std::vector<mask_t> outcomes{};
    const algorithm::graph_t graph{ columns };
    for (const auto& [label, items]: components)
    {
        algorithm::component_t component{};
        const auto exact = algorithm::collect(component, graph, label) &&
            algorithm::relate(component, graph) &&
            algorithm::outcomes(component) <= maximum_outcomes;

        if (!exact)
        {
            for (const auto& next: items)
                if (next.pooled)
                    fund(best, next.value);
                else
                    spend(worst, next.value);

            continue;
        }

        const auto member = [&](link_t row) NOEXCEPT
        {
            const std::array one_row{ row };
            return algorithm::members(component, one_row);
        };

        algorithm::weights_t weights{};
        for (const auto& next: items)
        {
            if (next.row != none)
                weights[right_zeros(member(next.row))] += next.value;

            for (const auto spender: next.spenders)
                weights[right_zeros(member(spender))] -= next.value;
        }

        // Receipt of a row not in component is funded in each outcome.
        const auto total = [&](address_totals& totals, mask_t outcome) NOEXCEPT
        {
            const auto within = [&](link_t row) NOEXCEPT
            {
                return to_bool(bit_and(outcome, member(row)));
            };

            for (const auto& next: items)
            {
                if (next.row != none && !within(next.row))
                    continue;

                if (next.pooled)
                    fund(totals, next.value);

                const auto& spenders = next.spenders;
                if (std::any_of(spenders.cbegin(), spenders.cend(), within))
                    spend(totals, next.value);
            }
        };

        size_t least{};
        size_t greatest{};
        algorithm::leaves(outcomes, component, graph, maximum_outcomes, {}, {});
        algorithm::range(least, greatest, outcomes, component, weights);
        total(worst, outcomes.at(least));
        total(best, outcomes.at(greatest));
    }

    return error::success;
}

// protected/static
// Edges are ordered by first input.
TEMPLATE
system::pool::algorithm::link_t CLASS::to_input_row(
    const system::pool::algorithm::columns_t& columns,
    system::pool::algorithm::link_t input) NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    const auto& edges = columns.edges;
    const auto after = std::upper_bound(edges.begin(), edges.end(), input,
        [](link_t at, const algorithm::edges_t& edge) NOEXCEPT
        {
            return at < algorithm::from_column(edge.first);
        });

    return possible_narrow_and_sign_cast<link_t>(std::distance(edges.begin(),
        std::prev(after)));
}

// protected/static
TEMPLATE
void CLASS::get_related_rows(pool_links& out,
    const system::pool::algorithm::columns_t& columns,
    system::pool::algorithm::link_t row, bool ancestors, bool all) NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    constexpr auto none = algorithm::none;
    out.clear();

    pool_links pending{ row };
    std::unordered_set<link_t> visited{ row };
    const auto push = [&](link_t next) NOEXCEPT
    {
        if (next == none)
            return;

        const auto cell = algorithm::from_column(columns.cells[next]);
        if (!algorithm::is_present(cell) || !visited.insert(next).second)
            return;

        out.push_back(next);
        if (all)
            pending.push_back(next);
    };

    while (!pending.empty())
    {
        const auto next = pending.back();
        pending.pop_back();
        if (ancestors)
        {
            const auto edges = algorithm::from_column(columns.edges[next]);
            const auto end = edges.first + edges.count;
            for (auto input = edges.first; input < end; ++input)
                push(algorithm::from_column(columns.rows[input]));

            continue;
        }

        auto input = algorithm::from_column(columns.children[next]);
        while (input != none)
        {
            push(to_input_row(columns, input));
            input = algorithm::from_column(columns.siblings[input]);
        }
    }
}

// protected/static
TEMPLATE
fee_totals CLASS::get_row_totals(
    const system::pool::algorithm::columns_t& columns,
    system::pool::algorithm::link_t row, const pool_links& rows) NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    fee_totals out{};
    const auto add = [&](algorithm::link_t at) NOEXCEPT
    {
        const auto totals = algorithm::from_column(columns.totals[at]);
        const auto bytes = ceilinged_divide<size_t>(totals.weight,
            chain::light_weight_factor);

        ++out.count;
        out.bytes = ceilinged_add(out.bytes, bytes);
        out.sigops = ceilinged_add<size_t>(out.sigops, totals.sigops);
        out.fee = ceilinged_add(out.fee, totals.fee);
    };

    add(row);
    for (const auto at: rows)
        add(at);

    return out;
}

// protected
TEMPLATE
tx_links CLASS::to_pool_txs(const memory& pool,
    const pool_links& rows) const NOEXCEPT
{
    tx_links out{};
    out.reserve(rows.size());
    for (const auto row: rows)
        out.push_back(tx_link{ store_.pool.get_key(pool, pool_link{ row }) });

    return out;
}

// protected
TEMPLATE
tx_links CLASS::to_confirmable_relatives(const tx_link& link, bool ancestors,
    bool all) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    if (!store_.pool.enabled())
        return {};

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards) || columns.cells.empty())
        return {};

    const auto row = store_.pool.first(guards.pool, link);
    if (row.value >= columns.cells.size())
        return {};

    pool_links rows{};
    get_related_rows(rows, columns,
        possible_narrow_cast<algorithm::link_t>(row.value), ancestors, all);

    return to_pool_txs(guards.pool, rows);
}

// protected
TEMPLATE
bool CLASS::get_confirmable_totals(fee_totals& out, const tx_link& link,
    bool ancestors) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    out = {};
    if (!store_.pool.enabled())
        return false;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards) || columns.cells.empty())
        return false;

    const auto row = store_.pool.first(guards.pool, link);
    if (row.value >= columns.cells.size())
        return false;

    pool_links rows{};
    const auto at = possible_narrow_cast<algorithm::link_t>(row.value);
    get_related_rows(rows, columns, at, ancestors, true);
    out = get_row_totals(columns, at, rows);
    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
