#include "SystemStats.h"

#include <windows.h>
#include <pdh.h>

#include <QRegularExpression>

#include <vector>

namespace {

class CpuClock
{
public:
    CpuClock()
    {
        if (PdhOpenQueryW(nullptr, 0, &m_query) != ERROR_SUCCESS) return;

        const PDH_STATUS status = PdhAddEnglishCounterW(
            m_query,
            L"\\Processor Information(_Total)\\Actual Frequency",
            0,
            &m_counter
        );
        m_isReady = status == ERROR_SUCCESS;
    }

    std::optional<int> readMhz() const
    {
        if (!m_isReady || PdhCollectQueryData(m_query) != ERROR_SUCCESS) return std::nullopt;

        PDH_FMT_COUNTERVALUE value{};
        const PDH_STATUS status = PdhGetFormattedCounterValue(
            m_counter,
            PDH_FMT_LONG,
            nullptr,
            &value
        );
        if (status != ERROR_SUCCESS || value.longValue <= 0) return std::nullopt;
        return int(value.longValue);
    }

private:
    PDH_HQUERY m_query = nullptr;
    PDH_HCOUNTER m_counter = nullptr;
    bool m_isReady = false;
};

} // namespace

// Ví dụ "11th Gen Intel(R) Core(TM) i5-11400H @ 2.70GHz" còn "Core i5-11400H"
static QString shortenCpuName(QString name)
{
    static const QRegularExpression noise(
        R"(\((R|TM)\)|^\d+th Gen |\bIntel\b|\bAMD\b|\bCPU\b|\b\d+-Core\b|\bProcessor\b|@.*$)",
        QRegularExpression::CaseInsensitiveOption
    );
    return name.remove(noise).simplified();
}

static QString readCpuName()
{
    wchar_t name[128] = {};
    DWORD size = sizeof(name);
    const LSTATUS status = RegGetValueW(
        HKEY_LOCAL_MACHINE,
        L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
        L"ProcessorNameString",
        RRF_RT_REG_SZ,
        nullptr,
        name,
        &size
    );
    return status == ERROR_SUCCESS ? shortenCpuName(QString::fromWCharArray(name)) : QString();
}

static int countCpuCores()
{
    DWORD size = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &size);
    std::vector<BYTE> buffer(size);
    const auto first = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *>(buffer.data());
    if (!GetLogicalProcessorInformationEx(RelationProcessorCore, first, &size)) return 0;

    int count = 0;
    for (DWORD offset = 0; offset < size; ++count) {
        const auto core = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *>(
            buffer.data() + offset
        );
        offset += core->Size;
    }
    return count;
}

SystemStats::CpuInfo SystemStats::readCpuInfo()
{
    return CpuInfo{readCpuName(), countCpuCores()};
}

std::optional<int> SystemStats::readCpuClock()
{
    static const CpuClock clock;
    return clock.readMhz();
}
