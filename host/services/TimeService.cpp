#include "TimeService.h"

#include <QDataStream>
#include <QDateTime>
#include <QLoggingCategory>

#include <chrono>

Q_LOGGING_CATEGORY(lcTime, "time")

using namespace std::chrono_literals;

namespace {

constexpr auto CheckInterval = 1s;
constexpr qint64 ResendIntervalMs = 10 * 60 * 1000;
constexpr qint64 MaxDriftMs = 1000;

int currentOffsetMin()
{
    return QDateTime::currentDateTime().offsetFromUtc() / 60;
}

} // namespace

TimeService::TimeService(Device *device, QObject *parent) : QObject(parent), m_device(device)
{
    m_checkTimer.setInterval(CheckInterval);
    connect(&m_checkTimer, &QTimer::timeout, this, &TimeService::checkClock);
    connect(m_device, &Device::stateChanged, this, &TimeService::updateConnection);
}

void TimeService::updateConnection(Device::State state)
{
    if (state != Device::State::Connected) {
        m_checkTimer.stop();
        return;
    }
    sendTime();
    m_checkTimer.start();
}

void TimeService::checkClock()
{
    const qint64 elapsedMs = m_sinceSent.elapsed();
    const qint64 driftMs = QDateTime::currentMSecsSinceEpoch() - (m_sentUtcMs + elapsedMs);

    const bool needsResend = elapsedMs >= ResendIntervalMs
                          || qAbs(driftMs) > MaxDriftMs
                          || currentOffsetMin() != m_sentOffsetMin;
    if (needsResend) sendTime();
}

void TimeService::sendTime()
{
    m_sentUtcMs = QDateTime::currentMSecsSinceEpoch();
    m_sentOffsetMin = currentOffsetMin();
    m_sinceSent.start();

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << quint32(m_sentUtcMs / 1000) << qint16(m_sentOffsetMin);
    m_device->send(MessageType::Time, payload);
    qCInfo(lcTime) << "Sent PC time, UTC offset" << m_sentOffsetMin << "min";
}
