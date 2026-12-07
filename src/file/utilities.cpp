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
#include <bitcoin/database/file/utilities.hpp>

#if defined(HAVE_WINDOWS)
    #include <io.h>
    #include <share.h>
#else
    #include <unistd.h>
#endif
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <filesystem>
#include <ios>
#include <bitcoin/database/define.hpp>

#if defined(HAVE_WINDOWS) || defined(HAVE_LINUX)
    #define ADVISED_ONLY(name) name
#else
    #define ADVISED_ONLY(name)
#endif

#if defined(POSIX_FADV_DONTNEED)
    #define DONTNEED_ONLY(name) name
#else
    #define DONTNEED_ONLY(name)
#endif

namespace libbitcoin {
namespace database {
namespace file {

using namespace system;
using namespace std::filesystem;
using errorno_t = system::error::errorno_t;

// Many return values are redundant with return codes.
// There is no reason to obtain the return value of these non-discardables.
BC_PUSH_WARNING(DISCARDING_NON_DISCARDABLE)
BC_PUSH_WARNING(NO_IGNORE_RETURN_VALUE)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// File and directory manipulation.
// ----------------------------------------------------------------------------

inline path trim(const path& value) NOEXCEPT
{
    static const string_list trims{ "/", "\\", "\x20" };

    // Trailing slash may cause successful create_directories returning false.
    return to_path(trim_right_copy(from_path(value), trims));
}

// ec not used: it is set (not found) when false, with no way to differentiate
// from false with failure code (and never a code on success).
bool is_directory(const path& directory) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    return is_directory(system::extended_path(directory), ec);
}

bool clear_directory(const path& directory) NOEXCEPT
{
    return !clear_directory_ex(directory);
}

code clear_directory_ex(const path& directory) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    const auto path = system::extended_path(directory);
    remove_all(path, ec);
    if (ec) return ec;
    create_directories(path, ec);
    return ec;
}

bool create_directory(const path& directory) NOEXCEPT
{
    return !create_directory_ex(directory);
}

code create_directory_ex(const path& directory) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    const auto path = system::extended_path(trim(directory));
    const auto created = create_directories(path, ec);
    if (ec || created) return ec;
    return errorno_t::is_a_directory;
}

// ec not used: it is set (not found) when false, with no way to differentiate
// from false with failure code (and never a code on success).
bool is_file(const path& filename) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    return is_regular_file(filename, ec);
}

bool create_file(const path& filename) NOEXCEPT
{
    return !create_file_ex(filename);
}

// std::filesystem does not provide file creation.
code create_file_ex(const path& filename) NOEXCEPT
{
    try
    {
        // Throws.
        ofstream file(filename);

        // Allow throw.
        file.exceptions(std::ifstream::failbit);

        // noexcept.
        if (!file.good())
            return errorno_t::not_a_stream;

        // Sets failbit (but not noexcept).
        file.close();

        // noexcept.
        return file.good() ? errorno_t::no_error : errorno_t::not_a_stream;
    }
    catch (const std::ios_base::failure& e)
    {
        // Prefer throw, since we get a platform code.
        return e.code();
    }
}

bool create_file(const path& to, const uint8_t* data, size_t size) NOEXCEPT
{
    return !create_file_ex(to, data, size);
}

// std::filesystem does not provide file creation.
code create_file_ex(const path& to, const uint8_t* data, size_t size) NOEXCEPT
{
    // Binary mode on Windows ensures that \n not replaced with \r\n.
    try
    {
        // Throws.
        ofstream file(to, std::ios_base::binary);

        // Allow throw.
        file.exceptions(std::ifstream::failbit);

        // noexcept.
        if (!file.good())
            return errorno_t::not_a_stream;

        // May throw.
        file.write(pointer_cast<const char>(data), size);

        // noexcept.
        if (!file.good())
            return errorno_t::not_a_stream;

        // Sets failbit (but not noexcept).
        file.close();

        // noexcept.
        return file.good() ? errorno_t::no_error : errorno_t::stream_timeout;
    }
    catch (const std::ios_base::failure& e)
    {
        // Prefer throw, since we get a platform code.
        return e.code();
    }
}

// directory|file
bool remove(const path& name) NOEXCEPT
{
    return !remove_ex(name);
}

// directory|file
// Error code not set if file did not exist.
code remove_ex(const path& name) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    remove(system::extended_path(name), ec);
    return ec;
}

// directory|file
bool rename(const path& from, const path& to) NOEXCEPT
{
    return !rename_ex(from, to);
}

// directory|file
code rename_ex(const path& from, const path& to) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    rename(system::extended_path(from), system::extended_path(to), ec);
    return ec;
}

// file
bool copy(const path& from, const path& to) NOEXCEPT
{
    return !copy_ex(from, to);
}

// file
code copy_ex(const path& from, const path& to) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    copy_file(system::extended_path(from), system::extended_path(to), ec);
    return ec;
}

// directory
bool copy_directory(const path& from, const path& to) NOEXCEPT
{
    return !copy_directory_ex(from, to);
}

// directory
code copy_directory_ex(const path& from, const path& to) NOEXCEPT
{
    if (file::is_directory(to))
        return errorno_t::is_a_directory;

    if (!file::is_directory(from))
        return errorno_t::not_a_directory;

    code ec{ errorno_t::no_error };
    copy(system::extended_path(from), system::extended_path(to), ec);
    return ec;
}

// directory
bool flush_directory(const path& directory) NOEXCEPT
{
    return !flush_directory_ex(directory);
}

// directory
code flush_directory_ex(const path& directory) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    directory_iterator it{ system::extended_path(directory), ec };

    for (const directory_iterator end{}; !ec && (it != end);
        it.increment(ec))
    {
        if (!it->is_regular_file(ec) || ec)
            continue;

        int descriptor{};
        if ((ec = open_ex(descriptor, it->path())))
            return ec;

        if ((ec = flush_ex(descriptor)))
        {
            /* bool */ close(descriptor);
            return ec;
        }

        if ((ec = close_ex(descriptor)))
            return ec;
    }

    return ec;
}

// directory
bool discharge_directory(const path& to) NOEXCEPT
{
    return !discharge_directory_ex(to);
}

// directory
// Remove archival clone from page cache. Synchronize before advising.
code discharge_directory_ex(const path& DONTNEED_ONLY(to)) NOEXCEPT
{
    code ec{ errorno_t::no_error };

#if defined(POSIX_FADV_DONTNEED)
    directory_iterator it{ system::extended_path(to), ec };

    for (const directory_iterator end{}; !ec && (it != end);
        it.increment(ec))
    {
        if (!it->is_regular_file(ec) || ec)
            continue;

        system::error::clear_errno();
        const auto descriptor = ::open(it->path().c_str(), O_RDONLY);
        if (descriptor == -1)
            return system::error::get_errno();

        if (::fsync(descriptor) == -1)
        {
            /* bool */ close(descriptor);
            return system::error::get_errno();
        }

        // posix_fadvise returns the error value (does not set errno).
        const auto result = ::posix_fadvise(descriptor, 0, 0,
            POSIX_FADV_DONTNEED);
        if (!is_zero(result))
        {
            /* bool */ close(descriptor);
            errno = result;
            return system::error::get_errno();
        }

        if (!close(descriptor))
            return system::error::get_errno();
    }
#endif // POSIX_FADV_DONTNEED

    return ec;
}

// File sizing.
// ----------------------------------------------------------------------------

bool size(size_t& out, const path& filename) NOEXCEPT
{
    return !size_ex(out, filename);
}

code size_ex(size_t& out, const path& filename) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    const auto size = file_size(system::extended_path(filename), ec);
    if (ec)
        return ec;

    if (is_limited<size_t>(size))
        return errorno_t::value_too_large;

    out = possible_narrow_cast<size_t>(size);
    return ec;
}

bool space(uint64_t& out, const path& filename) NOEXCEPT
{
    return !space_ex(out, filename);
}

code space_ex(uint64_t& out, const path& filename) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    const auto space_ = space( system::extended_path(filename), ec);
    if (ec)
        return ec;

    out = space_.available;
    return ec;
}

bool capacity(uint64_t& out, const path& filename) NOEXCEPT
{
    return !capacity_ex(out, filename);
}

code capacity_ex(uint64_t& out, const path& filename) NOEXCEPT
{
    code ec{ errorno_t::no_error };
    const auto space_ = space(system::extended_path(filename), ec);
    if (ec)
        return ec;

    out = space_.capacity;
    return ec;
}

// File descriptor functions required for memory mapping.
// ----------------------------------------------------------------------------

int open(const path& filename, bool,
    advice ADVISED_ONLY(access)) NOEXCEPT
{
    const auto path = system::extended_path(filename);
    int file_descriptor{};

#if defined(HAVE_WINDOWS)
    // Advice is elective (unhinted is cache manager default) and configured
    // from read pattern (see database::advice).
    // Order follows advice enumeration.
    static constexpr std::array<int, 4> hints
    {
        0, _O_RANDOM, _O_SEQUENTIAL, _O_RANDOM
    };

    // _wsopen_s and wstring do not throw (but are unannotated).
    // sets file_descriptor = -1 and errno on error.
    const auto hint = hints.at(to_value(access));
    ::_wsopen_s(&file_descriptor, path.c_str(),
        O_RDWR | _O_BINARY | hint, _SH_DENYWR, _S_IREAD | _S_IWRITE);
#elif defined(HAVE_LINUX)
    // open sets errno on failure.
    file_descriptor = ::open(path.c_str(), O_RDWR, S_IRUSR | S_IWUSR);

    // Advice is elective (normal is kernel default) and configured from read
    // pattern (see database::advice); random is structural.
    if ((file_descriptor != -1) && (access != advice::normal))
    {
        // Order follows the advice enumeration.
        static constexpr std::array<int, 4> advices
        {
            POSIX_FADV_NORMAL, POSIX_FADV_RANDOM, POSIX_FADV_SEQUENTIAL,
            POSIX_FADV_RANDOM
        };

        // posix_fadvise returns error on failure.
        const auto result = ::posix_fadvise(file_descriptor, 0, 0,
            advices.at(to_value(access)));
        if (!is_zero(result))
        {
            close(file_descriptor);
            file_descriptor = -1;
            errno = result;
        }
    }

    if (file_descriptor != -1)
    {
        // _SH_DENYWR equivalent.
        const struct flock lock{ F_WRLCK, SEEK_SET, 0, 0 };
        if (::fcntl(file_descriptor, F_SETLK, &lock) == -1)
        {
            const auto last = errno;
            close(file_descriptor);
            file_descriptor = -1;
            errno = last;
        }
    }
#else
    // open sets errno on failure.
    file_descriptor = ::open(path.c_str(), O_RDWR, S_IRUSR | S_IWUSR);
#endif // HAVE_WINDOWS

    return file_descriptor;
}

code open_ex(int& file_descriptor, const path& filename, bool random,
    advice access) NOEXCEPT
{
    system::error::clear_errno();
    file_descriptor = open(filename, random, access);
    return system::error::get_errno();
}

bool close(int file_descriptor) NOEXCEPT
{
    // close and _close() set errno on failure.
#if defined(HAVE_WINDOWS)
    return is_zero(::_close(file_descriptor));
#else
    return is_zero(::close(file_descriptor));
#endif
}

code close_ex(int file_descriptor) NOEXCEPT
{
    system::error::clear_errno();
    close(file_descriptor);
    return system::error::get_errno();
}

bool flush(int file_descriptor) NOEXCEPT
{
    if (file_descriptor == -1)
    {
        system::error::set_errno(errorno_t::invalid_argument);
        return false;
    }

    // _commit, fcntl and fsync set errno on failure.
#if defined(HAVE_WINDOWS)
    return is_zero(::_commit(file_descriptor));
#elif defined(F_FULLFSYNC)
    // fsync does not flush drive cache on macOS.
    return ::fcntl(file_descriptor, F_FULLFSYNC, 0) != -1;
#else
    return is_zero(::fsync(file_descriptor));
#endif
}

code flush_ex(int file_descriptor) NOEXCEPT
{
    system::error::clear_errno();
    flush(file_descriptor);
    return system::error::get_errno();
}

bool size(size_t& out, int file_descriptor) NOEXCEPT
{
    if (file_descriptor == -1)
    {
        system::error::set_errno(errorno_t::invalid_argument);
        return false;
    }

    // _fstat64, _fstat32 and fstat set errno on failure.
    // Required because off_t is defined as long, which is 32|64 bits in msvc
    // and 64 bits in linux/osx, and stat contains off_t.
#if defined(HAVE_WINDOWS)
#if defined(HAVE_X64)
    struct _stat64 sbuf{};
    if (_fstat64(file_descriptor, &sbuf) == -1)
        return false;
#else
    struct _stat32 sbuf{};
    if (_fstat32(file_descriptor, &sbuf) == -1)
        return false;
#endif
#else
    // Limited to 32 bit files on 32 bit systems.
    struct stat sbuf{};
    if (fstat(file_descriptor, &sbuf) == -1)
        return false;
#endif
    if (is_limited<size_t>(sbuf.st_size))
    {
        system::error::set_errno(errorno_t::value_too_large);
        return false;
    }

    out = possible_narrow_sign_cast<size_t>(sbuf.st_size);
    return true;
}

code size_ex(size_t& out, int file_descriptor) NOEXCEPT
{
    system::error::clear_errno();
    size(out, file_descriptor);
    return system::error::get_errno();
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace file
} // namespace database
} // namespace libbitcoin
