#include "SystemStats.h"

#include <winsock2.h>
#include <ws2ipdef.h>
#include <iphlpapi.h>
#include <netioapi.h>

#include <QUuid>

#include <algorithm>
#include <limits>

static quint64 toTicks(const FILETIME &time)
{
    return (quint64(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

// Windows báo giá trị lớn nhất khi không biết tốc độ
static quint32 toMbps(ULONG64 bitsPerSecond)
{
    const quint64 mbps = bitsPerSecond / 1'000'000;
    return mbps <= std::numeric_limits<quint32>::max() ? quint32(mbps) : 0;
}

static bool isDefaultRoute(const MIB_IPFORWARD_ROW2 &route)
{
    return route.DestinationPrefix.PrefixLength == 0 && !route.Loopback;
}

static quint64 routeMetric(const MIB_IPFORWARD_ROW2 &route)
{
    MIB_IPINTERFACE_ROW address{};
    address.Family = route.DestinationPrefix.Prefix.si_family;
    address.InterfaceLuid = route.InterfaceLuid;
    if (GetIpInterfaceEntry(&address) != NO_ERROR) return std::numeric_limits<quint64>::max();
    return quint64(route.Metric) + address.Metric;
}

// Windows ưu tiên tuyến có metric nhỏ nhất. VPN và máy ảo chỉ được chọn khi không có card thật
static std::optional<MIB_IF_ROW2> findInternetAdapter()
{
    PMIB_IPFORWARD_TABLE2 routes = nullptr;
    if (GetIpForwardTable2(AF_UNSPEC, &routes) != NO_ERROR) return std::nullopt;

    std::optional<MIB_IF_ROW2> best;
    bool isBestHardware = false;
    quint64 bestMetric = 0;
    for (ULONG i = 0; i < routes->NumEntries; ++i) {
        const MIB_IPFORWARD_ROW2 &route = routes->Table[i];
        if (!isDefaultRoute(route)) continue;

        MIB_IF_ROW2 adapter{};
        adapter.InterfaceLuid = route.InterfaceLuid;
        if (GetIfEntry2(&adapter) != NO_ERROR) continue;
        if (adapter.OperStatus != IfOperStatusUp) continue;

        const bool isHardware = adapter.InterfaceAndOperStatusFlags.HardwareInterface;
        const quint64 metric = routeMetric(route);
        const bool isBetter = !best
                           || (isHardware && !isBestHardware)
                           || (isHardware == isBestHardware && metric < bestMetric);
        if (!isBetter) continue;

        best = adapter;
        isBestHardware = isHardware;
        bestMetric = metric;
    }
    FreeMibTable(routes);
    return best;
}

static std::optional<MIB_IF_ROW2> findAdapter(const QString &id)
{
    const GUID guid = QUuid::fromString(id);
    MIB_IF_ROW2 adapter{};
    if (ConvertInterfaceGuidToLuid(&guid, &adapter.InterfaceLuid) != NO_ERROR) return std::nullopt;
    if (GetIfEntry2(&adapter) != NO_ERROR) return std::nullopt;
    if (adapter.OperStatus != IfOperStatusUp) return std::nullopt;
    return adapter;
}

static SystemStats::NetworkAdapter toNetworkAdapter(const MIB_IF_ROW2 &row)
{
    SystemStats::NetworkAdapter adapter;
    adapter.id = QUuid(row.InterfaceGuid).toString();
    adapter.name = QString::fromWCharArray(row.Alias);
    adapter.linkMbps = row.OperStatus == IfOperStatusUp ? toMbps(row.ReceiveLinkSpeed) : 0;
    adapter.receivedBytes = row.InOctets;
    adapter.sentBytes = row.OutOctets;
    return adapter;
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

QList<SystemStats::DiskUsage> SystemStats::readDisks()
{
    QList<DiskUsage> disks;
    const DWORD drives = GetLogicalDrives();
    for (int i = 0; i < 26; ++i) {
        if (!(drives & (1u << i))) continue;

        const wchar_t letter = wchar_t(L'A' + i);
        const wchar_t root[] = {letter, L':', L'\\', L'\0'};
        if (GetDriveTypeW(root) != DRIVE_FIXED) continue;

        ULARGE_INTEGER total{};
        ULARGE_INTEGER free{};
        if (!GetDiskFreeSpaceExW(root, nullptr, &total, &free)) continue;
        disks.append({QString(QChar(letter)), total.QuadPart - free.QuadPart, total.QuadPart});
    }
    return disks;
}

quint32 SystemStats::readUptime()
{
    return quint32(GetTickCount64() / 1000);
}

std::optional<SystemStats::NetworkAdapter> SystemStats::readNetworkAdapter(const QString &id)
{
    const std::optional<MIB_IF_ROW2> row = id.isEmpty() ? findInternetAdapter() : findAdapter(id);
    if (!row) return std::nullopt;
    return toNetworkAdapter(*row);
}

QList<SystemStats::NetworkAdapter> SystemStats::readNetworkAdapters()
{
    PMIB_IF_TABLE2 table = nullptr;
    if (GetIfTable2(&table) != NO_ERROR) return {};

    QList<NetworkAdapter> adapters;
    for (ULONG i = 0; i < table->NumEntries; ++i) {
        const MIB_IF_ROW2 &row = table->Table[i];
        // Windows chèn thêm các lớp lọc của phần mềm, mỗi lớp là một dòng giống card thật
        const auto &flags = row.InterfaceAndOperStatusFlags;
        if (flags.HardwareInterface && !flags.FilterInterface)
            adapters.append(toNetworkAdapter(row));
    }
    FreeMibTable(table);
    std::sort(adapters.begin(), adapters.end(), [](const auto &a, const auto &b) {
        return a.name.localeAwareCompare(b.name) < 0;
    });
    return adapters;
}
