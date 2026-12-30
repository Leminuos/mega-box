#include "PcStatsService.h"

#include <QLoggingCategory>

#include <chrono>

Q_LOGGING_CATEGORY(lcStats, "stats")

using namespace std::chrono_literals;

namespace {

constexpr auto ReadInterval = 1s;

} // namespace

PcStatsService::PcStatsService(QObject *parent) : QObject(parent)
{
    m_timer.setInterval(ReadInterval);
    connect(&m_timer, &QTimer::timeout, this, &PcStatsService::readStats);
}

void PcStatsService::start()
{
    readStats();
    m_timer.start();
}

void PcStatsService::readStats()
{
    PcStats stats;
    stats.cpuLoad = readCpuLoad();
    stats.memory = SystemStats::readMemoryUsage();
    logReadErrors(stats);
    emit statsChanged(stats);
}

std::optional<int> PcStatsService::readCpuLoad()
{
    const std::optional<SystemStats::CpuTimes> last = m_lastCpuTimes;
    m_lastCpuTimes = SystemStats::readCpuTimes();
    if (!last || !m_lastCpuTimes) return std::nullopt;
    if (m_lastCpuTimes->total <= last->total) return std::nullopt;

    const double total = double(m_lastCpuTimes->total - last->total);
    const double idle = double(m_lastCpuTimes->idle) - double(last->idle);
    return qBound(0, qRound(100.0 * (total - idle) / total), 100);
}

void PcStatsService::logReadErrors(const PcStats &stats)
{
    const bool hasError = !m_lastCpuTimes || !stats.memory;
    if (hasError == m_hasReadError) return;

    m_hasReadError = hasError;
    if (hasError) qCWarning(lcStats) << "Cannot read CPU or memory usage";
    else qCInfo(lcStats) << "CPU and memory usage available again";
}
