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
#ifndef LIBBITCOIN_DATABASE_MEMORY_UTILITIES_HPP
#define LIBBITCOIN_DATABASE_MEMORY_UTILITIES_HPP

#include <filesystem>
#include <span>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

/// The byte size of system pages, zero if failed.
BCD_API size_t page_size() NOEXCEPT;

/// The bytes of physical memory, zero if failed.
BCD_API uint64_t system_memory() NOEXCEPT;

/// The bytes of installed physical memory, zero if failed.
BCD_API uint64_t physical_memory() NOEXCEPT;

/// Bytes of unused physical memory, zero if failed. Scarcity
/// precedes pressure: clean file cache is reclaimable, so
/// pressure level does not raise while free memory exhausts.
BCD_API uint64_t system_free() NOEXCEPT;

/// Bytes of memory available to allocation without swapping, zero if failed.
/// Unlike free this includes reclaimable file cache, so it is appropriate
/// scarcity signal (free approximates zero on busy system).
BCD_API uint64_t system_available() NOEXCEPT;

/// Bytes of physical memory resident in process,
/// zero if failed or platform provides no source.
BCD_API uint64_t process_resident() NOEXCEPT;

/// Bytes of virtual memory of process,
/// zero if failed or platform provides no source.
BCD_API uint64_t process_virtual() NOEXCEPT;

/// Seconds of processor time of process (user and system),
/// zero if failed or platform provides no source.
BCD_API double process_processor() NOEXCEPT;

/// Number of open handles (file descriptors) of process,
/// zero if failed or platform provides no source.
BCD_API size_t process_handles() NOEXCEPT;

/// Limit of open handles (file descriptors) of process,
/// zero if failed, unlimited or platform provides no source.
BCD_API uint64_t process_handle_limit() NOEXCEPT;

/// System memory pressure level (1 normal, 2 warning, 4 critical), zero if
/// failed or platform provides no source.
BCD_API size_t system_pressure() NOEXCEPT;

/// Bytes held by system memory compression (pressure precursor), zero if failed
/// or platform provides no source.
BCD_API uint64_t system_compressed() NOEXCEPT;

/// True if first and last pages of region are in working set,
/// or platform provides no source.
BCD_API bool resident(const system::data_slab& region) NOEXCEPT;

/// Read regions into memory as one request (advisory),
/// no effect if platform provides no source.
BCD_API void prefetch(
    const std::span<const system::data_slab>& regions) NOEXCEPT;

/// Number of cores, no less than one.
BCD_API size_t cores() NOEXCEPT;

/// True if the path resides on solid state storage, or is not determinable.
BCD_API bool solid_state(const std::filesystem::path& path) NOEXCEPT;

/// True if the path resides on internal storage, or is not determinable.
BCD_API bool internal_storage(const std::filesystem::path& path) NOEXCEPT;

} // namespace database
} // namespace libbitcoin

#endif
