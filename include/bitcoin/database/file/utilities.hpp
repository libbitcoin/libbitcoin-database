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
#ifndef LIBBITCOIN_DATABASE_FILE_UTILITIES_HPP
#define LIBBITCOIN_DATABASE_FILE_UTILITIES_HPP

#include <filesystem>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/file/advice.hpp>

namespace libbitcoin {
namespace database {
namespace file {

constexpr auto invalid = -1;
using path = std::filesystem::path;

/// True only if directory existed.
BCD_API bool is_directory(const path& directory) NOEXCEPT;

/// Clear and recreate directory, true if path existed/created.
BCD_API bool clear_directory(const path& directory) NOEXCEPT;
BCD_API code clear_directory_ex(const path& directory) NOEXCEPT;

/// Create directory, false if existed/error.
BCD_API bool create_directory(const path& directory) NOEXCEPT;
BCD_API code create_directory_ex(const path& directory) NOEXCEPT;

/// True only if file existed.
BCD_API bool is_file(const path& filename) NOEXCEPT;

/// Create/open/close file or open/close if existed.
BCD_API bool create_file(const path& filename) NOEXCEPT;
BCD_API code create_file_ex(const path& filename) NOEXCEPT;

/// Create/open file and initialize/replace with size/data.
BCD_API bool create_file(const path& to, const uint8_t* data,
    size_t size) NOEXCEPT;
BCD_API code create_file_ex(const path& to, const uint8_t* data,
    size_t size) NOEXCEPT;

/// Delete file or empty directory, false on error only.
BCD_API bool remove(const path& name) NOEXCEPT;
BCD_API code remove_ex(const path& name) NOEXCEPT;

/// Rename file or directory, false if did not exist/error.
BCD_API bool rename(const path& from, const path& to) NOEXCEPT;
BCD_API code rename_ex(const path& from, const path& to) NOEXCEPT;

/// Copy file, false if did not exist/error or target existed.
BCD_API bool copy(const path& from, const path& to) NOEXCEPT;
BCD_API code copy_ex(const path& from, const path& to) NOEXCEPT;

/// Copy directory with contents non-recursively.
/// False if did not exist/error or target existed.
BCD_API bool copy_directory(const path& from, const path& to) NOEXCEPT;
BCD_API code copy_directory_ex(const path& from, const path& to) NOEXCEPT;

/// Flush directory files to disk, false on access/sync error.
BCD_API bool flush_directory(const path& directory) NOEXCEPT;
BCD_API code flush_directory_ex(const path& directory) NOEXCEPT;

/// Discharge directory files from page cache (posix, otherwise no-op),
/// synchronizing pending writeback first. False on access/sync error.
BCD_API bool discharge_directory(const path& to) NOEXCEPT;
BCD_API code discharge_directory_ex(const path& to) NOEXCEPT;

/// File descriptor functions (for memory mapping).
BCD_API int open(const path& filename, bool random=true,
    advice access=advice::normal) NOEXCEPT;
BCD_API code open_ex(int& file_descriptor, const path& filename,
    bool random=true, advice access=advice::normal) NOEXCEPT;
BCD_API bool close(int file_descriptor) NOEXCEPT;
BCD_API code close_ex(int file_descriptor) NOEXCEPT;
BCD_API bool flush(int file_descriptor) NOEXCEPT;
BCD_API code flush_ex(int file_descriptor) NOEXCEPT;
BCD_API bool size(size_t& out, int file_descriptor) NOEXCEPT;
BCD_API code size_ex(size_t& out, int file_descriptor) NOEXCEPT;

/// File size from name.
BCD_API bool size(size_t& out, const path& filename) NOEXCEPT;
BCD_API code size_ex(size_t& out, const path& filename) NOEXCEPT;

/// Volume space from path.
BCD_API bool space(uint64_t& out, const path& filename) NOEXCEPT;
BCD_API code space_ex(uint64_t& out, const path& filename) NOEXCEPT;

/// Volume capacity from path.
BCD_API bool capacity(uint64_t& out, const path& filename) NOEXCEPT;
BCD_API code capacity_ex(uint64_t& out, const path& filename) NOEXCEPT;

} // namespace file
} // namespace database
} // namespace libbitcoin

#endif
