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
#ifndef LIBBITCOIN_DATABASE_MEMORY_INTERFACES_STORAGE_HPP
#define LIBBITCOIN_DATABASE_MEMORY_INTERFACES_STORAGE_HPP

#include <filesystem>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/memory/accessor.hpp>

namespace libbitcoin {
namespace database {

/// Mapped memory interface.
/// Slab has row width of 1, so "count" implies "bytes" for slabs below.
class storage
{
public:
    virtual ~storage() NOEXCEPT = default;

    static constexpr auto eof = system::bit_all<size_t>;
    using path = std::filesystem::path;

    /// Get the fault condition.
    virtual code get_fault() const NOEXCEPT = 0;

    /// Get the space required to clear the disk full condition.
    virtual size_t get_space() const NOEXCEPT = 0;

    /// The filesystem path of the backing storage.
    virtual const path& file() const NOEXCEPT = 0;

    /// Create empty file, must not exist.
    virtual code create() const NOEXCEPT = 0;

    /// Open file, must be closed.
    virtual code open() NOEXCEPT = 0;

    /// Close file, must be unloaded, idempotent.
    virtual code close() NOEXCEPT = 0;

    /// Map file to memory, must be open and unloaded.
    virtual code load() NOEXCEPT = 0;

    /// Clear disk full condition, fails if fault, must be loaded, idempotent.
    virtual code reload() NOEXCEPT = 0;

    /// Declare content mutation of size bytes at offset (rewritable tables),
    /// before the write. Restores released pages; no effect where unneeded.
    virtual void prepare(size_t offset, size_t size) NOEXCEPT = 0;

    /// Report content mutation of size bytes at offset (rewritable tables),
    /// after the write. Advisory dirty tracking; no effect where unneeded.
    virtual void mark(size_t offset, size_t size) NOEXCEPT = 0;

    /// Report store currency (permits managed head settlement); no effect
    /// where unneeded.
    virtual void current(bool state) NOEXCEPT = 0;

    /// Flush memory map to disk, suspend writes for call, must be loaded.
    virtual code flush() NOEXCEPT = 0;

    /// Flush, unmap and truncate to logical, restartable, idempotent.
    virtual code unload() NOEXCEPT = 0;

    /// Unload and load, causing underyling map to shrink to logical size.
    virtual code shrink() NOEXCEPT = 0;

    /// Unload and load, a body staged or else as a shared (rewritable) map.
    virtual code restage(bool staged) NOEXCEPT = 0;

    /// Dump current logical map to a new file in path, must not exist.
    virtual code dump(const path& path) const NOEXCEPT = 0;

    /// Bytes per element row (the backed column stride, one if scalar).
    virtual size_t width() const NOEXCEPT = 0;

    /// Current of rows/bytes in map (zero if closed).
    virtual size_t size() const NOEXCEPT = 0;

    /// The current count of rows/bytes in map (zero if closed).
    virtual size_t capacity() const NOEXCEPT = 0;

    /// Reduce logical size to specified rows/bytes (false if exceeds logical).
    virtual bool truncate(size_t count) NOEXCEPT = 0;

    /// Increase logical to specified rows/bytes as required (false if fails).
    virtual bool expand(size_t count) NOEXCEPT = 0;

    /// Increase capacity by specified rows/bytes (false only if fails).
    virtual bool reserve(size_t count) NOEXCEPT = 0;

    /// Increase logical by specified rows/bytes, return row of first (or eof).
    virtual size_t allocate(size_t count) NOEXCEPT = 0;

    /// Allocate filled rows/bytes, avoiding memory residency of fill where
    /// backend supports it (head creation path).
    virtual size_t allocate_filled(size_t count) NOEXCEPT = 0;

    /// Report element write completion of count rows/bytes at offset.
    virtual void complete(size_t offset, size_t count) NOEXCEPT = 0;

    /// Report abandonment of allocation of count rows/bytes at offset, which
    /// completes it, written or not.
    virtual void abandon(size_t offset, size_t count) NOEXCEPT = 0;

    /// Rows/bytes below which all writes are complete (size() when quiescent).
    virtual size_t frontier() const NOEXCEPT = 0;

    /// Get remap-protected r/w access to offset (or null) allocated to size.
    virtual memory get_filled(size_t offset, size_t size) NOEXCEPT = 0;

    /// Get remap-protected r/w access to start/offset of memory map (or null).
    /// Pointer is constrained to starting write within full capacity.
    virtual memory get_capacity(size_t offset=zero) const NOEXCEPT = 0;

    /// Same as get_capacity() but within specified column (or null).
    virtual memory get_capacity_at(size_t column,
        size_t offset=zero) const NOEXCEPT = 0;

    /// Get unprotected r/w access to start/offset of memory map (or null).
    /// Pointer is constrained to starting write within full capacity.
    virtual memory::iterator get_raw(size_t offset=zero) const NOEXCEPT = 0;

    /// Get unprotected r/w access to start/offset of memory map (or null).
    /// Pointer is constrained to starting write within full capacity.
    virtual memory::iterator get_raw_at(size_t column,
        size_t offset=zero) const NOEXCEPT = 0;

    /// Get remap-protected r/w access to start/offset of memory map (or null).
    /// Pointer is constrained to starting write within logical allocation.
    virtual memory get(size_t offset=zero) const NOEXCEPT = 0;

    /// Same as get() but within specified column (or null for invalid column).
    /// Pointer is constrained to starting write within logical allocation.
    virtual memory get_at(size_t column,
        size_t offset=zero) const NOEXCEPT = 0;
};

} // namespace database
} // namespace libbitcoin

#endif
