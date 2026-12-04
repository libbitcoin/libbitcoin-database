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
#ifndef LIBBITCOIN_DATABASE_QUERY_FEE_RATE_IPP
#define LIBBITCOIN_DATABASE_QUERY_FEE_RATE_IPP

#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

// tx/block fee rates
// ----------------------------------------------------------------------------
// server

TEMPLATE
bool CLASS::get_tx_fees(fee_rate& out, const tx_link& link) const NOEXCEPT
{
    if (pool.get_pooled_fee(out.fee, out.pooled_height, link))
        return get_tx_virtual_size(out.bytes, link);

    return get_prevout_fees(out, link);
}

TEMPLATE
bool CLASS::get_prevout_fees(fee_rate& out, const tx_link& link) const NOEXCEPT
{
    // This is somehow ~15-20% less efficient.
    ////return get_tx_virtual_size(out.bytes, link) && get_tx_fee(out.fee, link);
    const auto tx = get_transaction(link, false);
    if (!tx || tx->is_coinbase() || !populate_without_metadata(*tx))
        return false;

    out.bytes = tx->virtual_size();
    out.fee = tx->fee();
    out.pooled_height = max_size_t;
    return true;
}

TEMPLATE
bool CLASS::get_block_fees(fee_rates& out,
    const header_link& link) const NOEXCEPT
{
    out.clear();
    table::txs::get_txs txs{};
    if (!store_.txs.at(to_txs(link), txs) || (txs.tx_fks.size() < one))
        return false;

    out.resize(sub1(txs.tx_fks.size()));
    const auto end = txs.tx_fks.cend();
    auto rate = out.begin();

    // Skip coinbase.
    for (auto tx = std::next(txs.tx_fks.cbegin()); tx != end; ++tx)
        if (!get_tx_fees(*rate++, *tx))
            return false;

    return true;
}

} // namespace database
} // namespace libbitcoin

#endif
