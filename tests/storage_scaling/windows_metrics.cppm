// Module purpose: This module isolates Windows process and host memory measurements from the benchmark's ordinary
// translation unit. Its Win32 boundary keeps platform-specific headers out of C++ importers while reporting bounded
// numeric metadata needed to interpret baseline measurements.
module;

#define NOMINMAX
#include <windows.h>
#include <psapi.h>

export module recode.tests.storage_scaling.windows_metrics;

import std;

export namespace recode::tests::storage_scaling::windows_metrics {

/// Carries current and peak resident working-set measurements for the calling benchmark process.
struct ProcessWorkingSet final {
    /// Current resident process working set in bytes at the sampling boundary.
    std::uint64_t current_bytes{};
    /// Largest resident process working set in bytes since the benchmark process started.
    std::uint64_t peak_bytes{};
};

/// Carries host CPU-count and physical-memory metadata used to qualify benchmark measurements.
struct HostMemory final {
    /// Number of logical processors reported by `GetSystemInfo`.
    std::uint32_t processor_count{};
    /// Installed physical memory in bytes reported by `GlobalMemoryStatusEx`.
    std::uint64_t physical_memory_bytes{};
};

/// Samples the calling process's current and peak resident working set through PSAPI.
/// @return Process working-set sizes in bytes, or an error containing the Windows failure code.
[[nodiscard]] std::expected<ProcessWorkingSet, std::string> current_process_working_set() {
    PROCESS_MEMORY_COUNTERS counters{};
    counters.cb = sizeof(counters);
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)) == 0)
        return std::unexpected("GetProcessMemoryInfo failed with Windows error " + std::to_string(GetLastError()));
    return ProcessWorkingSet{static_cast<std::uint64_t>(counters.WorkingSetSize),
                             static_cast<std::uint64_t>(counters.PeakWorkingSetSize)};
}

/// Reads logical-processor count and installed physical-memory capacity from the Windows host.
/// @return Bounded host metadata, or an error containing the Windows failure code.
[[nodiscard]] std::expected<HostMemory, std::string> host_memory() {
    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory) == 0)
        return std::unexpected("GlobalMemoryStatusEx failed with Windows error " + std::to_string(GetLastError()));
    return HostMemory{system.dwNumberOfProcessors, static_cast<std::uint64_t>(memory.ullTotalPhys)};
}

/// Reads filesystem-allocated file bytes so small immutable files include their cluster-rounding cost in size comparisons.
/// @param path Existing regular file whose physical allocation should be measured.
/// @return Windows file-allocation size in bytes, or an error containing the failed Win32 operation and code.
[[nodiscard]] std::expected<std::uint64_t, std::string> allocated_file_bytes(const std::filesystem::path& path) {
    const auto file = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return std::unexpected("CreateFileW failed while measuring pack allocation with Windows error " +
                               std::to_string(GetLastError()));
    FILE_STANDARD_INFO information{};
    const auto queried = GetFileInformationByHandleEx(file, FileStandardInfo, &information, sizeof(information));
    const auto query_error = queried == 0 ? GetLastError() : ERROR_SUCCESS;
    const auto closed = CloseHandle(file);
    if (queried == 0)
        return std::unexpected("GetFileInformationByHandleEx failed while measuring pack allocation with Windows error " +
                               std::to_string(query_error));
    if (closed == 0)
        return std::unexpected("CloseHandle failed after measuring pack allocation with Windows error " +
                               std::to_string(GetLastError()));
    if (information.AllocationSize.QuadPart < 0)
        return std::unexpected("Windows returned a negative file allocation size");
    return static_cast<std::uint64_t>(information.AllocationSize.QuadPart);
}

} // namespace recode::tests::storage_scaling::windows_metrics
