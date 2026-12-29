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
bool CLASS::get_confirmable_parents(tx_links& out, const tx_link& link,
    bool conflicts) const NOEXCEPT
{
    return get_confirmable_relatives(out, link, true, false, conflicts);
}

TEMPLATE
bool CLASS::get_confirmable_children(tx_links& out, const tx_link& link,
    bool conflicts) const NOEXCEPT
{
    return get_confirmable_relatives(out, link, false, false, conflicts);
}

TEMPLATE
bool CLASS::get_confirmable_ancestors(tx_links& out, const tx_link& link,
    bool conflicts) const NOEXCEPT
{
    return get_confirmable_relatives(out, link, true, true, conflicts);
}

TEMPLATE
bool CLASS::get_confirmable_descendants(tx_links& out, const tx_link& link,
    bool conflicts) const NOEXCEPT
{
    return get_confirmable_relatives(out, link, false, true, conflicts);
}

TEMPLATE
bool CLASS::get_ancestor_totals(fee_totals& out, const tx_link& link,
    bool conflicts) const NOEXCEPT
{
    return get_confirmable_totals(out, link, true, conflicts);
}

TEMPLATE
bool CLASS::get_descendant_totals(fee_totals& out, const tx_link& link,
    bool conflicts) const NOEXCEPT
{
    return get_confirmable_totals(out, link, false, conflicts);
}

TEMPLATE
bool CLASS::get_confirmable_txs(tx_links& out, bool conflicts) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    const auto marks = get_pool_marks(columns, conflicts);

    const auto rows = possible_narrow_cast<link_t>(marks.size());
    for (link_t row{}; row < rows; ++row)
    {
        if (marks[row] != algorithm::mark::unmarked)
            continue;

        const tx_link tx{ store_.pool.get_key(guards.pool, pool_link{ row }) };
        out.push_back(tx);
    }

    return true;
}

TEMPLATE
bool CLASS::get_confirmable_times(pool_times& out,
    bool conflicts) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    const auto marks = get_pool_marks(columns, conflicts);

    const auto rows = possible_narrow_cast<link_t>(marks.size());
    for (link_t row{}; row < rows; ++row)
    {
        if (marks[row] != algorithm::mark::unmarked)
            continue;

        table::pool::record pooled{};
        if (!store_.pool.get(guards.pool, pool_link{ row }, pooled))
            return false;

        const tx_link tx{ store_.pool.get_key(guards.pool, pool_link{ row }) };
        out.push_back({ tx.value, pooled.time });
    }

    return true;
}

TEMPLATE
bool CLASS::get_pooled_ancestry(pooled_rows& out,
    const tx_links& links) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    pool_links pending{};
    pending.reserve(links.size());
    for (const tx_link link: links)
    {
        const auto fk = store_.pool.first(guards.pool, link);
        if (fk.is_terminal())
            return false;

        pending.push_back(possible_narrow_cast<link_t>(fk.value));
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
        const auto totals = algorithm::from_column(columns.totals[row]);
        out.push_back({ row, tx.value, totals });
    }

    std::ranges::sort(out, {}, &pooled_row::link);
    return true;
}

TEMPLATE
bool CLASS::get_confirmable_fees(fee_rates& out, bool conflicts) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    out.clear();
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    const auto marks = get_pool_marks(columns, conflicts);

    const auto rows = possible_narrow_cast<link_t>(marks.size());
    for (link_t row{}; row < rows; ++row)
    {
        if (marks[row] != algorithm::mark::unmarked)
            continue;

        const auto totals = algorithm::from_column(columns.totals[row]);
        const size_t height = algorithm::from_column(columns.heights[row]);
        const auto bytes = ceilinged_divide<size_t>(totals.weight,
            chain::light_weight_factor);
        out.push_back({ bytes, totals.fee, height });
    }

    return true;
}

TEMPLATE
bool CLASS::get_unconfirmed_totals(address_totals& out, size_t& txs,
    size_t& confirmable, const pool_receipts& receipts,
    pool_outcome outcome) const NOEXCEPT
{
    pool_choices choices{};
    return get_unconfirmed_totals(out, txs, confirmable, choices, receipts,
        outcome);
}

TEMPLATE
bool CLASS::get_pool_components(pool_components& out,
    const pool_receipts& receipts) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    using mask_t = algorithm::mask_t;
    out.clear();
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    struct weight { link_t row; uint64_t value; bool spent; };
    std::map<link_t, std::vector<weight>> labels{};
    const auto rows = columns.cells.size();
    const auto add = [&](tx_link::integer tx, uint64_t value,
        bool spent) NOEXCEPT
    {
        const auto fk = store_.pool.first(guards.pool, tx_link{ tx });
        if (fk.value >= rows)
            return;

        const auto label = algorithm::from_column(columns.cells[fk.value]);
        if (algorithm::is_labeled(label))
            labels[label].push_back(
            {
                possible_narrow_cast<link_t>(fk.value), value, spent
            });
    };

    for (const auto& receipt: receipts)
    {
        if (receipt.tx != tx_link::terminal)
            add(receipt.tx, receipt.value, false);

        for (const auto spender: receipt.spenders)
            add(spender, receipt.value, true);
    }

    const auto to_txs = [&](const algorithm::component_t& component,
        mask_t mask) NOEXCEPT
    {
        pool_links members{};
        for (size_t member{}; member < component.count; ++member)
            if (get_right(mask, member))
                members.push_back(component.rows[member]);

        return to_pool_txs(guards.pool, members);
    };

    out.reserve(labels.size());
    std::vector<mask_t> outcomes{};
    const algorithm::graph_t graph{ columns };
    for (const auto& [label, weights]: labels)
    {
        algorithm::component_t component{};
        const auto complete = algorithm::collect(component, graph, label);
        const auto related = complete && algorithm::relate(component, graph);
        const auto first = component.rows.cbegin();
        const pool_links members(first, std::next(first, component.count));

        auto& next = out.emplace_back();
        next.txs = to_pool_txs(guards.pool, members);
        next.complete = complete;
        if (related &&
            algorithm::outcomes(component) <= store_.maximum_outcomes())
            algorithm::leaves(outcomes, component, graph,
                store_.maximum_outcomes(), store_.cutoff_rate(),
                store_.bytes_per_sigop());
        else
            outcomes.clear();

        next.exact = !outcomes.empty();
        if (next.exact)
        {
            algorithm::weights_t sums{};
            for (const auto& item: weights)
            {
                const std::array one_row{ item.row };
                const auto bit = right_zeros(algorithm::members(component,
                    one_row));

                if (item.spent)
                    sums[bit] -= item.value;
                else
                    sums[bit] += item.value;
            }

            size_t least{};
            size_t most{};
            algorithm::range(least, most, outcomes, component, sums);
            next.pessimistic = to_txs(component, outcomes.at(least));
            next.optimistic = to_txs(component, outcomes.at(most));
        }

        mask_t chosen{};
        algorithm::component_t choice{};
        if (algorithm::choose(chosen, choice, graph, label,
            store_.maximum_outcomes(), store_.cutoff_rate(),
            store_.bytes_per_sigop()))
        {
            next.expected = to_txs(choice, chosen);
            continue;
        }

        pool_links lost{};
        algorithm::yield(lost, graph, label, store_.maximum_outcomes(),
            store_.cutoff_rate(), store_.bytes_per_sigop());

        pool_links kept{};
        for (const auto member: members)
            if (!std::binary_search(lost.cbegin(), lost.cend(), member))
                kept.push_back(member);

        next.expected = to_pool_txs(guards.pool, kept);
    }

    return true;
}

// protected
TEMPLATE
bool CLASS::get_unconfirmed_totals(address_totals& out, size_t& txs,
    size_t& confirmable, pool_choices& choices, const pool_receipts& receipts,
    pool_outcome outcome) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    out = {};
    txs = {};
    confirmable = {};
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    if (outcome == pool_outcome::expected)
        get_chosen_totals(out, txs, confirmable, choices, columns, guards.pool,
            receipts);
    else
        get_valued_totals(out, txs, confirmable, choices, columns, guards.pool,
            receipts, outcome == pool_outcome::optimistic);

    return true;
}

// protected
// A receipt is funded in an outcome that includes its tx, and spent in one
// that also includes a spender of it. That of a confirmed tx is funded by the
// chain, so only its spend is counted. Its spenders are rivals, so at most one
// is included, and value of an outcome is the sum of a weight of each member:
// what it receives less what it spends. Rival spenders are of one component,
// as is a row with its descendants, so a receipt is of at most one. Component
// over the limit funds none and spends each confirmed, or funds each and
// spends none, while its outcome is chosen among those the template lists.
TEMPLATE
void CLASS::get_valued_totals(address_totals& out, size_t& txs,
    size_t& confirmable, pool_choices& choices, const pool_columns& columns,
    const memory& pool, const pool_receipts& receipts,
    bool greatest) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    using mask_t = algorithm::mask_t;
    constexpr auto none = algorithm::none;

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
        return store_.pool.first(pool, tx_link{ tx }).value;
    };

    const auto fund = [&](uint64_t value) NOEXCEPT
    {
        ++out.funded_count;
        out.funded_value = ceilinged_add(out.funded_value, value);
    };

    const auto spend = [&](uint64_t value) NOEXCEPT
    {
        ++out.spent_count;
        out.spent_value = ceilinged_add(out.spent_value, value);
    };

    struct item { link_t row; bool pooled; uint64_t value; pool_links spenders; };
    std::map<link_t, std::vector<item>> components{};
    pool_links counted{};
    for (const auto& receipt: receipts)
    {
        link_t label{};
        bool labeled{};
        const auto pooled = receipt.tx != tx_link::terminal;
        const auto row = pooled ? to_row(receipt.tx) : pool_link::terminal;
        if (pooled && !present(label, labeled, row))
            continue;

        if (pooled)
            counted.push_back(possible_narrow_cast<link_t>(row));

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
            counted.push_back(possible_narrow_cast<link_t>(from));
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
            fund(receipt.value);

        if (spent)
            spend(receipt.value);
    }

    std::vector<mask_t> outcomes{};
    const algorithm::graph_t graph{ columns };
    for (const auto& [label, items]: components)
    {
        auto& choice = choices[label];
        auto& component = choice.component;
        const auto related = algorithm::collect(component, graph, label) &&
            algorithm::relate(component, graph);
        const auto exact = related &&
            algorithm::outcomes(component) <= store_.maximum_outcomes();

        if (!exact)
        {
            for (const auto& next: items)
                if (greatest && next.pooled)
                    fund(next.value);
                else if (!greatest && !next.pooled)
                    spend(next.value);
        }

        algorithm::leaves(outcomes, component, graph,
            related ? store_.maximum_outcomes() : zero, store_.cutoff_rate(),
            store_.bytes_per_sigop());

        if (outcomes.empty())
            continue;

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

        size_t least{};
        size_t most{};
        algorithm::range(least, most, outcomes, component, weights);
        choice.outcome = outcomes.at(greatest ? most : least);
        if (!exact)
            continue;

        // Receipt of a row not in component is funded in each outcome.
        const auto within = [&](link_t row) NOEXCEPT
        {
            return to_bool(bit_and(choice.outcome, member(row)));
        };

        for (const auto& next: items)
        {
            if (next.row != none && !within(next.row))
                continue;

            if (next.pooled)
                fund(next.value);

            const auto& spenders = next.spenders;
            if (std::any_of(spenders.cbegin(), spenders.cend(), within))
                spend(next.value);
        }
    }

    const auto chosen = [&](link_t row) NOEXCEPT
    {
        return is_chosen(choices, columns, row);
    };

    std::sort(counted.begin(), counted.end());
    counted.erase(std::unique(counted.begin(), counted.end()), counted.end());
    confirmable = counted.size();
    txs = possible_narrow_and_sign_cast<size_t>(std::count_if(counted.cbegin(),
        counted.cend(), chosen));
}

// protected
TEMPLATE
void CLASS::get_chosen_totals(address_totals& out, size_t& txs,
    size_t& confirmable, pool_choices& choices, const pool_columns& columns,
    const memory& pool, const pool_receipts& receipts) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    const auto rows = columns.cells.size();
    const auto present = [&](pool_link::integer row) NOEXCEPT
    {
        return row < rows && algorithm::is_present(algorithm::from_column(
            columns.cells[possible_narrow_cast<link_t>(row)]));
    };

    const auto presented = [&](pool_link::integer row) NOEXCEPT
    {
        return is_chosen(choices, columns, possible_narrow_cast<link_t>(row));
    };

    const auto to_row = [&](tx_link::integer tx) NOEXCEPT
    {
        return store_.pool.first(pool, tx_link{ tx }).value;
    };

    const auto count = [](pool_links& rows) NOEXCEPT
    {
        std::sort(rows.begin(), rows.end());
        rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
        return rows.size();
    };

    // A spender of a receipt not funded is not presented.
    pool_links counted{};
    pool_links pooled_rows{};
    for (const auto& receipt: receipts)
    {
        const auto pooled = receipt.tx != tx_link::terminal;
        const auto row = pooled ? to_row(receipt.tx) : pool_link::terminal;
        if (pooled && !present(row))
            continue;

        const auto funded = !pooled || presented(row);
        if (pooled)
            pooled_rows.push_back(row);

        if (pooled && funded)
        {
            counted.push_back(row);
            ++out.funded_count;
            out.funded_value = ceilinged_add(out.funded_value, receipt.value);
        }

        auto spent = false;
        for (const auto spender: receipt.spenders)
        {
            const auto from = to_row(spender);
            if (!present(from))
                continue;

            pooled_rows.push_back(from);
            if (!funded || !presented(from))
                continue;

            spent = true;
            counted.push_back(from);
        }

        if (spent)
        {
            ++out.spent_count;
            out.spent_value = ceilinged_add(out.spent_value, receipt.value);
        }
    }

    txs = count(counted);
    confirmable = count(pooled_rows);
}

// protected
TEMPLATE
bool CLASS::is_chosen(pool_choices& choices, const pool_columns& columns,
    pool_link::integer row) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    const auto label = algorithm::from_column(columns.cells[row]);
    if (!algorithm::is_labeled(label))
        return algorithm::is_present(label);

    auto choice = choices.find(label);
    if (choice == choices.end())
    {
        choice = choices.try_emplace(label).first;
        auto& next = choice->second;
        const algorithm::graph_t graph{ columns };
        if (!algorithm::choose(next.outcome, next.component, graph, label,
            store_.maximum_outcomes(), store_.cutoff_rate(),
            store_.bytes_per_sigop()))
        {
            next.outcome = {};
            next.yielded = true;
            algorithm::yield(next.lost, graph, label,
                store_.maximum_outcomes(), store_.cutoff_rate(),
                store_.bytes_per_sigop());
        }
    }

    if (choice->second.yielded)
        return !std::binary_search(choice->second.lost.cbegin(),
            choice->second.lost.cend(), row);

    const std::array one_row{ row };
    return to_bool(bit_and(choice->second.outcome,
        algorithm::members(choice->second.component, one_row)));
}

// protected
TEMPLATE
typename CLASS::pool_filter CLASS::to_pool_filter(pool_choices& choices,
    const pool_columns& columns, bool conflicts) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    if (conflicts)
        return [&columns](link_t row) NOEXCEPT
        {
            return algorithm::is_present(
                algorithm::from_column(columns.cells[row]));
        };

    return [this, &choices, &columns](link_t row) NOEXCEPT
    {
        return is_chosen(choices, columns, row);
    };
}

// protected
TEMPLATE
typename CLASS::pool_marks CLASS::get_pool_marks(const pool_columns& columns,
    bool conflicts) const NOEXCEPT
{
    using algorithm = system::pool::algorithm;
    using link_t = algorithm::link_t;
    using mark = algorithm::mark;
    pool_marks marks(columns.cells.size());
    if (conflicts)
    {
        std::transform(columns.cells.begin(), columns.cells.end(),
            marks.begin(), [](link_t cell) NOEXCEPT
            {
                return algorithm::is_present(algorithm::from_column(cell)) ?
                    mark::unmarked : mark::excluded;
            });

        return marks;
    }

    pool_links owners{};
    auto owned = columns;
    algorithm::owners(owners, owned);
    owned.owners = owners;
    algorithm::resolve(marks, owned, store_.maximum_outcomes(),
        store_.cutoff_rate(), store_.bytes_per_sigop());

    return marks;
}

// protected/static
// Edges are ordered by first input.
TEMPLATE
pool_link::integer CLASS::to_input_row(const pool_columns& columns,
    spends_link::integer input) NOEXCEPT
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
void CLASS::get_related_rows(pool_links& out, const pool_columns& columns,
    pool_link::integer row, bool ancestors, bool all,
    const pool_filter& presented) NOEXCEPT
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

        if (!visited.insert(next).second || !presented(next))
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
fee_totals CLASS::get_row_totals(const pool_columns& columns,
    pool_link::integer row, const pool_links& rows) NOEXCEPT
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
bool CLASS::get_confirmable_relatives(tx_links& out, const tx_link& link,
    bool ancestors, bool all, bool conflicts) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    out.clear();
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    if (columns.cells.empty())
        return true;

    const auto fk = store_.pool.first(guards.pool, link);
    if (fk.value >= columns.cells.size())
        return true;

    pool_links rows{};
    pool_choices choices{};
    get_related_rows(rows, columns,
        possible_narrow_cast<algorithm::link_t>(fk.value), ancestors, all,
        to_pool_filter(choices, columns, conflicts));

    out = to_pool_txs(guards.pool, rows);
    return true;
}

// protected
TEMPLATE
bool CLASS::get_confirmable_totals(fee_totals& out, const tx_link& link,
    bool ancestors, bool conflicts) const NOEXCEPT
{
    using namespace system;
    using algorithm = system::pool::algorithm;
    out = {};
    if (!store_.pool.enabled())
        return true;

    pool_guards guards{};
    algorithm::columns_t columns{};
    if (!get_pool_columns(columns, guards))
        return false;

    if (columns.cells.empty())
        return true;

    const auto fk = store_.pool.first(guards.pool, link);
    if (fk.value >= columns.cells.size())
        return true;

    pool_links rows{};
    pool_choices choices{};
    const auto at = possible_narrow_cast<algorithm::link_t>(fk.value);
    get_related_rows(rows, columns, at, ancestors, true,
        to_pool_filter(choices, columns, conflicts));

    out = get_row_totals(columns, at, rows);
    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
