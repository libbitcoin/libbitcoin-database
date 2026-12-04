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
#include "test.hpp"

namespace std {

std::ostream& operator<<(std::ostream& stream,
    const system::data_slice& slice) NOEXCEPT
{
    // Avoid serialize() here for its own test benefit.
    // stream << serialize(slice);
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    stream << encode_base16(slice);
    BC_POP_WARNING()
    return stream;
}

} // namespace std

namespace test {

const std::string directory = "tests";

const system::data_chunk envelope_4_0_31 = system::base16_chunk(
    "04000000000000001f000000000000000101000101010101010101010101010101010101"
    "010101000000000000320000000000000050340300201c00000400000000751200580200"
    "00ffff001d01000000020000000300000004000000010000000200000004000000000000"
    "20809a774ffdee02fdb603fde803fe5b7a0300fe1ded0500fecd8c0500fde00700000000"
    "0007000000472557807a0659fd7c070000010000000038000000502a5880830b5afd7c07"
    "00000200000000800100805f836000131361fd1707fe00d40a0001050000000000020000"
    "000000000000000000010600000000000400000000000000000000000107000000000008"
    "000000000000000000000001080000000000100000000000000000000000010900000000"
    "002000000000000000000000000183a93246c67003105af33ae0b29dd66f689d0f0ff54e"
    "9b4d0000000000000000fe58800400ff85e802588bde261f7d0f3f3877a2fe291ceac993"
    "0b01000000000000000000fef07e0e0000ff800000008000000080000000800000008000"
    "000080000000800000000305000003000000012a00000000000000000000000000000000"
    "ffff7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ff"
    "ff7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff"
    "7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f"
    "00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f00"
    "000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f0000"
    "0000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f00000000ffff7f000000"
    "00ffff7f");

size_t size(const std::filesystem::path& file_path) NOEXCEPT
{
    // returns max_size_t on error.
    code ec;
    return system::possible_narrow_cast<size_t>(
        std::filesystem::file_size(system::extended_path(file_path), ec));
}

bool exists(const std::filesystem::path& file_path) NOEXCEPT
{
    // Returns true only if file existed.
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    std::ifstream file(system::extended_path(file_path));
    const auto good = file.good();
    file.close();
    BC_POP_WARNING()
    return good;
}

bool remove(const std::filesystem::path& file_path) NOEXCEPT
{
    // Deletes and returns false if file did not exist (or error).
    code ec;
    return std::filesystem::remove(system::extended_path(file_path), ec);
}

bool clear(const std::filesystem::path& directory) NOEXCEPT
{
    // remove_all returns count removed, and error code if fails.
    // create_directories returns true if path exists or created.
    // used for setup, with no expectations of file/directory existence.
    const auto path = system::extended_path(directory);
    code ec;
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    std::filesystem::remove_all(path, ec);
    return !ec && std::filesystem::create_directories(path, ec);
    BC_POP_WARNING()
}

bool folder(const std::filesystem::path& directory) NOEXCEPT
{
    const auto path = system::extended_path(directory);
    code ec;
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    return !ec && std::filesystem::is_directory(path, ec);
    BC_POP_WARNING()
}

bool create(const std::filesystem::path& file_path) NOEXCEPT
{
    // Creates and returns true if file existed or not (and no error).
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    std::ofstream file(system::extended_path(file_path));
    const auto good = file.good();
    file.close();
    BC_POP_WARNING()
    return good;
}

bool create(const std::filesystem::path& file_path,
    const std::string& text) NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    system::ofstream file(file_path);
    const auto result = file.good();
    file << text;
    file.close();
    BC_POP_WARNING()
    return result;
}

bool create(const std::filesystem::path& file_path,
    const system::data_chunk& data) NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    system::ofstream file(file_path, std::ios_base::binary);
    const auto result = file.good();
    file << std::string{ data.begin(), data.end() };
    file.close();
    BC_POP_WARNING()
    return result;
}

std::string read_line(const std::filesystem::path& file_path,
    size_t line) NOEXCEPT
{
    std::string out{};
    std::ifstream file(system::extended_path(file_path));
    do { out.clear(); std::getline(file, out); } while (is_nonzero(line--));
    return out;
}

database::settings database_settings() NOEXCEPT
{
    const auto simple = [](database::settings::simple_table& table) NOEXCEPT
    {
        table.size = 1;
        table.rate = 5;
    };

    const auto bucket = [&](database::settings::bucket_table& table) NOEXCEPT
    {
        simple(table);
        table.buckets = 128;
    };

    const auto hash = [&](database::settings::hash_table& table) NOEXCEPT
    {
        bucket(table);
        table.expected = 0;
    };

    database::settings out{};
    out.network = system::chain::selection::none;
    out.turbo = false;
    out.gpu_scan_minimum = 65'536;
    out.mark_unconfirmable = true;
    out.interval_depth = max_uint8;
    out.path = "bitcoin";

    hash(out.header);
    simple(out.input);
    simple(out.output);
    hash(out.ins);
    hash(out.outs);
    hash(out.tx);
    bucket(out.txs);

    bucket(out.candidate);
    bucket(out.confirmed);
    bucket(out.strong);
    bucket(out.scan);
    hash(out.wtxid);

    simple(out.ecdsa);
    simple(out.schnorr);
    simple(out.silent);
    hash(out.duplicate);
    simple(out.prevalid);
    simple(out.presilent);
    bucket(out.prevout);
    bucket(out.state);
    hash(out.pool);
    simple(out.spends);
    simple(out.rig);
    simple(out.worker);
    simple(out.share);

    bucket(out.filter_bk);
    bucket(out.filter_tx);

    out.envelope.set(out);
    out.envelope.provide_filters = true;
    return out;
}

} // namespace test