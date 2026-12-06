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
#ifndef LIBBITCOIN_DATABASE_PRIMITIVES_HASHMAPS_HPP
#define LIBBITCOIN_DATABASE_PRIMITIVES_HASHMAPS_HPP

#include <atomic>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/memory/memory.hpp>
#include <bitcoin/database/primitives/hashhead.hpp>
#include <bitcoin/database/primitives/iterator.hpp>
#include <bitcoin/database/primitives/keys.hpp>
#include <bitcoin/database/primitives/linkage.hpp>
#include <bitcoin/database/primitives/body.hpp>

namespace libbitcoin {
namespace database {

/// SoA aggregate hash table: one keyed spine with satellite record columns.
/// Column zero is keyed spine (link/key/value rows searchable from hash head).
/// Trailing Widths are satellite records sharing spine's row count, with
/// allocation unified across all columns (one lock). One storage backs all
/// columns, so any column accessor guards body against remap.
/// Caution: iterator/reader/finalizer hold body remap lock until disposed.
/// Handles should be used for serialization and immediately disposed.
template <class Link, class Key, size_t RowSize, size_t CellSize,
    size_t... Widths>
class hashmaps
{
public:
    DELETE_COPY_MOVE_DESTRUCT(hashmaps);

    using key = Key;
    using link = Link;
    using iterator = database::iterator<Link, Key, RowSize>;

    template <size_t Column>
    static constexpr size_t width = std::get<Column>
    (
        std::array<size_t, add1(sizeof...(Widths))>{ RowSize, Widths... }
    );

    hashmaps(storage& header, storage& body, const Link& buckets,
        size_t expected=zero) NOEXCEPT;

    /// Setup, not thread safe.
    /// -----------------------------------------------------------------------

    bool create() NOEXCEPT;
    bool clear() NOEXCEPT;
    bool drop() NOEXCEPT;
    bool close() NOEXCEPT;
    bool backup(bool trim=false) NOEXCEPT;
    bool restore() NOEXCEPT;
    bool verify() const NOEXCEPT;

    /// Unload and load the body, staged or else as shared (rewritable) maps.
    code restage(bool staged) NOEXCEPT;

    /// Sizing.
    /// -----------------------------------------------------------------------

    /// The instance is enabled (has buckets).
    bool enabled() const NOEXCEPT;

    /// Hash table bucket count.
    size_t buckets() const NOEXCEPT;

    /// Head buckets for expected elements (hashhead::derive_buckets).
    static uint32_t derive_buckets(uint64_t expected, uint32_t low,
        uint32_t high) NOEXCEPT;

    /// Bucket filter (hashhead::filter_t).
    using filter_t = typename hashhead<Link, Key, CellSize>::filter_t;
    static constexpr size_t filter_bits =
        hashhead<Link, Key, CellSize>::filter_bits;
    static constexpr size_t filter_k_max =
        hashhead<Link, Key, CellSize>::filter_k_max;

    /// Optimal filter k-value for expected load factor (hashhead::optimal_k).
    static size_t optimal_k(size_t count, size_t buckets) NOEXCEPT;

    /// Expected filter false positive rate (hashhead::false_positive).
    static double false_positive(size_t k, double load_factor) NOEXCEPT;

    /// Expected filter false positive walk (hashhead::expected_walk).
    static double expected_walk(size_t k, double load_factor) NOEXCEPT;

    /// Filter selections, derived at construct, overridden by set_filter_k.
    size_t filter_k() const NOEXCEPT;

    /// Set filter selections from stored envelope (not thread safe).
    bool set_filter_k(size_t k) NOEXCEPT;

    /// Set bucket count from stored envelope (not thread safe).
    bool set_buckets(size_t buckets) NOEXCEPT;

    /// Head file bytes.
    size_t head_size() const NOEXCEPT;

    /// Aggregate body bytes across all columns.
    size_t body_size() const NOEXCEPT;

    /// Aggregate body byte capacity across all columns.
    size_t capacity() const NOEXCEPT;

    /// Count of body records (common across columns).
    Link count() const NOEXCEPT;

    /// Reduce count as specified (no record at or above it may be linked).
    bool truncate(const Link& count) NOEXCEPT;

    /// Reserve additional count records to guard against disk full.
    /// Not writer-writer thread safe.
    bool reserve(const Link& count) NOEXCEPT;

    /// Diagnostic counters.
    /// -----------------------------------------------------------------------

    /// Count of puts resulting in table body search to detect duplication.
    size_t positive_search_count() const NOEXCEPT;

    /// Count of puts not resulting in table body search to detect duplication.
    size_t negative_search_count() const NOEXCEPT;

    /// Errors.
    /// -----------------------------------------------------------------------

    /// Get the fault condition.
    code get_fault() const NOEXCEPT;

    /// Get the space required to clear the disk full condition.
    size_t get_space() const NOEXCEPT;

    /// Resume from disk full condition.
    code reload() NOEXCEPT;

    /// Query interface, iterator is not thread safe.
    /// -----------------------------------------------------------------------

    /// Return the link at the top of the conflict list (for table scanning).
    inline Link top(const Link& list) const NOEXCEPT;

    /// True if an instance of object with key exists.
    inline bool exists(const memory& ptr, const Key& key) const NOEXCEPT;
    inline bool exists(const Key& key) const NOEXCEPT;

    /// Return first element link or terminal if not found/error.
    inline Link first(const memory& ptr, const Key& key) const NOEXCEPT;
    inline Link first(const Key& key) const NOEXCEPT;

    /// Iterator holds shared lock on storage remap.
    inline iterator it(Key&& key) const NOEXCEPT;
    inline iterator it(const Key& key) const NOEXCEPT;

    /// Unified allocation across all columns (one lock).
    /// Allocate count records at returned link (follow with set|put).
    inline Link allocate(const Link& size) NOEXCEPT;

    /// Abandon allocation of count records at link (completes it).
    inline void abandon(const Link& link, const Link& count) NOEXCEPT;

    /// Column base ptr for batch processing (holds shared lock on body remap).
    template <size_t Column = zero>
    inline memory get_memory() const NOEXCEPT;

    /// Column base iterator, null if empty (guard required).
    template <size_t Column>
    inline memory::iterator get_raw() const NOEXCEPT;

    /// Return the associated search key (terminal link returns default).
    inline Key get_key(const memory& ptr, const Link& link) const NOEXCEPT;
    Key get_key(const Link& link) NOEXCEPT;

    /// Spine (column zero).
    /// -----------------------------------------------------------------------

    /// Get first element matching the search key, false if not found/error.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline bool find(const Key& key, Element& element) const NOEXCEPT;

    /// Get first element matching the search key, and return its link.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline Link find_link(const Key& key, Element& element) const NOEXCEPT;

    /// Get element at link, false if deserialize error.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline bool get(const Link& link, Element& element) const NOEXCEPT;

    /// Get element at link using get_memory() ptr, false if deserialize error.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    static inline bool get(const memory& ptr, const Link& link,
        Element& element) NOEXCEPT;

    /// Get element at link, false if deserialize error.
    /// Iterator must not be terminal, must be guarded by caller.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    static inline bool get(const iterator& it, Element& element) NOEXCEPT;

    /// Get element at link using it memory object, false if deserialize error.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    static inline bool get(const iterator& it, const Link& link,
        Element& element) NOEXCEPT;

    /// Set element into previously allocated link (follow with commit).
    template <typename Element, if_equal<Element::size, RowSize> = true>
    static bool set(const memory& ptr, const Link& link, const Key& key,
        const Element& element) NOEXCEPT;

    /// Set element into previously allocated link (follow with commit).
    template <typename Element, if_equal<Element::size, RowSize> = true>
    bool set(const Link& link, const Key& key, const Element& element) NOEXCEPT;

    /// Allocate and set element, and return link (follow with commit).
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline Link set_link(const Key& key, const Element& element) NOEXCEPT;
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline bool set_link(Link& link, const Key& key,
        const Element& element) NOEXCEPT;

    /// Allocate, set, commit element to key, and return link.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline Link put_link(const Key& key, const Element& element) NOEXCEPT;
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline bool put_link(Link& link, const Key& key,
        const Element& element) NOEXCEPT;

    /// Allocate, set, commit element to key.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline bool put(const Key& key, const Element& element) NOEXCEPT;

    /// Set and commit previously allocated element at link to key.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline bool put(const Link& link, const Key& key,
        const Element& element) NOEXCEPT;

    /// Set/commit allocated element at link to key, using get_memory() ptr.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline bool put(const memory& ptr, const Link& link,
        const Key& key, const Element& element) NOEXCEPT;

    /// Set/commit allocated element at link to key, using get_memory() ptr.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    inline bool put(bool& duplicate, const memory& ptr, const Link& link,
        const Key& key, const Element& element) NOEXCEPT;

    /// Commit previously set element at link to key.
    inline Link commit_link(const Link& link, const Key& key) NOEXCEPT;
    inline bool commit(const Link& link, const Key& key) NOEXCEPT;
    bool commit(const memory& ptr, const Link& link, const Key& key) NOEXCEPT;

    /// Satellites (nonzero Column).
    /// -----------------------------------------------------------------------

    /// Get element from column at link using column base ptr (deserialize).
    template <size_t Column, typename Element>
    static bool get(const memory& ptr, const Link& link,
        Element& element) NOEXCEPT;

    /// Get element from column at link.
    template <size_t Column, typename Element>
    bool get(const Link& link, Element& element) const NOEXCEPT;

    /// Get element from column at link (guard required).
    template <size_t Column, typename Element>
    bool get_raw(const Link& link, Element& element) const NOEXCEPT;

    /// Put previously allocated element to column at link (guard required).
    template <size_t Column, typename Element>
    bool put(const Link& link, const Element& element) NOEXCEPT;

protected:
    /// memory parameter must be from start (i.e. from get_memory()).
    /// Get first element matching key, from top link and whole table memory.
    static Link first(const memory& ptr, const Link& link,
        const Key& key) NOEXCEPT;

    /// memory parameter must be from start (i.e. from get_memory()).
    /// Get element at link using memory object, false if deserialize error.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    static bool read(const memory& ptr, const Link& link,
        Element& element) NOEXCEPT;

    /// memory parameter must be from start (i.e. from get_memory()).
    /// Set and push allocated element at link to key, without completion.
    template <typename Element, if_equal<Element::size, RowSize> = true>
    bool write(const memory& ptr, const Link& link, const Key& key,
        const Element& element) NOEXCEPT;
    template <typename Element, if_equal<Element::size, RowSize> = true>
    bool write(Link& previous, const memory& ptr, const Link& link,
        const Key& key, const Element& element) NOEXCEPT;

    /// memory parameter must be from start (i.e. from get_memory()).
    /// Push previously set element at link to key, without completion.
    bool push(const memory& ptr, const Link& link, const Key& key) NOEXCEPT;

    /// Get element from column at raw iterator (unguarded memory access).
    template <size_t Column, typename Element>
    bool get(memory::iterator it, Element& element) const NOEXCEPT;

    /// Put element to column at raw iterator (unguarded memory access).
    template <size_t Column, typename Element>
    bool put(memory::iterator it, const Element& element) NOEXCEPT;

private:
    static constexpr auto is_slab = (RowSize == max_size_t);
    static constexpr auto key_size = keys::size<Key>();
    static constexpr auto index_size = Link::size + key_size;
    using head = database::hashhead<Link, Key, CellSize>;
    using body = database::bodys<Link, Key, RowSize, Widths...>;

    // Thread safe (index/top/push).
    // Not thread safe (create/open/close/backup/restore).
    head head_;

    // Thread safe.
    body body_;
    std::atomic<size_t> negative_{};
    std::atomic<size_t> positive_{};
};

/// Spine is the keyed spine schema; Columns are satellite column tables.
template <typename Spine, typename... Columns>
using hash_maps = hashmaps<typename Spine::link, typename Spine::key,
    Spine::size, Spine::cell, Columns::width...>;

} // namespace database
} // namespace libbitcoin

#define TEMPLATE template <class Link, class Key, size_t RowSize, \
    size_t CellSize, size_t... Widths>
#define CLASS hashmaps<Link, Key, RowSize, CellSize, Widths...>
#define ELEMENT_CONSTRAINT template <class Element, \
    if_equal<Element::size, RowSize>>

#include <bitcoin/database/impl/primitives/hashmaps.ipp>

#undef CLASS
#undef TEMPLATE

#endif
