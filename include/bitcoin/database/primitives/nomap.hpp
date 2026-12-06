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
#ifndef LIBBITCOIN_DATABASE_PRIMITIVES_NOMAP_HPP
#define LIBBITCOIN_DATABASE_PRIMITIVES_NOMAP_HPP

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/memory/memory.hpp>
#include <bitcoin/database/primitives/linkage.hpp>
#include <bitcoin/database/primitives/body.hpp>
#include <bitcoin/database/primitives/nohead.hpp>

namespace libbitcoin {
namespace database {

/// Caution: reader/writer hold body remap lock until disposed.
/// Handles should be used for serialization and immediately disposed.
template <class Link, size_t Size, auto Suffix = ""_t>
class nomap
{
public:
    DEFAULT_COPY_MOVE_DESTRUCT(nomap);

    using link = Link;
    using span = system::data_array<Size>;
    static constexpr auto width = Size;
    static constexpr auto suffix = Suffix;

    nomap(storage& header, storage& body) NOEXCEPT;

    /// Setup, not thread safe.
    /// -----------------------------------------------------------------------

    bool create() NOEXCEPT;
    bool close() NOEXCEPT;
    bool backup(bool trim=false) NOEXCEPT;
    bool restore() NOEXCEPT;
    bool verify() const NOEXCEPT;

    /// Unload and load the body, staged or else as a shared (rewritable) map.
    code restage(bool staged) NOEXCEPT;

    /// Sizing.
    /// -----------------------------------------------------------------------

    /// Hash table bucket count (zero).
    size_t buckets() const NOEXCEPT;

    /// Head file bytes.
    size_t head_size() const NOEXCEPT;

    /// Body file bytes.
    size_t body_size() const NOEXCEPT;

    /// Capacity of body in bytes.
    size_t capacity() const NOEXCEPT;

    /// Count of body records (or bytes if slab).
    Link count() const NOEXCEPT;

    /// Reduce count as specified.
    bool truncate(const Link& count) NOEXCEPT;

    /// Increase count as necessary to specified.
    bool expand(const Link& count) NOEXCEPT;

    /// Reserve additional count records to guard against disk full.
    /// Not writer-writer thread safe.
    bool reserve(const Link& count) NOEXCEPT;

    /// Drop the table (truncate to zero and update head size).
    bool drop() NOEXCEPT;

    /// Allocate count records or slab bytes at returned link (follow with put).
    Link allocate(const Link& size) NOEXCEPT;

    /// Abandon allocation of count records or slab bytes at link (completes it).
    void abandon(const Link& link, const Link& size) NOEXCEPT;

    /// Return ptr for batch processing, holds shared lock on storage remap.
    memory get_memory() const NOEXCEPT;

    /// Errors.
    /// -----------------------------------------------------------------------

    /// Get the fault condition.
    code get_fault() const NOEXCEPT;

    /// Get the space required to clear the disk full condition.
    size_t get_space() const NOEXCEPT;

    /// Resume from disk full condition.
    code reload() NOEXCEPT;

    /// Query interface.
    /// -----------------------------------------------------------------------

    /// Get element at link using get_memory() ptr, false if deserialize error.
    template <typename Element, if_equal<Element::size, Size> = true>
    static bool get(const memory& ptr, const Link& link,
        Element& element) NOEXCEPT;

    /// Get element at link.
    template <typename Element, if_equal<Element::size, Size> = true>
    bool get(const Link& link, Element& element) const NOEXCEPT;

    /// Get element at link from its address (unstreamed).
    template <typename Element>
    static bool raw(const memory& ptr, const Link& link,
        Element& element) NOEXCEPT;

    /// Put element.
    template <typename Element, if_equal<Element::size, Size> = true>
    bool put(const Element& element) NOEXCEPT;

    /// Put previously allocated element at link.
    template <typename Element, if_equal<Element::size, Size> = true>
    bool put(const Link& link, const Element& element) NOEXCEPT;
    template <typename Element, if_equal<Element::size, Size> = true>
    bool put(const memory& ptr, const Element& element) NOEXCEPT;

    /// Put previously allocated element at link, using get_memory() ptr.
    template <typename Element, if_equal<Element::size, Size> = true>
    bool put(const memory& ptr, const Link& link,
        const Element& element) NOEXCEPT;

    /// Put element and return link.
    template <typename Element, if_equal<Element::size, Size> = true>
    bool put_link(Link& link, const Element& element) NOEXCEPT;
    template <typename Element, if_equal<Element::size, Size> = true>
    Link put_link(const Element& element) NOEXCEPT;

protected:
    /// memory parameter must be from start (i.e. from get_memory()).
    /// Set allocated element at link, without completion.
    template <typename Element, if_equal<Element::size, Size> = true>
    static bool write(const memory& ptr, const Link& link,
        const Element& element) NOEXCEPT;

private:
    static constexpr auto is_slab = (Size == max_size_t);
    using body = database::body<Link, system::data_array<zero>, Size>;
    using head = database::nohead<Link>;

    // Thread safe (index/top/push).
    // Not thread safe (create/open/close/backup/restore).
    head head_;

    // Thread safe.
    body body_;
};

template <class Schema>
using no_map = nomap<typename Schema::link, Schema::size, Schema::suffix>;

} // namespace database
} // namespace libbitcoin

#define TEMPLATE template <class Link, size_t Size, auto Suffix>
#define CLASS nomap<Link, Size, Suffix>

#include <bitcoin/database/impl/primitives/nomap.ipp>

#undef CLASS
#undef TEMPLATE

#endif
