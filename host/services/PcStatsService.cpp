#include "PcStatsService.h"

#include <QDataStream>
#include <QLoggingCategory>

#include <chrono>
#include <limits>

Q_LOGGING_CATEGORY(lcStats, "stats")

using namespace std::chrono_literals;

namespace {

constexpr auto ReadInterval = 1s;
constexpr quint64 BytesPerMb = 1024 * 1024;

constexpr quint8 AllMetrics = 0x0F;

// Giá trị báo không đọc được, xem PC_STATS trong docs/protocol.md
constexpr quint8 UnknownU8 = std::numeric_limits<quint8>::max();
constexpr quint16 UnknownU16 = std::numeric_limits<quint16>::max();
constexpr quint32 UnknownU32 = std::numeric_limits<quint32>::max();
constexpr qint16 UnknownI16 = std::numeric_limits<qint16>::min();

} // namespace

PcStatsService::PcStatsService(Device *device, QObject *parent)
    : QObject(parent),
      m_device(device)
{
    m_timer.setInterval(ReadInterval);
    connect(&m_timer, &QTimer::timeout, this, &PcStatsService::readStats);
    connect(m_device, &Device::stateChanged, this, &PcStatsService::updateConnection);
}

void PcStatsService::start()
{
    readStats();
    m_timer.start();
}

void PcStatsService::setPaused(bool isPaused)
{
    if (m_isPaused == isPaused) return;

    m_isPaused = isPaused;
    qCInfo(lcStats) << (isPaused ? "Paused sending PC stats" : "Resumed sending PC stats");
    emit pausedChanged(isPaused);
}

void PcStatsService::readStats()
{
    PcStats stats;
    stats.cpuLoad = readCpuLoad();
    stats.memory = SystemStats::readMemoryUsage();
    logReadErrors(stats);
    emit statsChanged(stats);
    if (!m_isPaused) sendStats(stats);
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

void PcStatsService::updateConnection(Device::State state)
{
    if (state == Device::State::Connected) sendInfo();
}

void PcStatsService::sendInfo()
{
    const std::optional<SystemStats::MemoryUsage> memory = SystemStats::readMemoryUsage();
    const quint32 ramTotalMb = memory ? quint32(memory->totalBytes / BytesPerMb) : 0;

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << AllMetrics << quint8(ReadInterval.count());
    stream << quint32(0) << quint8(0);                  // Thời gian chạy, số nhân: box chưa hiện
    stream << ramTotalMb << quint32(0) << quint32(0);   // VRAM, tốc độ card mạng: chưa đọc
    stream << quint8(0) << quint8(0) << quint8(0) << quint8(0);   // Bốn tên để rỗng
    m_device->send(MessageType::PcInfo, payload);
}

void PcStatsService::sendStats(const PcStats &stats)
{
    const quint8 cpuLoad = stats.cpuLoad ? quint8(*stats.cpuLoad) : UnknownU8;
    const quint32 ramUsedMb = stats.memory ? quint32(stats.memory->usedBytes / BytesPerMb)
                                           : UnknownU32;

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << cpuLoad << UnknownI16 << UnknownU16;      // CPU: tải, nhiệt độ, xung nhịp
    stream << UnknownU8 << UnknownI16 << UnknownU16;    // GPU: tải, nhiệt độ, công suất
    stream << ramUsedMb << UnknownU32;                  // RAM, VRAM
    stream << UnknownU32 << UnknownU32;                 // Mạng: tải xuống, tải lên
    stream << UnknownU16 << UnknownU8;                  // Mạng: độ trễ, mất gói
    m_device->send(MessageType::PcStats, payload);
}
