#include "PcStatsService.h"

#include <QDataStream>
#include <QLoggingCategory>

#include <chrono>
#include <limits>

Q_LOGGING_CATEGORY(lcStats, "stats")

using namespace std::chrono_literals;

namespace {

constexpr auto DisksInterval = 60s;
constexpr quint64 BytesPerMb = 1024 * 1024;

// Các bit của trường metrics trong PC_INFO
constexpr quint8 CpuMetric = 1 << 0;
constexpr quint8 GpuMetric = 1 << 1;
constexpr quint8 MemoryMetric = 1 << 2;
constexpr quint8 NetworkMetric = 1 << 3;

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
      m_device(device),
      m_settings(PcStatsSettings::load())
{
    m_timer.setInterval(std::chrono::seconds(m_settings.intervalSeconds));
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

const PcStatsSettings &PcStatsService::settings() const
{
    return m_settings;
}

void PcStatsService::setSettings(const PcStatsSettings &settings)
{
    const bool isIntervalChanged = settings.intervalSeconds != m_settings.intervalSeconds;
    m_settings = settings;
    m_settings.save();
    if (isIntervalChanged) m_timer.setInterval(std::chrono::seconds(settings.intervalSeconds));
    updateConnection(m_device->state());
}

void PcStatsService::readStats()
{
    PcStats stats;
    stats.cpuLoad = readCpuLoad();
    if (m_settings.isCpuOn) stats.cpuClock = SystemStats::readCpuClock();
    if (m_settings.isMemoryOn) stats.memory = SystemStats::readMemoryUsage();
    if (m_settings.isGpuOn) stats.gpu = SystemStats::readGpuUsage();
    stats.network = readNetworkSpeed();
    updatePing();
    stats.ping = m_ping.latency();
    stats.packetLoss = m_ping.loss();
    logReadErrors(stats);
    emit statsChanged(stats);
    if (m_isPaused) return;

    if (m_device->state() == Device::State::Connected) {
        if (createInfo(0) != m_sentInfo) sendInfo();
        if (m_sinceDisksSent.durationElapsed() >= DisksInterval) sendDisks();
    }
    sendStats(stats);
}

quint8 PcStatsService::enabledMetrics() const
{
    quint8 metrics = 0;
    if (m_settings.isCpuOn) metrics |= CpuMetric;
    if (m_settings.isGpuOn) metrics |= GpuMetric;
    if (m_settings.isMemoryOn) metrics |= MemoryMetric;
    if (m_settings.isNetworkOn) metrics |= NetworkMetric;
    return metrics;
}

std::optional<int> PcStatsService::readCpuLoad()
{
    if (!m_settings.isCpuOn) {
        m_lastCpuTimes.reset();
        return std::nullopt;
    }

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
    if (!m_settings.isNetworkOn) {
        m_lastNetworkAdapter.reset();
        return std::nullopt;
    }

    const std::optional<SystemStats::NetworkAdapter> last = m_lastNetworkAdapter;
    const qint64 elapsedMs = m_sinceNetworkRead.isValid() ? m_sinceNetworkRead.elapsed() : 0;
    m_lastNetworkAdapter = SystemStats::readNetworkAdapter(m_settings.adapterId);
    m_sinceNetworkRead.start();
    if (!last || !m_lastNetworkAdapter || elapsedMs <= 0) return std::nullopt;

    const SystemStats::NetworkAdapter &now = *m_lastNetworkAdapter;
    const bool isComparable = now.id == last->id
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
    const bool hasCpuError = m_settings.isCpuOn && !m_lastCpuTimes;
    const bool hasMemoryError = m_settings.isMemoryOn && !stats.memory;
    const bool hasError = hasCpuError || hasMemoryError;
    if (hasError == m_hasReadError) return;

    m_hasReadError = hasError;
    if (hasError) qCWarning(lcStats) << "Cannot read CPU or memory usage";
    else qCInfo(lcStats) << "CPU and memory usage available again";
}

void PcStatsService::updateConnection(Device::State state)
{
    if (state != Device::State::Connected) return;

    sendInfo();
    sendDisks();
}

void PcStatsService::updatePing()
{
    const bool isSending = m_device->state() == Device::State::Connected && !m_isPaused;
    if (isSending && m_lastNetworkAdapter) m_ping.update();
    else m_ping.reset();
}

QByteArray PcStatsService::createInfo(quint32 uptime) const
{
    static const SystemStats::CpuInfo cpu = SystemStats::readCpuInfo();
    static const SystemStats::GpuInfo gpu = SystemStats::readGpuInfo();
    const std::optional<SystemStats::MemoryUsage> memory = SystemStats::readMemoryUsage();
    const quint32 ramTotalMb = memory ? quint32(memory->totalBytes / BytesPerMb) : 0;

    // Tắt GPU thì báo không có VRAM để box ẩn cả dòng VRAM ở trang Bộ nhớ
    const quint32 vramTotalMb = m_settings.isGpuOn ? quint32(gpu.vramBytes / BytesPerMb) : 0;
    const SystemStats::NetworkAdapter network =
        m_lastNetworkAdapter.value_or(SystemStats::NetworkAdapter());
    const quint8 cpuCores = quint8(qMin(cpu.cores, 255));

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << enabledMetrics() << quint8(m_settings.intervalSeconds);
    stream << uptime << cpuCores;
    stream << ramTotalMb << vramTotalMb << network.linkMbps;
    payload += toProtocolString({});         // Tên PC: box chưa hiện
    payload += toProtocolString(cpu.name);
    payload += toProtocolString(gpu.name);
    payload += toProtocolString(network.name);
    return payload;
}

void PcStatsService::sendInfo()
{
    m_sentInfo = createInfo(0);
    m_device->send(MessageType::PcInfo, createInfo(SystemStats::readUptime()));
}

void PcStatsService::sendDisks()
{
    QList<SystemStats::DiskUsage> disks = SystemStats::readDisks();
    QStringList names;
    for (const SystemStats::DiskUsage &disk : disks)
        names.append(disk.name);
    const QStringList selected = m_settings.selectDisks(names);
    disks.removeIf([&selected](const SystemStats::DiskUsage &disk) {
        return !selected.contains(disk.name);
    });

    QByteArray payload;
    payload += char(disks.size());
    for (const SystemStats::DiskUsage &disk : std::as_const(disks)) {
        QDataStream stream(&payload, QIODevice::Append);
        stream.setByteOrder(QDataStream::LittleEndian);
        stream << quint32(disk.usedBytes / BytesPerMb) << quint32(disk.totalBytes / BytesPerMb);
        payload += toProtocolString(disk.name);
    }
    m_sinceDisksSent.start();
    m_device->send(MessageType::PcDisks, payload);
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
    const bool hasGpuPower = stats.gpu && stats.gpu->powerWatts;
    const quint16 gpuPower = hasGpuPower ? quint16(*stats.gpu->powerWatts) : UnknownU16;
    const quint32 vramUsedMb = stats.gpu ? quint32(stats.gpu->usedVramBytes / BytesPerMb)
                                         : UnknownU32;
    const quint32 speedDown = stats.network ? toProtocolSpeed(stats.network->down) : UnknownU32;
    const quint32 speedUp = stats.network ? toProtocolSpeed(stats.network->up) : UnknownU32;

    const quint16 ping = stats.ping ? quint16(*stats.ping) : UnknownU16;
    const quint8 packetLoss = stats.packetLoss ? quint8(*stats.packetLoss) : UnknownU8;

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << cpuLoad << UnknownI16 << cpuClock;        // CPU: tải, nhiệt độ, xung nhịp
    stream << gpuLoad << gpuTemperature << gpuPower;    // GPU: tải, nhiệt độ, công suất
    stream << ramUsedMb << vramUsedMb;                  // RAM, VRAM
    stream << speedDown << speedUp;                     // Mạng: tải xuống, tải lên
    stream << ping << packetLoss;                       // Mạng: độ trễ, mất gói
    m_device->send(MessageType::PcStats, payload);
}
