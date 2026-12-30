#include "SystemStats.h"

#include <windows.h>

static quint64 toTicks(const FILETIME &time)
{
    return (quint64(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

std::optional<SystemStats::CpuTimes> SystemStats::readCpuTimes()
{
    FILETIME idle;
    FILETIME kernel;
    FILETIME user;
    if (!GetSystemTimes(&idle, &kernel, &user)) return std::nullopt;

    // Thời gian kernel của Windows đã gồm cả thời gian rảnh
    return CpuTimes{toTicks(idle), toTicks(kernel) + toTicks(user)};
}

std::optional<SystemStats::MemoryUsage> SystemStats::readMemoryUsage()
{
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (!GlobalMemoryStatusEx(&status)) return std::nullopt;

    return MemoryUsage{status.ullTotalPhys - status.ullAvailPhys, status.ullTotalPhys};
}
