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
#ifndef LIBBITCOIN_DATABASE_STORE_REPORT_IPP
#define LIBBITCOIN_DATABASE_STORE_REPORT_IPP

#include <bitcoin/database/define.hpp>

// TODO: there are now headers that increase in size, so these need to be
// included in variable sizing reports.

namespace libbitcoin {
namespace database {

// public
TEMPLATE
void CLASS::report(const error_handler& handler) const NOEXCEPT
{
    const auto report = [&handler](const auto& file, table_t table) NOEXCEPT
    {
        auto ec = file.get_fault();
        if (!ec && to_bool(file.get_space()))
            ec = error::disk_full;

        handler(ec, table);
    };

    report(header_head_, table_t::header_head);
    report(header_body_, table_t::header_body);
    report(input_head_, table_t::input_head);
    report(input_body_, table_t::input_body);
    report(output_head_, table_t::output_head);
    report(output_body_, table_t::output_body);
    report(ins_head_, table_t::ins_head);
    report(ins_body_, table_t::ins_body);
    report(outs_head_, table_t::outs_head);
    report(*outs_body_, table_t::outs_body);
    report(tx_head_, table_t::tx_head);
    report(tx_body_, table_t::tx_body);
    report(txs_head_, table_t::txs_head);
    report(txs_body_, table_t::txs_body);
    report(candidate_head_, table_t::candidate_head);
    report(confirmed_head_, table_t::confirmed_head);
    report(strong_head_, table_t::strong_head);
    report(scan_head_, table_t::scan_head);
    report(scan_body_, table_t::scan_body);
    report(scan_prefix_head_, table_t::scan_prefix_head);
    report(scan_prefix_body_, table_t::scan_prefix_body);
    report(ecdsa0_head_, table_t::ecdsa0_head);
    report(ecdsa0_body_, table_t::ecdsa0_body);
    report(ecdsa1_head_, table_t::ecdsa1_head);
    report(ecdsa1_body_, table_t::ecdsa1_body);
    report(schnorr0_head_, table_t::schnorr0_head);
    report(schnorr0_body_, table_t::schnorr0_body);
    report(schnorr1_head_, table_t::schnorr1_head);
    report(schnorr1_body_, table_t::schnorr1_body);
    report(silent0_head_, table_t::silent0_head);
    report(silent0_body_, table_t::silent0_body);
    report(silent1_head_, table_t::silent1_head);
    report(silent1_body_, table_t::silent1_body);
    report(silent0_prefix_head_, table_t::silent0_prefix_head);
    report(silent0_prefix_body_, table_t::silent0_prefix_body);
    report(silent1_prefix_head_, table_t::silent1_prefix_head);
    report(silent1_prefix_body_, table_t::silent1_prefix_body);
    report(envelope_head_, table_t::envelope_head);
    report(duplicate_head_, table_t::duplicate_head);
    report(duplicate_body_, table_t::duplicate_body);
    report(prevalid0_head_, table_t::prevalid0_head);
    report(prevalid0_body_, table_t::prevalid0_body);
    report(prevalid1_head_, table_t::prevalid1_head);
    report(prevalid1_body_, table_t::prevalid1_body);
    report(presilent0_head_, table_t::presilent0_head);
    report(presilent0_body_, table_t::presilent0_body);
    report(presilent1_head_, table_t::presilent1_head);
    report(presilent1_body_, table_t::presilent1_body);
    report(prevout_head_, table_t::prevout_head);
    report(prevout_body_, table_t::prevout_body);
    report(state_head_, table_t::state_head);
    report(pool_head_, table_t::pool_head);
    report(pool_body_, table_t::pool_body);
    report(spends_head_, table_t::spends_head);
    report(pool_index_head_, table_t::pool_index_head);
    report(spends_index_head_, table_t::spends_index_head);
    report(spends_body_, table_t::spends_body);
    report(wtxid_head_, table_t::wtxid_head);
    report(wtxid_body_, table_t::wtxid_body);
    report(rig_head_, table_t::rig_head);
    report(rig_body_, table_t::rig_body);
    report(worker_head_, table_t::worker_head);
    report(worker_body_, table_t::worker_body);
    report(share_head_, table_t::share_head);
    report(share_body_, table_t::share_body);
    report(filter_bk_head_, table_t::filter_bk_head);
    report(filter_bk_body_, table_t::filter_bk_body);
    report(filter_tx_head_, table_t::filter_tx_head);
    report(filter_tx_body_, table_t::filter_tx_body);
}

// public
TEMPLATE
code CLASS::get_fault() const NOEXCEPT
{
    code ec{ error::success };
    if ((ec = header_head_.get_fault())) return ec;
    if ((ec = header_body_.get_fault())) return ec;
    if ((ec = input_head_.get_fault())) return ec;
    if ((ec = input_body_.get_fault())) return ec;
    if ((ec = output_head_.get_fault())) return ec;
    if ((ec = output_body_.get_fault())) return ec;
    if ((ec = ins_head_.get_fault())) return ec;
    if ((ec = ins_body_.get_fault())) return ec;
    if ((ec = outs_head_.get_fault())) return ec;
    if ((ec = outs_body_->get_fault())) return ec;
    if ((ec = tx_head_.get_fault())) return ec;
    if ((ec = tx_body_.get_fault())) return ec;
    if ((ec = txs_head_.get_fault())) return ec;
    if ((ec = txs_body_.get_fault())) return ec;
    if ((ec = candidate_head_.get_fault())) return ec;
    if ((ec = confirmed_head_.get_fault())) return ec;
    if ((ec = strong_head_.get_fault())) return ec;
    if ((ec = scan_head_.get_fault())) return ec;
    if ((ec = scan_body_.get_fault())) return ec;
    if ((ec = scan_prefix_head_.get_fault())) return ec;
    if ((ec = scan_prefix_body_.get_fault())) return ec;
    if ((ec = ecdsa0_head_.get_fault())) return ec;
    if ((ec = ecdsa0_body_.get_fault())) return ec;
    if ((ec = ecdsa1_head_.get_fault())) return ec;
    if ((ec = ecdsa1_body_.get_fault())) return ec;
    if ((ec = schnorr0_head_.get_fault())) return ec;
    if ((ec = schnorr0_body_.get_fault())) return ec;
    if ((ec = schnorr1_head_.get_fault())) return ec;
    if ((ec = schnorr1_body_.get_fault())) return ec;
    if ((ec = silent0_head_.get_fault())) return ec;
    if ((ec = silent0_body_.get_fault())) return ec;
    if ((ec = silent1_head_.get_fault())) return ec;
    if ((ec = silent1_body_.get_fault())) return ec;
    if ((ec = silent0_prefix_head_.get_fault())) return ec;
    if ((ec = silent0_prefix_body_.get_fault())) return ec;
    if ((ec = silent1_prefix_head_.get_fault())) return ec;
    if ((ec = silent1_prefix_body_.get_fault())) return ec;
    if ((ec = envelope_head_.get_fault())) return ec;
    if ((ec = duplicate_head_.get_fault())) return ec;
    if ((ec = duplicate_body_.get_fault())) return ec;
    if ((ec = prevalid0_head_.get_fault())) return ec;
    if ((ec = prevalid0_body_.get_fault())) return ec;
    if ((ec = prevalid1_head_.get_fault())) return ec;
    if ((ec = prevalid1_body_.get_fault())) return ec;
    if ((ec = presilent0_head_.get_fault())) return ec;
    if ((ec = presilent0_body_.get_fault())) return ec;
    if ((ec = presilent1_head_.get_fault())) return ec;
    if ((ec = presilent1_body_.get_fault())) return ec;
    if ((ec = prevout_head_.get_fault())) return ec;
    if ((ec = prevout_body_.get_fault())) return ec;
    if ((ec = state_head_.get_fault())) return ec;
    if ((ec = pool_head_.get_fault())) return ec;
    if ((ec = pool_body_.get_fault())) return ec;
    if ((ec = spends_head_.get_fault())) return ec;
    if ((ec = pool_index_head_.get_fault())) return ec;
    if ((ec = spends_index_head_.get_fault())) return ec;
    if ((ec = spends_body_.get_fault())) return ec;
    if ((ec = wtxid_head_.get_fault())) return ec;
    if ((ec = wtxid_body_.get_fault())) return ec;
    if ((ec = rig_head_.get_fault())) return ec;
    if ((ec = rig_body_.get_fault())) return ec;
    if ((ec = worker_head_.get_fault())) return ec;
    if ((ec = worker_body_.get_fault())) return ec;
    if ((ec = share_head_.get_fault())) return ec;
    if ((ec = share_body_.get_fault())) return ec;
    if ((ec = filter_bk_head_.get_fault())) return ec;
    if ((ec = filter_bk_body_.get_fault())) return ec;
    if ((ec = filter_tx_head_.get_fault())) return ec;
    if ((ec = filter_tx_body_.get_fault())) return ec;
    return ec;
}

// public
TEMPLATE
size_t CLASS::get_space() const NOEXCEPT
{
    size_t total{};
    const auto space = [&total](auto& storage) NOEXCEPT
    {
        total = system::ceilinged_add(total, storage.get_space());
    };

    space(header_head_);
    space(header_body_);
    space(input_head_);
    space(input_body_);
    space(output_head_);
    space(output_body_);
    space(ins_head_);
    space(ins_body_);
    space(outs_head_);
    space(*outs_body_);
    space(tx_head_);
    space(tx_body_);
    space(txs_head_);
    space(txs_body_);
    space(candidate_head_);
    space(confirmed_head_);
    space(strong_head_);
    space(scan_head_);
    space(scan_body_);
    space(scan_prefix_head_);
    space(scan_prefix_body_);
    space(ecdsa0_head_);
    space(ecdsa0_body_);
    space(ecdsa1_head_);
    space(ecdsa1_body_);
    space(schnorr0_head_);
    space(schnorr0_body_);
    space(schnorr1_head_);
    space(schnorr1_body_);
    space(silent0_head_);
    space(silent0_body_);
    space(silent1_head_);
    space(silent1_body_);
    space(silent0_prefix_head_);
    space(silent0_prefix_body_);
    space(silent1_prefix_head_);
    space(silent1_prefix_body_);
    space(envelope_head_);
    space(duplicate_head_);
    space(duplicate_body_);
    space(prevalid0_head_);
    space(prevalid0_body_);
    space(prevalid1_head_);
    space(prevalid1_body_);
    space(presilent0_head_);
    space(presilent0_body_);
    space(presilent1_head_);
    space(presilent1_body_);
    space(prevout_head_);
    space(prevout_body_);
    space(state_head_);
    space(pool_head_);
    space(pool_body_);
    space(spends_head_);
    space(pool_index_head_);
    space(spends_index_head_);
    space(spends_body_);
    space(wtxid_head_);
    space(wtxid_body_);
    space(rig_head_);
    space(rig_body_);
    space(worker_head_);
    space(worker_body_);
    space(share_head_);
    space(share_body_);
    space(filter_bk_head_);
    space(filter_bk_body_);
    space(filter_tx_head_);
    space(filter_tx_body_);

    return total;
}

} // namespace database
} // namespace libbitcoin

#endif
