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
#include <bitcoin/database/memory/utilities.hpp>

#if defined(HAVE_WINDOWS)
    #include <windows.h>
    #include <psapi.h>
    #include <winioctl.h>
#else
    #include <sys/mman.h>
    #include <sys/resource.h>
    #include <unistd.h>
#endif
#if defined(HAVE_APPLE)
    #include <libproc.h>
    #include <mach/mach.h>
    #include <sys/sysctl.h>
#endif
#if defined(HAVE_FREEBSD)
    #include <sys/types.h>
    #include <sys/sysctl.h>
    #include <sys/user.h>
#endif
#if defined(HAVE_LINUX)
    #include <algorithm>
    #include <cinttypes>
    #include <cstdio>
    #include <fstream>
    #include <sys/stat.h>
    #include <sys/sysmacros.h>
    #include <sys/vfs.h>
#endif
#include <filesystem>
#include <span>
#include <system_error>
#include <bitcoin/database/define.hpp>

namespace libbitcoin {
namespace database {

using namespace system;

#if defined(HAVE_WINDOWS)

size_t page_size() NOEXCEPT
{
    SYSTEM_INFO info{};
    ::GetSystemInfo(&info);

    BC_ASSERT(!is_limited<size_t>(info.dwPageSize));
    return info.dwPageSize;
}

uint64_t system_memory() NOEXCEPT
{
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    return is_zero(::GlobalMemoryStatusEx(&status)) ? zero :
        status.ullTotalPhys;
}

uint64_t physical_memory() NOEXCEPT
{
    // Total physical excludes only hardware reservations,
    // which rounding up to whole gibibyte absorbs.
    constexpr auto gibibyte = power2<uint64_t>(30u);
    const auto memory = system_memory();
    return ceilinged_multiply(ceilinged_divide(memory, gibibyte), gibibyte);
}

uint64_t system_free() NOEXCEPT
{
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    return is_zero(::GlobalMemoryStatusEx(&status)) ? zero :
        status.ullAvailPhys;
}

uint64_t system_available() NOEXCEPT
{
    // Windows available physical memory is the correct semantic directly.
    return system_free();
}

uint64_t process_resident() NOEXCEPT
{
    PROCESS_MEMORY_COUNTERS counters{};
    counters.cb = sizeof(counters);
    return is_zero(::GetProcessMemoryInfo(::GetCurrentProcess(), &counters,
        sizeof(counters))) ? zero :
        possible_wide_cast<uint64_t>(counters.WorkingSetSize);
}

uint64_t process_virtual() NOEXCEPT
{
    // Private commit, as working set excludes paged out memory.
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    return is_zero(::GetProcessMemoryInfo(::GetCurrentProcess(),
        pointer_cast<PROCESS_MEMORY_COUNTERS>(&counters), sizeof(counters))) ?
        zero : counters.PrivateUsage;
}

// File times are in hundreds of nanoseconds.
static uint64_t to_ticks(const FILETIME& time) NOEXCEPT
{
    return shift_left<uint64_t>(time.dwHighDateTime, 32u) | time.dwLowDateTime;
}

double process_processor() NOEXCEPT
{
    FILETIME created{};
    FILETIME exited{};
    FILETIME kernel{};
    FILETIME user{};
    if (is_zero(::GetProcessTimes(::GetCurrentProcess(), &created, &exited,
        &kernel, &user)))
        return {};

    constexpr auto ticks = 10'000'000.0;
    return to_floating(ceilinged_add(to_ticks(kernel), to_ticks(user))) /
        ticks;
}

size_t process_handles() NOEXCEPT
{
    DWORD count{};
    return is_zero(::GetProcessHandleCount(::GetCurrentProcess(), &count)) ?
        zero : count;
}

uint64_t process_handle_limit() NOEXCEPT
{
    // No fixed per process handle limit.
    return zero;
}

size_t system_pressure() NOEXCEPT
{
    // The kernel low memory resource signal (no configurable threshold).
    BOOL low{ FALSE };
    const auto handle = ::CreateMemoryResourceNotification(
        ::LowMemoryResourceNotification);

    if (handle == NULL)
        return zero;

    const auto success = !is_zero(::QueryMemoryResourceNotification(handle,
        &low));
    ::CloseHandle(handle);

    return success ? (low == FALSE ? 1_size : 4_size) : zero;
}

uint64_t system_compressed() NOEXCEPT
{
    // No cheap source (performance counters only).
    return zero;
}

bool resident(const data_slab& region) NOEXCEPT
{
    if (region.empty())
        return true;

    std::array<PSAPI_WORKING_SET_EX_INFORMATION, two> pages{};
    pages.front().VirtualAddress = region.begin();
    pages.back().VirtualAddress = std::prev(region.end());
    const auto bytes = possible_narrow_cast<DWORD>(pages.size() *
        sizeof(PSAPI_WORKING_SET_EX_INFORMATION));

    if (is_zero(::QueryWorkingSetEx(::GetCurrentProcess(), pages.data(),
        bytes)))
        return true;

    return is_nonzero(pages.front().VirtualAttributes.Valid)
        && is_nonzero(pages.back().VirtualAttributes.Valid);
}

void prefetch(const std::span<const data_slab>& regions) NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    std::vector<WIN32_MEMORY_RANGE_ENTRY> ranges{};
    ranges.reserve(regions.size());
    for (const auto& region: regions)
        if (!region.empty())
            ranges.push_back({ region.begin(), region.size() });

    BC_POP_WARNING()

    if (!ranges.empty())
        ::PrefetchVirtualMemory(::GetCurrentProcess(), ranges.size(),
            ranges.data(), 0);
}

#else // HAVE_WINDOWS

size_t page_size() NOEXCEPT
{
    errno = 0;
    const auto size = sysconf(_SC_PAGESIZE);
    if (is_zero(errno) && !is_negative(size))
    {
        BC_ASSERT(!is_limited<size_t>(size));
        return possible_narrow_sign_cast<size_t>(size);
    }

    return zero;
}

uint64_t system_memory() NOEXCEPT
{
    errno = 0;
    const int64_t pages = sysconf(_SC_PHYS_PAGES);
    if (is_zero(errno) && !is_negative(pages))
    {
        // Failed page_size also results in zero return.
        const auto size = possible_wide_cast<uint64_t>(page_size());
        return ceilinged_multiply(to_unsigned(pages), size);
    }

    return zero;
}

uint64_t physical_memory() NOEXCEPT
{
#if defined(HAVE_LINUX)
    // Zone present pages exclude only firmware carveouts and address holes,
    // which rounding up to whole gibibyte absorbs.
    constexpr auto gibibyte = power2<uint64_t>(30u);
    if (const auto file = std::fopen("/proc/zoneinfo", "r"))
    {
        char line[128];
        uint64_t pages{};
        uint64_t present{};
        while (!is_null(std::fgets(line, sizeof(line), file)))
        {
            if (std::sscanf(line, " present %" SCNu64, &present) == 1)
                pages += present;
        }

        std::fclose(file);
        const auto bytes = ceilinged_multiply<uint64_t>(pages, page_size());
        if (!is_zero(bytes))
            return ceilinged_multiply(ceilinged_divide(bytes, gibibyte),
                gibibyte);
    }
#endif

    // Failed or no platform source.
    return system_memory();
}

uint64_t system_free() NOEXCEPT
{
#if defined(HAVE_APPLE)
    auto count = HOST_VM_INFO64_COUNT;
    vm_statistics64_data_t statistics{};
    if (::host_statistics64(::mach_host_self(), HOST_VM_INFO64,
        pointer_cast<integer_t>(&statistics), &count) == KERN_SUCCESS)
    {
        return ceilinged_multiply<uint64_t>(statistics.free_count, page_size());
    }
#elif defined(HAVE_FREEBSD)
    u_int pages{};
    auto length = sizeof(pages);
    if (is_zero(::sysctlbyname("vm.stats.vm.v_free_count", &pages, &length,
        nullptr, 0)))
    {
        return ceilinged_multiply<uint64_t>(pages, page_size());
    }
#else
    errno = 0;
    const int64_t pages = sysconf(_SC_AVPHYS_PAGES);
    if (is_zero(errno) && !is_negative(pages))
    {
        // Failed page_size() also results in zero return.
        const auto size = possible_wide_cast<uint64_t>(page_size());
        return ceilinged_multiply(to_unsigned(pages), size);
    }
#endif

    // Failed or no platform source.
    return zero;
}

uint64_t system_available() NOEXCEPT
{
#if defined(HAVE_APPLE)
    // Free plus purgeable plus file-backed (external) pages are available to
    // allocation without compression or swap.
    auto count = HOST_VM_INFO64_COUNT;
    vm_statistics64_data_t statistics{};
    if (::host_statistics64(::mach_host_self(), HOST_VM_INFO64,
        pointer_cast<integer_t>(&statistics), &count) == KERN_SUCCESS)
    {
        const auto pages = statistics.free_count + statistics.purgeable_count +
            statistics.external_page_count;
        return ceilinged_multiply<uint64_t>(pages, page_size());
    }
#elif defined(HAVE_LINUX)
    // MemAvailable is kernel estimate of memory available to allocation without
    // swapping (includes reclaimable file cache).
    if (const auto file = std::fopen("/proc/meminfo", "r"))
    {
        char line[128];
        uint64_t kilobytes{};
        while (!is_null(std::fgets(line, sizeof(line), file)))
        {
            if (std::sscanf(line, "MemAvailable: %" SCNu64 " kB",
                &kilobytes) == 1)
            {
                std::fclose(file);
                return ceilinged_multiply<uint64_t>(kilobytes, 1024u);
            }
        }

        std::fclose(file);
    }
#endif

    // Failed or no platform source (free approximates on other platforms).
    return system_free();
}

uint64_t process_resident() NOEXCEPT
{
#if defined(HAVE_APPLE)
    mach_task_basic_info_data_t information{};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (::task_info(mach_task_self(), MACH_TASK_BASIC_INFO,
        pointer_cast<integer_t>(&information), &count) == KERN_SUCCESS)
    {
        return information.resident_size;
    }
#elif defined(HAVE_LINUX)
    // Process memory in pages: total program size, then resident set size.
    if (const auto file = std::fopen("/proc/self/statm", "r"))
    {
        uint64_t pages{};
        const auto fields = std::fscanf(file, "%*u %" SCNu64, &pages);
        std::fclose(file);

        if (is_one(fields))
            return ceilinged_multiply<uint64_t>(pages, page_size());
    }
#endif

    // Failed or no platform source.
    return zero;
}

uint64_t process_virtual() NOEXCEPT
{
#if defined(HAVE_APPLE)
    mach_task_basic_info_data_t information{};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (::task_info(mach_task_self(), MACH_TASK_BASIC_INFO,
        pointer_cast<integer_t>(&information), &count) == KERN_SUCCESS)
    {
        return information.virtual_size;
    }
#elif defined(HAVE_FREEBSD)
    struct kinfo_proc information{};
    auto length = sizeof(information);
    std::array<int, 4> mib{ CTL_KERN, KERN_PROC, KERN_PROC_PID, ::getpid() };
    if (is_zero(::sysctl(mib.data(), mib.size(), &information, &length,
        nullptr, 0)))
        return information.ki_size;
#elif defined(HAVE_LINUX)
    // Process memory in pages: total program size, then resident set size.
    if (const auto file = std::fopen("/proc/self/statm", "r"))
    {
        uint64_t pages{};
        const auto fields = std::fscanf(file, "%" SCNu64, &pages);
        std::fclose(file);

        if (is_one(fields))
            return ceilinged_multiply<uint64_t>(pages, page_size());
    }
#endif

    // Failed or no platform source.
    return zero;
}

static double to_seconds(const ::timeval& time) NOEXCEPT
{
    return to_floating(time.tv_sec) + to_floating(time.tv_usec) / 1'000'000.0;
}

double process_processor() NOEXCEPT
{
    struct ::rusage usage{};
    if (!is_zero(::getrusage(RUSAGE_SELF, &usage)))
        return {};

    return to_seconds(usage.ru_utime) + to_seconds(usage.ru_stime);
}

size_t process_handles() NOEXCEPT
{
#if defined(HAVE_APPLE)
    const auto pid = ::getpid();
    const auto bytes = ::proc_pidinfo(pid, PROC_PIDLISTFDS, 0, nullptr, 0);
    if (is_negative(bytes) || is_zero(bytes))
        return zero;

    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    std::vector<proc_fdinfo> handles(to_unsigned(bytes) / sizeof(proc_fdinfo));
    BC_POP_WARNING()

    const auto size = possible_narrow_and_sign_cast<int>(handles.size() *
        sizeof(proc_fdinfo));
    const auto used = ::proc_pidinfo(pid, PROC_PIDLISTFDS, 0, handles.data(),
        size);
    return is_negative(used) ? zero : to_unsigned(used) / sizeof(proc_fdinfo);
#elif defined(HAVE_LINUX)
    // The iteration itself holds one descriptor, which is counted.
    std::error_code ec{};
    size_t count{};
    std::filesystem::directory_iterator it{ "/proc/self/fd", ec };
    for (; !ec && it != std::filesystem::directory_iterator{};
        it.increment(ec))
        ++count;

    return ec ? zero : count;
#else
    // No platform source.
    return zero;
#endif
}

uint64_t process_handle_limit() NOEXCEPT
{
    struct ::rlimit limit{};
    if (!is_zero(::getrlimit(RLIMIT_NOFILE, &limit)) ||
        limit.rlim_cur == RLIM_INFINITY)
        return zero;

    return limit.rlim_cur;
}

size_t system_pressure() NOEXCEPT
{
#if defined(HAVE_APPLE)
    int level{};
    auto size = sizeof(level);
    if (is_zero(::sysctlbyname("kern.memorystatus_vm_pressure_level", &level,
        &size, nullptr, 0)))
    {
        return possible_narrow_sign_cast<size_t>(level);
    }
#elif defined(HAVE_LINUX)
    // PSI (requires CONFIG_PSI): fraction of recent wall time tasks
    // stalled on memory reclaim. Tenth of time stalled treated as
    // genuine pressure, partial (some) as warning and total (full)
    // as critical, mapping to macos memorystatus level semantics.
    if (const auto file = std::fopen("/proc/pressure/memory", "r"))
    {
        char line[128];
        auto level = one;
        double average10{};
        while (!is_null(std::fgets(line, sizeof(line), file)))
        {
            if ((std::sscanf(line, "some average10=%lf", &average10) == 1) &&
                (average10 >= 10.0))
                level = std::max(level, 2_size);

            if ((std::sscanf(line, "full average10=%lf", &average10) == 1) &&
                (average10 >= 10.0))
                level = std::max(level, 4_size);
        }

        std::fclose(file);
        return level;
    }
#endif

    // Failed or no platform source.
    return zero;
}

uint64_t system_compressed() NOEXCEPT
{
#if defined(HAVE_APPLE)
    auto count = HOST_VM_INFO64_COUNT;
    vm_statistics64_data_t statistics{};
    if (::host_statistics64(::mach_host_self(), HOST_VM_INFO64,
        pointer_cast<integer_t>(&statistics), &count) == KERN_SUCCESS)
    {
        const auto pages = statistics.compressor_page_count;
        return ceilinged_multiply<uint64_t>(pages, page_size());
    }
#endif

    // Failed or no platform source adopted. Linux zswap/zram accounting is
    // configuration dependent, PSI carries the pressure signal there.
    return zero;
}

static uint8_t* page_start(const uint8_t* byte, size_t page) NOEXCEPT
{
    const auto address = std::bit_cast<uintptr_t>(byte);
    return std::bit_cast<uint8_t*>(address - (address % page));
}

#if defined(HAVE_OPENBSD)
bool resident(const data_slab&) NOEXCEPT
{
    return true;
}
#else
bool resident(const data_slab& region) NOEXCEPT
{
    const auto page = page_size();
    if (region.empty() || is_zero(page))
        return true;

    const auto in_core = [page](const uint8_t* byte) NOEXCEPT
    {
#if defined(HAVE_LINUX)
        unsigned char state{};
#else
        char state{};
#endif
        return !is_zero(::mincore(page_start(byte, page), page, &state)) ||
            is_nonzero(state & 1);
    };

    return in_core(region.begin()) && in_core(std::prev(region.end()));
}
#endif

void prefetch(const std::span<const data_slab>& regions) NOEXCEPT
{
    const auto page = page_size();
    if (is_zero(page))
        return;

    for (const auto& region: regions)
    {
        if (region.empty())
            continue;

        const auto start = page_start(region.begin(), page);
        const auto extent = std::distance(start, region.end());
        const auto bytes = sign_cast<size_t>(extent);
#if defined(HAVE_LINUX)
        // Linux reads at most the device readahead window per advice.
        constexpr auto window = power2<size_t>(17u);
        for (size_t offset{}; offset < bytes; offset += window)
            ::madvise(std::next(start, offset), std::min(window,
                bytes - offset), MADV_WILLNEED);
#else
        ::madvise(start, bytes, MADV_WILLNEED);
#endif
    }
}

#endif // HAVE_WINDOWS

size_t cores() NOEXCEPT
{
    return std::max(std::thread::hardware_concurrency(), 1_u32);
}

#if defined(HAVE_WINDOWS)

// Volume root of the path, empty if not determinable.
static std::string volume_root(const std::filesystem::path& path) NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

    // The api requires a qualified path, and extension breaks the device path.
    std::wstring root(MAX_PATH, {});
    if (is_zero(::GetVolumePathNameW(system::qualified_path(path).c_str(),
        root.data(), MAX_PATH)))
        return {};

    const auto end = root.find(std::wstring::value_type{});
    if (end == std::wstring::npos)
        return {};

    root.resize(end);
    return system::to_utf8(root);

    BC_POP_WARNING()
}

// Volume device handle, requires no access rights (null desired access).
static HANDLE volume_handle(const std::string& root) NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    static const system::string_list trims{ "\\" };

    // Trailing separator is invalid in a device path.
    const auto volume = system::trim_right_copy(root, trims);
    if (volume.empty())
        return INVALID_HANDLE_VALUE;

    return ::CreateFileW(system::to_utf16("\\\\.\\" + volume).c_str(), 0,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);

    BC_POP_WARNING()
}

bool solid_state(const std::filesystem::path& path) NOEXCEPT
{
    const auto root = volume_root(path);
    if (root.empty() || ::GetDriveTypeW(system::to_utf16(root).c_str()) !=
        DRIVE_FIXED)
        return true;

    const auto handle = volume_handle(root);
    if (handle == INVALID_HANDLE_VALUE)
        return true;

    DWORD size{};
    DEVICE_SEEK_PENALTY_DESCRIPTOR penalty{};
    STORAGE_PROPERTY_QUERY query
    {
        StorageDeviceSeekPenaltyProperty, PropertyStandardQuery, {}
    };

    const auto result = ::DeviceIoControl(handle, IOCTL_STORAGE_QUERY_PROPERTY,
        &query, sizeof(query), &penalty, sizeof(penalty), &size, nullptr);

    ::CloseHandle(handle);
    return to_bool(result) ? !to_bool(penalty.IncursSeekPenalty) : true;
}

bool internal_storage(const std::filesystem::path& path) NOEXCEPT
{
    const auto root = volume_root(path);
    if (root.empty())
        return true;

    switch (::GetDriveTypeW(system::to_utf16(root).c_str()))
    {
        case DRIVE_REMOVABLE:
        case DRIVE_REMOTE:
        case DRIVE_CDROM:
            return false;
        case DRIVE_FIXED:
            break;
        default:
            return true;
    }

    const auto handle = volume_handle(root);
    if (handle == INVALID_HANDLE_VALUE)
        return true;

    DWORD size{};
    std_array<uint8_t, 512> buffer{};
    STORAGE_PROPERTY_QUERY query
    {
        StorageDeviceProperty, PropertyStandardQuery, {}
    };

    const auto result = ::DeviceIoControl(handle, IOCTL_STORAGE_QUERY_PROPERTY,
        &query, sizeof(query), buffer.data(), possible_narrow_cast<DWORD>(
            buffer.size()), &size, nullptr);

    ::CloseHandle(handle);
    if (!to_bool(result))
        return true;

    switch (pointer_cast<STORAGE_DEVICE_DESCRIPTOR>(buffer.data())->BusType)
    {
        case BusTypeUsb:
        case BusType1394:
        case BusTypeSd:
        case BusTypeMmc:
        case BusTypeiScsi:
        case BusTypeFibre:
            return false;
        default:
            return true;
    }
}

#elif defined(HAVE_LINUX)

// Block device sysfs directory for the path, empty if not determinable.
static std::filesystem::path device(
    const std::filesystem::path& path) NOEXCEPT
{
    struct ::stat status{};
    if (!is_zero(::stat(path.c_str(), &status)))
        return {};

    const auto node = std::filesystem::path{ "/sys/dev/block" } /
        (std::to_string(major(status.st_dev)) + ":" +
            std::to_string(minor(status.st_dev)));

    std::error_code ec{};
    const auto disk = std::filesystem::canonical(node, ec);
    if (ec)
        return {};

    // Partitions carry no queue, the parent disk holds device attributes.
    return std::filesystem::is_directory(disk / "queue", ec) ? disk :
        disk.parent_path();
}

// Single character sysfs flag, false if not determinable.
static bool flagged(const std::filesystem::path& file, bool& out) NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    std::ifstream stream{ file };
    char value{};
    if (!stream.good() || !stream.get(value))
        return false;
    BC_POP_WARNING()

    out = (value == '1');
    return true;
}

bool solid_state(const std::filesystem::path& path) NOEXCEPT
{
    const auto disk = device(path);
    if (disk.empty())
        return true;

    bool rotational{};
    return flagged(disk / "queue" / "rotational", rotational) ? !rotational :
        true;
}

bool internal_storage(const std::filesystem::path& path) NOEXCEPT
{
    constexpr auto nfs = 0x6969_u32;
    constexpr auto smb = 0x517b_u32;
    constexpr auto cifs = 0xff534d42_u32;
    constexpr auto smb2 = 0xfe534d42_u32;

    // Network mounts carry no block device, so are excluded by type.
    struct ::statfs stats{};
    if (is_zero(::statfs(path.c_str(), &stats)))
    {
        // The file system type varies in width and sign by platform.
        const auto type = possible_narrow_and_sign_cast<uint32_t>(stats.f_type);
        if (type == nfs || type == smb || type == cifs || type == smb2)
            return false;
    }

    const auto disk = system::from_path(device(path));
    if (disk.empty())
        return true;

    // The canonical device path carries the transport topology.
    return disk.find("/usb") == std::string::npos
        && disk.find("/mmc") == std::string::npos
        && disk.find("/firewire") == std::string::npos;
}

#else

bool solid_state(const std::filesystem::path&) NOEXCEPT
{
    return true;
}

bool internal_storage(const std::filesystem::path&) NOEXCEPT
{
    return true;
}

#endif // HAVE_WINDOWS

} // namespace database
} // namespace libbitcoin
