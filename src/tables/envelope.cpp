/**
 * Copyright (c) 2011-2027 libbitcoin developers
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
#include <bitcoin/database/tables/envelope.hpp>

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/settings.hpp>

namespace libbitcoin {
namespace database {

using namespace system;

// The version is fixed width, so it is written as segments, not as text.
const system::config::version envelope::compiled
{
    schema::version.at(0),
    schema::version.at(1),
    schema::version.at(2),
    schema::version.at(3)
};

const system::config::version envelope::migratable
{
    schema::migratable.at(0),
    schema::migratable.at(1),
    schema::migratable.at(2),
    schema::migratable.at(3)
};

bool envelope::is_readable(const system::config::version& schema) NOEXCEPT
{
    return schema >= migratable && schema <= compiled;
}

config::version envelope::get_schema(const data_chunk& data) NOEXCEPT
{
    if (data.size() < 4 * sizeof(uint32_t))
        return {};

    read::bytes::copy source{ data };
    const auto major = source.read_little_endian<uint32_t>();
    const auto minor = source.read_little_endian<uint32_t>();
    const auto subminor = source.read_little_endian<uint32_t>();
    const auto patch = source.read_little_endian<uint32_t>();
    return { major, minor, subminor, patch };
}

// Soft forks
// ----------------------------------------------------------------------------

struct soft_fork
{
    bool forks::* setting;
    uint32_t rule;
    std::string_view name;
};

constexpr std::array soft_forks
{
    soft_fork{ &forks::bip16, chain::flags::bip16_rule, "bip16" },
    soft_fork{ &forks::bip30, chain::flags::bip30_rule, "bip30" },
    soft_fork{ &forks::bip42, chain::flags::bip42_rule, "bip42" },
    soft_fork{ &forks::bip34, chain::flags::bip34_rule, "bip34" },
    soft_fork{ &forks::bip65, chain::flags::bip65_rule, "bip65" },
    soft_fork{ &forks::bip66, chain::flags::bip66_rule, "bip66" },
    soft_fork{ &forks::bip68, chain::flags::bip68_rule, "bip68" },
    soft_fork{ &forks::bip112, chain::flags::bip112_rule, "bip112" },
    soft_fork{ &forks::bip113, chain::flags::bip113_rule, "bip113" },
    soft_fork{ &forks::bip141, chain::flags::bip141_rule, "bip141" },
    soft_fork{ &forks::bip143, chain::flags::bip143_rule, "bip143" },
    soft_fork{ &forks::bip147, chain::flags::bip147_rule, "bip147" },
    soft_fork{ &forks::bip341, chain::flags::bip341_rule, "bip341" },
    soft_fork{ &forks::bip342, chain::flags::bip342_rule, "bip342" },
    soft_fork
    {
        &forks::bip54_timewarp, chain::flags::bip54_timewarp_rule,
        "bip54_timewarp"
    },
    soft_fork
    {
        &forks::bip54_timespan, chain::flags::bip54_timespan_rule,
        "bip54_timespan"
    },
    soft_fork
    {
        &forks::bip54_sigops, chain::flags::bip54_sigops_rule,
        "bip54_sigops"
    },
    soft_fork
    {
        &forks::bip54_txsize, chain::flags::bip54_txsize_rule,
        "bip54_txsize"
    },
    soft_fork
    {
        &forks::bip54_coinbase, chain::flags::bip54_coinbase_rule,
        "bip54_coinbase"
    },
    soft_fork{ &forks::bip360, chain::flags::bip360_rule, "bip360" },
    soft_fork{ &forks::bip_csmux, chain::flags::bip_csmux_rule, "bip_csmux" },
    soft_fork{ &forks::bip_panic, chain::flags::bip_panic_rule, "bip_panic" },
    soft_fork{ &forks::bip_p521, chain::flags::bip_p521_rule, "bip_p521" }
};

void envelope::get_changes(uint32_t& added, uint32_t& removed,
    const system::forks& stored, const system::forks& configured) NOEXCEPT
{
    added = zero;
    removed = zero;
    for (const auto& fork: soft_forks)
    {
        if (configured.*fork.setting && !(stored.*fork.setting))
            added = bit_or(added, fork.rule);
        else if (stored.*fork.setting && !(configured.*fork.setting))
            removed = bit_or(removed, fork.rule);
    }
}

system::forks envelope::set_changes(const system::forks& stored,
    const system::forks& configured) NOEXCEPT
{
    auto out = stored;
    for (const auto& fork: soft_forks)
        out.*fork.setting = configured.*fork.setting;

    return out;
}

string_list envelope::to_names(uint32_t rules) NOEXCEPT
{
    string_list out{};
    for (const auto& fork: soft_forks)
        if (is_nonzero(bit_and(rules, fork.rule)))
            out.emplace_back(fork.name);

    return out;
}

// Migration steps
// ----------------------------------------------------------------------------
// Each step written against fixed layout of its own schema, retained until that
// schema is no longer migratable.

static void set_schema(data_chunk& data,
    const config::version& schema) NOEXCEPT
{
    write::bytes::copy sink{ data };
    for (const auto segment: schema.segments())
        sink.write_little_endian<uint32_t>(segment);
}

// The envelope layout is unchanged.
bool envelope::migrate_4_0_30_to_4_0_31(data_chunk& data) NOEXCEPT
{
    set_schema(data, { 4, 0, 31, 0 });
    return true;
}

// require_witness precedes silent_start_height.
bool envelope::migrate_4_0_31_to_4_0_32(data_chunk& data,
    const envelope& configured) NOEXCEPT
{
    constexpr size_t silent = sizeof(uint32_t);
    constexpr size_t pooling = sizeof(uint8_t) + 2 * sizeof(uint32_t);
    constexpr size_t activations = 32 * (sizeof(uint32_t) + 3);
    constexpr auto tail = silent + pooling + activations;
    if (data.size() < tail)
        return false;

    const auto witness = to_int<uint8_t>(configured.require_witness);
    data.insert(std::prev(data.end(), tail), witness);
    set_schema(data, { 4, 0, 32, 0 });
    return true;
}

// The envelope layout is unchanged.
bool envelope::migrate_4_0_32_to_4_0_33(data_chunk& data) NOEXCEPT
{
    set_schema(data, { 4, 0, 33, 0 });
    return true;
}

// pool_top precedes activations.
bool envelope::migrate_4_0_33_to_4_0_34(data_chunk& data) NOEXCEPT
{
    constexpr size_t link = 3;
    constexpr size_t activations = 32 * (sizeof(uint32_t) + link);
    constexpr data_array<link> terminal{ 0xff, 0xff, 0x7f };
    if (data.size() < activations)
        return false;

    const auto at = std::prev(data.end(), activations);
    data.insert(at, terminal.begin(), terminal.end());
    set_schema(data, { 4, 0, 34, 0 });
    return true;
}

// The envelope layout is unchanged.
bool envelope::migrate_4_0_34_to_4_0_35(data_chunk& data) NOEXCEPT
{
    set_schema(data, { 4, 0, 35, 0 });
    return true;
}

// bip9_version_bit3 follows bip9_version_bit2. Deployments drop the bit, and
// five bip54 deployments become one of their flags.
bool envelope::migrate_4_0_35_to_4_0_36(data_chunk& data,
    const envelope& configured) NOEXCEPT
{
    constexpr size_t forks = 28;
    constexpr size_t versions = 4 * sizeof(uint32_t) + sizeof(uint8_t) +
        forks + sizeof(uint64_t) + 13 * sizeof(uint32_t);
    constexpr size_t fixed = versions + 2 * sizeof(uint32_t);
    constexpr size_t sizes = 7;
    constexpr size_t kept = 3;
    constexpr size_t merged = 5;

    struct deployment
    {
        uint32_t flags;
        uint32_t start;
        uint32_t timeout;
        size_t threshold;
        size_t activation_height;
        uint8_t speedy;
    };

    read::bytes::copy source{ data };
    const auto read_deployment = [&]() NOEXCEPT
    {
        deployment out{};
        source.skip_bytes(sizeof(uint32_t));
        out.flags = source.read_little_endian<uint32_t>();
        out.start = source.read_little_endian<uint32_t>();
        out.timeout = source.read_little_endian<uint32_t>();
        out.threshold = source.read_size();
        out.activation_height = source.read_size();
        out.speedy = source.read_byte();
        return out;
    };

    source.skip_bytes(fixed);
    for (size_t size{}; size < sizes; ++size)
        source.read_size();

    const auto start = source.get_read_position();
    std::array<deployment, add1(kept)> deployments{};
    for (size_t index{}; index < kept; ++index)
        deployments.at(index) = read_deployment();

    auto& bip54 = deployments.back();
    bip54 = read_deployment();
    for (size_t index{}; index < sub1(merged); ++index)
        bip54.flags |= read_deployment().flags;

    const auto end = source.get_read_position();
    if (!source)
        return false;

    size_t size{};
    for (const auto& out: deployments)
        size += 3 * sizeof(uint32_t) + sizeof(uint8_t) +
            variable_size(out.threshold) +
            variable_size(out.activation_height);

    data_chunk records(size);
    write::bytes::copy sink{ records };
    for (const auto& out: deployments)
    {
        sink.write_little_endian<uint32_t>(out.flags);
        sink.write_little_endian<uint32_t>(out.start);
        sink.write_little_endian<uint32_t>(out.timeout);
        sink.write_variable(out.threshold);
        sink.write_variable(out.activation_height);
        sink.write_byte(out.speedy);
    }

    const auto first = std::next(data.begin(), start);
    data.erase(first, std::next(data.begin(), end));
    data.insert(std::next(data.begin(), start), records.begin(),
        records.end());

    const auto bit3 = to_little_endian(configured.bip9_version_bit3);
    data.insert(std::next(data.begin(), versions), bit3.begin(), bit3.end());
    set_schema(data, { 4, 0, 36, 0 });
    return true;
}

// The envelope layout is unchanged.
bool envelope::migrate_4_0_36_to_4_0_37(data_chunk& data) NOEXCEPT
{
    set_schema(data, { 4, 0, 37, 0 });
    return true;
}

// The envelope layout is unchanged.
bool envelope::migrate_4_0_37_to_4_0_38(data_chunk& data) NOEXCEPT
{
    set_schema(data, { 4, 0, 38, 0 });
    return true;
}

// rig and worker buckets follow wtxid_buckets.
bool envelope::migrate_4_0_38_to_4_0_39(data_chunk& data,
    const envelope& configured) NOEXCEPT
{
    constexpr size_t link = 3;
    constexpr size_t network = 2 * sizeof(uint8_t);
    constexpr size_t node = sizeof(uint8_t) + sizeof(uint32_t);
    constexpr size_t state = sizeof(uint8_t) + 2 * sizeof(uint32_t) + link;
    constexpr size_t activations = 32 * (sizeof(uint32_t) + link);
    constexpr auto tail = network + node + state + activations;
    constexpr size_t ks = 7 * sizeof(uint8_t);
    if (data.size() < tail + ks)
        return false;

    const auto rig = to_little_endian(configured.rig_buckets);
    const auto worker = to_little_endian(configured.worker_buckets);
    auto at = std::prev(data.end(), tail + ks);
    at = data.insert(at, worker.begin(), worker.end());
    data.insert(at, rig.begin(), rig.end());
    set_schema(data, { 4, 0, 39, 0 });
    return true;
}

// bip360, bip_csmux, bip_panic follow bip54_coinbase.
// bip9_version_bit4 follows bip9_version_bit3.
// bip9_bit4_deployment follows bip9_bit3_deployment.
bool envelope::migrate_4_0_39_to_4_0_40(data_chunk& data,
    const envelope& configured) NOEXCEPT
{
    constexpr size_t forks = 28;
    constexpr size_t preceding = 20;
    constexpr size_t prefix = 4 * sizeof(uint32_t) + sizeof(uint8_t);
    constexpr size_t versions = prefix + forks + sizeof(uint64_t) +
        14 * sizeof(uint32_t);
    constexpr size_t fixed = versions + 2 * sizeof(uint32_t);
    constexpr size_t sizes = 7;
    constexpr size_t deployments = 4;

    read::bytes::copy source{ data };
    source.skip_bytes(fixed);
    for (size_t size{}; size < sizes; ++size)
        source.read_size();

    for (size_t index{}; index < deployments; ++index)
    {
        source.skip_bytes(3 * sizeof(uint32_t));
        source.read_size();
        source.read_size();
        source.skip_bytes(sizeof(uint8_t));
    }

    const auto end = source.get_read_position();
    if (!source)
        return false;

    const auto& bit4 = configured.bip9_bit4_deployment;
    data_chunk record(3 * sizeof(uint32_t) + sizeof(uint8_t) +
        variable_size(bit4.threshold) +
        variable_size(bit4.activation_height));

    write::bytes::copy sink{ record };
    sink.write_little_endian<uint32_t>(bit4.flags);
    sink.write_little_endian<uint32_t>(bit4.start);
    sink.write_little_endian<uint32_t>(bit4.timeout);
    sink.write_variable(bit4.threshold);
    sink.write_variable(bit4.activation_height);
    sink.write_byte(to_int<uint8_t>(bit4.speedy));

    // Inserted from back, so that preceding offsets are unchanged.
    const auto version = to_little_endian(configured.bip9_version_bit4);
    const data_array<3> added
    {
        to_int<uint8_t>(configured.forks.bip360),
        to_int<uint8_t>(configured.forks.bip_csmux),
        to_int<uint8_t>(configured.forks.bip_panic)
    };
    data.insert(std::next(data.begin(), end), record.begin(), record.end());
    data.insert(std::next(data.begin(), versions), version.begin(),
        version.end());
    data.insert(std::next(data.begin(), prefix + preceding), added.begin(),
        added.end());
    set_schema(data, { 4, 0, 40, 0 });
    return true;
}

// bip_hashcover follows bip_panic.
bool envelope::migrate_4_0_40_to_4_0_41(data_chunk& data,
    const envelope&) NOEXCEPT
{
    constexpr size_t preceding = 23;
    constexpr size_t prefix = 4 * sizeof(uint32_t) + sizeof(uint8_t);
    if (data.size() < prefix + preceding)
        return false;

    data.insert(std::next(data.begin(), prefix + preceding), uint8_t{});
    set_schema(data, { 4, 0, 41, 0 });
    return true;
}

// The envelope layout is unchanged.
bool envelope::migrate_4_0_41_to_4_0_42(data_chunk& data) NOEXCEPT
{
    set_schema(data, { 4, 0, 42, 0 });
    return true;
}

// The envelope layout is unchanged.
bool envelope::migrate_4_0_42_to_4_0_43(data_chunk& data) NOEXCEPT
{
    set_schema(data, { 4, 0, 43, 0 });
    return true;
}

// Rewrite bip9_bit4_deployment flags of envelope with given forks count.
template <typename Function>
static bool rewrite_bit4_flags(data_chunk& data, size_t forks,
    Function&& rewrite) NOEXCEPT
{
    constexpr size_t prefix = 4 * sizeof(uint32_t) + sizeof(uint8_t);
    constexpr size_t sizes = 7;
    constexpr size_t deployments = 4;

    read::bytes::copy source{ data };
    source.skip_bytes(prefix + forks + sizeof(uint64_t) +
        17 * sizeof(uint32_t));
    for (size_t size{}; size < sizes; ++size)
        source.read_size();

    for (size_t index{}; index < deployments; ++index)
    {
        source.skip_bytes(3 * sizeof(uint32_t));
        source.read_size();
        source.read_size();
        source.skip_bytes(sizeof(uint8_t));
    }

    const auto position = source.get_read_position();
    const auto flags = source.read_little_endian<uint32_t>();
    if (!source)
        return false;

    const auto bit4 = to_little_endian<uint32_t>(rewrite(flags));
    std::copy(bit4.begin(), bit4.end(), std::next(data.begin(), position));
    return true;
}

// bip_p521 follows bip_hashcover.
// bip9_bit4_deployment gains the bip_p521 rule.
bool envelope::migrate_4_0_43_to_4_0_44(data_chunk& data,
    const envelope& configured) NOEXCEPT
{
    constexpr size_t forks = 33;
    constexpr size_t preceding = 24;
    constexpr size_t prefix = 4 * sizeof(uint32_t) + sizeof(uint8_t);
    if (data.size() < prefix + preceding)
        return false;

    data.insert(std::next(data.begin(), prefix + preceding),
        to_int<uint8_t>(configured.forks.bip_p521));

    if (!rewrite_bit4_flags(data, forks, [](uint32_t flags) NOEXCEPT
        {
            return bit_or<uint32_t>(flags, chain::flags::bip_p521_rule);
        }))
        return false;

    set_schema(data, { 4, 0, 44, 0 });
    return true;
}

// bip_hashcover is removed, as is its rule from bip9_bit4_deployment.
bool envelope::migrate_4_0_44_to_4_0_45(data_chunk& data) NOEXCEPT
{
    constexpr size_t forks = 32;
    constexpr size_t preceding = 23;
    constexpr size_t prefix = 4 * sizeof(uint32_t) + sizeof(uint8_t);
    constexpr auto bip_hashcover_rule = bit_right<uint32_t>(25);
    if (data.size() <= prefix + preceding)
        return false;

    data.erase(std::next(data.begin(), prefix + preceding));

    if (!rewrite_bit4_flags(data, forks, [](uint32_t flags) NOEXCEPT
        {
            return bit_and<uint32_t>(flags, bit_not(bip_hashcover_rule));
        }))
        return false;

    set_schema(data, { 4, 0, 45, 0 });
    return true;
}

bool envelope::migrate_step(data_chunk& data,
    const envelope& configured) NOEXCEPT
{
    const auto schema = get_schema(data);
    if (!is_readable(schema) || schema == compiled)
        return false;

    if (schema == config::version{ 4, 0, 30, 0 })
        return migrate_4_0_30_to_4_0_31(data);

    if (schema == config::version{ 4, 0, 31, 0 })
        return migrate_4_0_31_to_4_0_32(data, configured);

    if (schema == config::version{ 4, 0, 32, 0 })
        return migrate_4_0_32_to_4_0_33(data);

    if (schema == config::version{ 4, 0, 33, 0 })
        return migrate_4_0_33_to_4_0_34(data);

    if (schema == config::version{ 4, 0, 34, 0 })
        return migrate_4_0_34_to_4_0_35(data);

    if (schema == config::version{ 4, 0, 35, 0 })
        return migrate_4_0_35_to_4_0_36(data, configured);

    if (schema == config::version{ 4, 0, 36, 0 })
        return migrate_4_0_36_to_4_0_37(data);

    if (schema == config::version{ 4, 0, 37, 0 })
        return migrate_4_0_37_to_4_0_38(data);

    if (schema == config::version{ 4, 0, 38, 0 })
        return migrate_4_0_38_to_4_0_39(data, configured);

    if (schema == config::version{ 4, 0, 39, 0 })
        return migrate_4_0_39_to_4_0_40(data, configured);

    if (schema == config::version{ 4, 0, 40, 0 })
        return migrate_4_0_40_to_4_0_41(data, configured);

    if (schema == config::version{ 4, 0, 41, 0 })
        return migrate_4_0_41_to_4_0_42(data);

    if (schema == config::version{ 4, 0, 42, 0 })
        return migrate_4_0_42_to_4_0_43(data);

    if (schema == config::version{ 4, 0, 43, 0 })
        return migrate_4_0_43_to_4_0_44(data, configured);

    if (schema == config::version{ 4, 0, 44, 0 })
        return migrate_4_0_44_to_4_0_45(data);

    return false;
}

bool envelope::migrate(data_chunk& data, const envelope& configured) NOEXCEPT
{
    while (get_schema(data) != compiled)
        if (!migrate_step(data, configured))
            return false;

    return true;
}

envelope::envelope() NOEXCEPT
  : schema(compiled)
{
}

void envelope::set(const settings& database) NOEXCEPT
{
    interval_depth = database.interval_depth;
    header_buckets = database.header.buckets;
    ins_buckets = database.ins.buckets;
    outs_buckets = database.outs.buckets;
    tx_buckets = database.tx.buckets;
    duplicate_buckets = database.duplicate.buckets;
    pool_buckets = database.pool.buckets;
    wtxid_buckets = database.wtxid.buckets;
    rig_buckets = database.rig.buckets;
    worker_buckets = database.worker.buckets;
}

string_list envelope::apply(system::settings& bitcoin, settings& database,
    bool& limited, bool& witness, uint32_t& silent) const NOEXCEPT
{
    string_list changed{};
    const auto assign = [&](auto& configured, const auto& stored,
        const std::string& name) NOEXCEPT
    {
        if (configured == stored)
            return;

        configured = stored;
        changed.push_back(name);
    };

    assign(bitcoin.network, network, "network");
    assign(bitcoin.forks, forks, "forks");
    assign(bitcoin.initial_subsidy_bitcoin, initial_subsidy_bitcoin, "initial_subsidy_bitcoin");
    assign(bitcoin.subsidy_interval_blocks, subsidy_interval_blocks, "subsidy_interval_blocks");
    assign(bitcoin.timestamp_limit_seconds, timestamp_limit_seconds, "timestamp_limit_seconds");
    assign(bitcoin.retargeting_factor, retargeting_factor, "retargeting_factor");
    assign(bitcoin.retargeting_interval_seconds, retargeting_interval_seconds, "retargeting_interval_seconds");
    assign(bitcoin.block_spacing_seconds, block_spacing_seconds, "block_spacing_seconds");
    assign(bitcoin.proof_of_work_limit, proof_of_work_limit, "proof_of_work_limit");
    assign(bitcoin.first_version, first_version, "first_version");
    assign(bitcoin.bip34_version, bip34_version, "bip34_version");
    assign(bitcoin.bip66_version, bip66_version, "bip66_version");
    assign(bitcoin.bip65_version, bip65_version, "bip65_version");
    assign(bitcoin.bip9_version_bit0, bip9_version_bit0, "bip9_version_bit0");
    assign(bitcoin.bip9_version_bit1, bip9_version_bit1, "bip9_version_bit1");
    assign(bitcoin.bip9_version_bit2, bip9_version_bit2, "bip9_version_bit2");
    assign(bitcoin.bip9_version_bit3, bip9_version_bit3, "bip9_version_bit3");
    assign(bitcoin.bip9_version_bit4, bip9_version_bit4, "bip9_version_bit4");
    assign(bitcoin.bip9_version_base, bip9_version_base, "bip9_version_base");
    assign(bitcoin.bip16_activation_time, bip16_activation_time, "bip16_activation_time");
    assign(bitcoin.bip34_activation_threshold, bip34_activation_threshold, "bip34_activation_threshold");
    assign(bitcoin.bip34_enforcement_threshold, bip34_enforcement_threshold, "bip34_enforcement_threshold");
    assign(bitcoin.bip34_activation_sample, bip34_activation_sample, "bip34_activation_sample");
    assign(bitcoin.bip90_bip34_height, bip90_bip34_height, "bip90_bip34_height");
    assign(bitcoin.bip90_bip65_height, bip90_bip65_height, "bip90_bip65_height");
    assign(bitcoin.bip90_bip66_height, bip90_bip66_height, "bip90_bip66_height");
    assign(bitcoin.bip9_activation_period, bip9_activation_period, "bip9_activation_period");
    assign(bitcoin.bip9_bit0_deployment, bip9_bit0_deployment, "bip9_bit0_deployment");
    assign(bitcoin.bip9_bit1_deployment, bip9_bit1_deployment, "bip9_bit1_deployment");
    assign(bitcoin.bip9_bit2_deployment, bip9_bit2_deployment, "bip9_bit2_deployment");
    assign(bitcoin.bip9_bit3_deployment, bip9_bit3_deployment, "bip9_bit3_deployment");
    assign(bitcoin.bip9_bit4_deployment, bip9_bit4_deployment, "bip9_bit4_deployment");
    assign(bitcoin.milestone, milestone, "milestone");
    assign(bitcoin.signet_challenge, signet_challenge, "signet_challenge");

    if (bitcoin.top_checkpoint() != top_checkpoint)
    {
        std::erase_if(bitcoin.checkpoints, [this](const auto& item) NOEXCEPT
        {
            return item.height() >= top_checkpoint.height();
        });

        bitcoin.checkpoints.push_back(top_checkpoint);
        changed.push_back("top_checkpoint");
    }

    assign(database.interval_depth, interval_depth, "interval_depth");
    assign(database.header.buckets, header_buckets, "header_buckets");
    assign(database.ins.buckets, ins_buckets, "ins_buckets");
    assign(database.outs.buckets, outs_buckets, "outs_buckets");
    assign(database.tx.buckets, tx_buckets, "tx_buckets");
    assign(database.duplicate.buckets, duplicate_buckets, "duplicate_buckets");
    assign(database.pool.buckets, pool_buckets, "pool_buckets");
    assign(database.wtxid.buckets, wtxid_buckets, "wtxid_buckets");
    assign(database.rig.buckets, rig_buckets, "rig_buckets");
    assign(database.worker.buckets, worker_buckets, "worker_buckets");

    if (!provide_filters)
    {
        database.filter_bk.buckets = 0;
        database.filter_tx.buckets = 0;
    }

    assign(limited, limited_blocks, "limited_blocks");
    assign(witness, require_witness, "require_witness");
    assign(silent, silent_start_height, "silent_start_height");
    return changed;
}

envelope::envelope(const system::settings& bitcoin, const settings& database,
    bool limited, bool filters, bool witness, uint32_t silent) NOEXCEPT
  : schema(compiled),
    network(bitcoin.network),
    forks(bitcoin.forks),
    initial_subsidy_bitcoin(bitcoin.initial_subsidy_bitcoin),
    subsidy_interval_blocks(bitcoin.subsidy_interval_blocks),
    timestamp_limit_seconds(bitcoin.timestamp_limit_seconds),
    retargeting_factor(bitcoin.retargeting_factor),
    retargeting_interval_seconds(bitcoin.retargeting_interval_seconds),
    block_spacing_seconds(bitcoin.block_spacing_seconds),
    proof_of_work_limit(bitcoin.proof_of_work_limit),
    first_version(bitcoin.first_version),
    bip34_version(bitcoin.bip34_version),
    bip66_version(bitcoin.bip66_version),
    bip65_version(bitcoin.bip65_version),
    bip9_version_bit0(bitcoin.bip9_version_bit0),
    bip9_version_bit1(bitcoin.bip9_version_bit1),
    bip9_version_bit2(bitcoin.bip9_version_bit2),
    bip9_version_bit3(bitcoin.bip9_version_bit3),
    bip9_version_bit4(bitcoin.bip9_version_bit4),
    bip9_version_base(bitcoin.bip9_version_base),
    bip16_activation_time(bitcoin.bip16_activation_time),
    bip34_activation_threshold(bitcoin.bip34_activation_threshold),
    bip34_enforcement_threshold(bitcoin.bip34_enforcement_threshold),
    bip34_activation_sample(bitcoin.bip34_activation_sample),
    bip90_bip34_height(bitcoin.bip90_bip34_height),
    bip90_bip65_height(bitcoin.bip90_bip65_height),
    bip90_bip66_height(bitcoin.bip90_bip66_height),
    bip9_activation_period(bitcoin.bip9_activation_period),
    bip9_bit0_deployment(bitcoin.bip9_bit0_deployment),
    bip9_bit1_deployment(bitcoin.bip9_bit1_deployment),
    bip9_bit2_deployment(bitcoin.bip9_bit2_deployment),
    bip9_bit3_deployment(bitcoin.bip9_bit3_deployment),
    bip9_bit4_deployment(bitcoin.bip9_bit4_deployment),
    top_checkpoint(bitcoin.top_checkpoint()),
    milestone(bitcoin.milestone),
    signet_challenge(bitcoin.signet_challenge),
    limited_blocks(limited),
    provide_filters(filters),
    require_witness(witness),
    silent_start_height(silent)
{
    set(database);
}

bool envelope::from_data(reader& source) NOEXCEPT
{
    schema =
    {
        source.read_little_endian<uint32_t>(),
        source.read_little_endian<uint32_t>(),
        source.read_little_endian<uint32_t>(),
        source.read_little_endian<uint32_t>()
    };

    if (schema != compiled)
    {
        source.invalidate();
        return false;
    }

    network = static_cast<chain::selection>(source.read_byte());
    forks.bip16 = to_bool(source.read_byte());
    forks.bip90 = to_bool(source.read_byte());
    forks.bip30 = to_bool(source.read_byte());
    forks.bip42 = to_bool(source.read_byte());
    forks.bip34 = to_bool(source.read_byte());
    forks.bip65 = to_bool(source.read_byte());
    forks.bip66 = to_bool(source.read_byte());
    forks.bip68 = to_bool(source.read_byte());
    forks.bip112 = to_bool(source.read_byte());
    forks.bip113 = to_bool(source.read_byte());
    forks.bip141 = to_bool(source.read_byte());
    forks.bip143 = to_bool(source.read_byte());
    forks.bip147 = to_bool(source.read_byte());
    forks.bip341 = to_bool(source.read_byte());
    forks.bip342 = to_bool(source.read_byte());
    forks.bip54_timewarp = to_bool(source.read_byte());
    forks.bip54_timespan = to_bool(source.read_byte());
    forks.bip54_sigops = to_bool(source.read_byte());
    forks.bip54_txsize = to_bool(source.read_byte());
    forks.bip54_coinbase = to_bool(source.read_byte());
    forks.bip360 = to_bool(source.read_byte());
    forks.bip_csmux = to_bool(source.read_byte());
    forks.bip_panic = to_bool(source.read_byte());
    forks.bip_p521 = to_bool(source.read_byte());
    forks.retarget = to_bool(source.read_byte());
    forks.difficult = to_bool(source.read_byte());
    forks.time_warp_patch = to_bool(source.read_byte());
    forks.block_storm_patch = to_bool(source.read_byte());
    forks.signet = to_bool(source.read_byte());
    forks.ltc_time_warp_patch = to_bool(source.read_byte());
    forks.ltc_retarget_overflow_patch = to_bool(source.read_byte());
    forks.ltc_scrypt_proof_of_work = to_bool(source.read_byte());

    initial_subsidy_bitcoin = source.read_little_endian<uint64_t>();
    subsidy_interval_blocks = source.read_little_endian<uint32_t>();
    timestamp_limit_seconds = source.read_little_endian<uint32_t>();
    retargeting_factor = source.read_little_endian<uint32_t>();
    retargeting_interval_seconds = source.read_little_endian<uint32_t>();
    block_spacing_seconds = source.read_little_endian<uint32_t>();
    proof_of_work_limit = source.read_little_endian<uint32_t>();
    first_version = source.read_little_endian<uint32_t>();
    bip34_version = source.read_little_endian<uint32_t>();
    bip66_version = source.read_little_endian<uint32_t>();
    bip65_version = source.read_little_endian<uint32_t>();
    bip9_version_bit0 = source.read_little_endian<uint32_t>();
    bip9_version_bit1 = source.read_little_endian<uint32_t>();
    bip9_version_bit2 = source.read_little_endian<uint32_t>();
    bip9_version_bit3 = source.read_little_endian<uint32_t>();
    bip9_version_bit4 = source.read_little_endian<uint32_t>();
    bip9_version_base = source.read_little_endian<uint32_t>();
    bip16_activation_time = source.read_little_endian<uint32_t>();
    bip34_activation_threshold = source.read_size();
    bip34_enforcement_threshold = source.read_size();
    bip34_activation_sample = source.read_size();
    bip90_bip34_height = source.read_size();
    bip90_bip65_height = source.read_size();
    bip90_bip66_height = source.read_size();
    bip9_activation_period = source.read_size();

    const auto read_deployment = [&]() NOEXCEPT
    {
        chain::chain_state::deployment out{};
        out.flags = source.read_little_endian<uint32_t>();
        out.start = source.read_little_endian<uint32_t>();
        out.timeout = source.read_little_endian<uint32_t>();
        out.threshold = source.read_size();
        out.activation_height = source.read_size();
        out.speedy = to_bool(source.read_byte());
        return out;
    };

    bip9_bit0_deployment = read_deployment();
    bip9_bit1_deployment = read_deployment();
    bip9_bit2_deployment = read_deployment();
    bip9_bit3_deployment = read_deployment();
    bip9_bit4_deployment = read_deployment();

    const auto read_checkpoint = [&]() NOEXCEPT
    {
        const auto hash = source.read_hash();
        return chain::checkpoint{ hash, source.read_size() };
    };

    top_checkpoint = read_checkpoint();
    milestone = read_checkpoint();
    signet_challenge = chain::script{ source, true };

    interval_depth = source.read_byte();
    header_buckets = source.read_little_endian<uint32_t>();
    ins_buckets = source.read_little_endian<uint32_t>();
    outs_buckets = source.read_little_endian<uint32_t>();
    tx_buckets = source.read_little_endian<uint32_t>();
    duplicate_buckets = source.read_little_endian<uint32_t>();
    pool_buckets = source.read_little_endian<uint32_t>();
    wtxid_buckets = source.read_little_endian<uint32_t>();
    rig_buckets = source.read_little_endian<uint32_t>();
    worker_buckets = source.read_little_endian<uint32_t>();
    header_k = source.read_byte();
    ins_k = source.read_byte();
    outs_k = source.read_byte();
    tx_k = source.read_byte();
    duplicate_k = source.read_byte();
    pool_k = source.read_byte();
    wtxid_k = source.read_byte();

    limited_blocks = to_bool(source.read_byte());
    provide_filters = to_bool(source.read_byte());

    require_witness = to_bool(source.read_byte());
    silent_start_height = source.read_little_endian<uint32_t>();

    pooling = to_bool(source.read_byte());
    scan_frontier = source.read_little_endian<uint32_t>();
    latch_tx = source.read_little_endian<uint32_t>();

    using integer = schema::header::link::integer;
    constexpr auto size = schema::header::link::size;
    pool_top = source.read_little_endian<integer, size>();
    for (auto& activation: activations)
    {
        activation.flags = source.read_little_endian<uint32_t>();
        activation.link = source.read_little_endian<integer, size>();
    }

    return source;
}

bool envelope::to_data(flipper& sink) const NOEXCEPT
{
    for (const auto segment: schema.segments())
        sink.write_little_endian<uint32_t>(segment);

    sink.write_byte(narrow_sign_cast<uint8_t>(to_value(network)));
    sink.write_byte(to_int<uint8_t>(forks.bip16));
    sink.write_byte(to_int<uint8_t>(forks.bip90));
    sink.write_byte(to_int<uint8_t>(forks.bip30));
    sink.write_byte(to_int<uint8_t>(forks.bip42));
    sink.write_byte(to_int<uint8_t>(forks.bip34));
    sink.write_byte(to_int<uint8_t>(forks.bip65));
    sink.write_byte(to_int<uint8_t>(forks.bip66));
    sink.write_byte(to_int<uint8_t>(forks.bip68));
    sink.write_byte(to_int<uint8_t>(forks.bip112));
    sink.write_byte(to_int<uint8_t>(forks.bip113));
    sink.write_byte(to_int<uint8_t>(forks.bip141));
    sink.write_byte(to_int<uint8_t>(forks.bip143));
    sink.write_byte(to_int<uint8_t>(forks.bip147));
    sink.write_byte(to_int<uint8_t>(forks.bip341));
    sink.write_byte(to_int<uint8_t>(forks.bip342));
    sink.write_byte(to_int<uint8_t>(forks.bip54_timewarp));
    sink.write_byte(to_int<uint8_t>(forks.bip54_timespan));
    sink.write_byte(to_int<uint8_t>(forks.bip54_sigops));
    sink.write_byte(to_int<uint8_t>(forks.bip54_txsize));
    sink.write_byte(to_int<uint8_t>(forks.bip54_coinbase));
    sink.write_byte(to_int<uint8_t>(forks.bip360));
    sink.write_byte(to_int<uint8_t>(forks.bip_csmux));
    sink.write_byte(to_int<uint8_t>(forks.bip_panic));
    sink.write_byte(to_int<uint8_t>(forks.bip_p521));
    sink.write_byte(to_int<uint8_t>(forks.retarget));
    sink.write_byte(to_int<uint8_t>(forks.difficult));
    sink.write_byte(to_int<uint8_t>(forks.time_warp_patch));
    sink.write_byte(to_int<uint8_t>(forks.block_storm_patch));
    sink.write_byte(to_int<uint8_t>(forks.signet));
    sink.write_byte(to_int<uint8_t>(forks.ltc_time_warp_patch));
    sink.write_byte(to_int<uint8_t>(forks.ltc_retarget_overflow_patch));
    sink.write_byte(to_int<uint8_t>(forks.ltc_scrypt_proof_of_work));

    sink.write_little_endian<uint64_t>(initial_subsidy_bitcoin);
    sink.write_little_endian<uint32_t>(subsidy_interval_blocks);
    sink.write_little_endian<uint32_t>(timestamp_limit_seconds);
    sink.write_little_endian<uint32_t>(retargeting_factor);
    sink.write_little_endian<uint32_t>(retargeting_interval_seconds);
    sink.write_little_endian<uint32_t>(block_spacing_seconds);
    sink.write_little_endian<uint32_t>(proof_of_work_limit);
    sink.write_little_endian<uint32_t>(first_version);
    sink.write_little_endian<uint32_t>(bip34_version);
    sink.write_little_endian<uint32_t>(bip66_version);
    sink.write_little_endian<uint32_t>(bip65_version);
    sink.write_little_endian<uint32_t>(bip9_version_bit0);
    sink.write_little_endian<uint32_t>(bip9_version_bit1);
    sink.write_little_endian<uint32_t>(bip9_version_bit2);
    sink.write_little_endian<uint32_t>(bip9_version_bit3);
    sink.write_little_endian<uint32_t>(bip9_version_bit4);
    sink.write_little_endian<uint32_t>(bip9_version_base);
    sink.write_little_endian<uint32_t>(bip16_activation_time);
    sink.write_variable(bip34_activation_threshold);
    sink.write_variable(bip34_enforcement_threshold);
    sink.write_variable(bip34_activation_sample);
    sink.write_variable(bip90_bip34_height);
    sink.write_variable(bip90_bip65_height);
    sink.write_variable(bip90_bip66_height);
    sink.write_variable(bip9_activation_period);

    const auto write_deployment = [&](
        const chain::chain_state::deployment& in) NOEXCEPT
    {
        sink.write_little_endian<uint32_t>(in.flags);
        sink.write_little_endian<uint32_t>(in.start);
        sink.write_little_endian<uint32_t>(in.timeout);
        sink.write_variable(in.threshold);
        sink.write_variable(in.activation_height);
        sink.write_byte(to_int<uint8_t>(in.speedy));
    };

    write_deployment(bip9_bit0_deployment);
    write_deployment(bip9_bit1_deployment);
    write_deployment(bip9_bit2_deployment);
    write_deployment(bip9_bit3_deployment);
    write_deployment(bip9_bit4_deployment);

    const auto write_checkpoint = [&](const chain::checkpoint& in) NOEXCEPT
    {
        sink.write_bytes(in.hash());
        sink.write_variable(in.height());
    };

    write_checkpoint(top_checkpoint);
    write_checkpoint(milestone);
    signet_challenge.to_data(sink, true);

    sink.write_byte(interval_depth);
    sink.write_little_endian<uint32_t>(header_buckets);
    sink.write_little_endian<uint32_t>(ins_buckets);
    sink.write_little_endian<uint32_t>(outs_buckets);
    sink.write_little_endian<uint32_t>(tx_buckets);
    sink.write_little_endian<uint32_t>(duplicate_buckets);
    sink.write_little_endian<uint32_t>(pool_buckets);
    sink.write_little_endian<uint32_t>(wtxid_buckets);
    sink.write_little_endian<uint32_t>(rig_buckets);
    sink.write_little_endian<uint32_t>(worker_buckets);
    sink.write_byte(header_k);
    sink.write_byte(ins_k);
    sink.write_byte(outs_k);
    sink.write_byte(tx_k);
    sink.write_byte(duplicate_k);
    sink.write_byte(pool_k);
    sink.write_byte(wtxid_k);

    sink.write_byte(to_int<uint8_t>(limited_blocks));
    sink.write_byte(to_int<uint8_t>(provide_filters));

    sink.write_byte(to_int<uint8_t>(require_witness));
    sink.write_little_endian<uint32_t>(silent_start_height);

    sink.write_byte(to_int<uint8_t>(pooling));
    sink.write_little_endian<uint32_t>(scan_frontier);
    sink.write_little_endian<uint32_t>(latch_tx);

    using integer = schema::header::link::integer;
    constexpr auto size = schema::header::link::size;
    sink.write_little_endian<integer, size>(pool_top);
    for (const auto& activation: activations)
    {
        sink.write_little_endian<uint32_t>(activation.flags);
        sink.write_little_endian<integer, size>(activation.link);
    }

    return sink;
}

size_t envelope::pooling_offset() const NOEXCEPT
{
    return pool_top_offset() - pooling_size;
}

size_t envelope::pool_top_offset() const NOEXCEPT
{
    constexpr auto activations_size = activation_count * activation_size;
    return serialized_size() - pool_top_size - activations_size;
}

size_t envelope::activation_offset(size_t index) const NOEXCEPT
{
    return serialized_size() - ((activation_count - index) * activation_size);
}

size_t envelope::serialized_size() const NOEXCEPT
{
    constexpr auto fixed =
        ( 4 * sizeof(uint32_t)) +
        ( 9 * sizeof(uint32_t)) +
        (13 * sizeof(uint8_t)) +
        forks_count +
        ( 1 * sizeof(uint64_t)) +
        (20 * sizeof(uint32_t)) +
        pool_top_size +
        (activation_count * activation_size);

    const auto checkpoint_size = [](const chain::checkpoint& in) NOEXCEPT
    {
        return hash_size + variable_size(in.height());
    };

    const auto deployment_size = [](
        const chain::chain_state::deployment& in) NOEXCEPT
    {
        return (3 * sizeof(uint32_t)) + sizeof(uint8_t) +
            variable_size(in.threshold) + variable_size(in.activation_height);
    };

    return fixed +
        variable_size(bip34_activation_threshold) +
        variable_size(bip34_enforcement_threshold) +
        variable_size(bip34_activation_sample) +
        variable_size(bip90_bip34_height) +
        variable_size(bip90_bip65_height) +
        variable_size(bip90_bip66_height) +
        variable_size(bip9_activation_period) +
        deployment_size(bip9_bit0_deployment) +
        deployment_size(bip9_bit1_deployment) +
        deployment_size(bip9_bit2_deployment) +
        deployment_size(bip9_bit3_deployment) +
        deployment_size(bip9_bit4_deployment) +
        checkpoint_size(top_checkpoint) +
        checkpoint_size(milestone) +
        signet_challenge.serialized_size(true);
}

} // namespace database
} // namespace libbitcoin
