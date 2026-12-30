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
constexpr int MaxNameBytes = 64;

// Giá trị báo không đọc được, xem PC_STATS trong docs/protocol.md
constexpr quint8 UnknownU8 = std::numeric_limits<quint8>::max();
constexpr quint16 UnknownU16 = std::numeric_limits<quint16>::max();
constexpr quint32 UnknownU32 = std::numeric_limits<quint32>::max();
constexpr qint16 UnknownI16 = std::numeric_limits<qint16>::min();

QByteArray toProtocolString(QString text)
{
    while (text.toUtf8().size() > MaxNameBytes) text.chop(1);
    QByteArray bytes = text.toUtf8();
    return bytes.prepend(char(bytes.size()));
}

quint32 toProtocolSpeed(quint64 bytesPerSecond)
{
    return quint32(qMin<quint64>(bytesPerSecond, UnknownU32 - 1));
}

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
    stats.cpuClock = SystemStats::readCpuClock();
    stats.memory = SystemStats::readMemoryUsage();
    stats.gpu = SystemStats::readGpuUsage();
    stats.network = readNetworkSpeed();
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

std::optional<NetworkSpeed> PcStatsService::readNetworkSpeed()
{
    const std::optional<SystemStats::NetworkCounters> last = m_lastNetworkCounters;
    const qint64 elapsedMs = m_sinceNetworkRead.isValid() ? m_sinceNetworkRead.elapsed() : 0;
    m_lastNetworkCounters = SystemStats::readNetworkCounters();
    m_sinceNetworkRead.start();
    if (!last || !m_lastNetworkCounters || elapsedMs <= 0) return std::nullopt;

    const SystemStats::NetworkCounters &now = *m_lastNetworkCounters;
    const bool isComparable = now.adapterId == last->adapterId
                           && now.receivedBytes >= last->receivedBytes
                           && now.sentBytes >= last->sentBytes;
    if (!isComparable) return std::nullopt;

    NetworkSpeed speed;
    speed.down = (now.receivedBytes - last->receivedBytes) * 1000 / quint64(elapsedMs);
    speed.up = (now.sentBytes - last->sentBytes) * 1000 / quint64(elapsedMs);
    return speed;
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

    const SystemStats::CpuInfo cpu = SystemStats::readCpuInfo();
    const quint8 cpuCores = quint8(qMin(cpu.cores, 255));

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << AllMetrics << quint8(ReadInterval.count());
    stream << quint32(0) << cpuCores;                   // Thời gian chạy: box chưa hiện
    stream << ramTotalMb << quint32(0) << quint32(0);   // VRAM, tốc độ card mạng: chưa đọc
    payload += toProtocolString({});         // Tên PC, GPU và card mạng: box chưa hiện
    payload += toProtocolString(cpu.name);
    payload += toProtocolString({});
    payload += toProtocolString({});
    m_device->send(MessageType::PcInfo, payload);
}

void PcStatsService::sendStats(const PcStats &stats)
{
    const quint8 cpuLoad = stats.cpuLoad ? quint8(*stats.cpuLoad) : UnknownU8;
    const quint16 cpuClock = stats.cpuClock ? quint16(*stats.cpuClock) : UnknownU16;
    const quint32 ramUsedMb = stats.memory ? quint32(stats.memory->usedBytes / BytesPerMb)
                                           : UnknownU32;
    const quint8 gpuLoad = stats.gpu ? quint8(stats.gpu->load) : UnknownU8;
    const bool hasGpuTemperature = stats.gpu && stats.gpu->temperature;
    const qint16 gpuTemperature = hasGpuTemperature ? qint16(*stats.gpu->temperature) : UnknownI16;
    const quint32 speedDown = stats.network ? toProtocolSpeed(stats.network->down) : UnknownU32;
    const quint32 speedUp = stats.network ? toProtocolSpeed(stats.network->up) : UnknownU32;

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << cpuLoad << UnknownI16 << cpuClock;        // CPU: tải, nhiệt độ, xung nhịp
    stream << gpuLoad << gpuTemperature << UnknownU16;  // GPU: tải, nhiệt độ, công suất
    stream << ramUsedMb << UnknownU32;                  // RAM, VRAM
    stream << speedDown << speedUp;                     // Mạng: tải xuống, tải lên
    stream << UnknownU16 << UnknownU8;                  // Mạng: độ trễ, mất gói
    m_device->send(MessageType::PcStats, payload);
}
