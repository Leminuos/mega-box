#include "TransferService.h"

#include <QDataStream>
#include <QLoggingCategory>

#include <algorithm>
#include <chrono>

#include "../device/Device.h"

Q_LOGGING_CATEGORY(lcTransfer, "transfer")

using namespace std::chrono_literals;

namespace {

constexpr auto ReplyTimeout = 5s;
constexpr int MaxRetries = 3;
constexpr int MaxPartSize = 1020;
constexpr quint32 FirstObjectId = 256;

quint32 crc32(const QByteArray &data)
{
    quint32 crc = 0xFFFFFFFF;
    for (const char byte : data) {
        crc ^= quint8(byte);
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (crc & 1 ? 0xEDB88320 : 0);
    }
    return ~crc;
}

} // namespace

TransferService::TransferService(Device *device, QObject *parent)
    : QObject(parent), m_device(device)
{
    m_replyTimer.setSingleShot(true);
    m_replyTimer.setInterval(ReplyTimeout);
    connect(&m_replyTimer, &QTimer::timeout, this, &TransferService::retry);
    connect(m_device, &Device::stateChanged, this, &TransferService::updateConnection);
    connect(m_device, &Device::transferStatusReceived, this, &TransferService::handleStatus);
}

quint32 TransferService::objectId(const QByteArray &data)
{
    const quint32 crc = crc32(data);
    return crc < FirstObjectId ? crc + FirstObjectId : crc;
}

void TransferService::sendObject(Kind kind, const QByteArray &data)
{
    const quint32 id = objectId(data);
    const auto isSame = [id](const Object &object) { return object.id == id; };
    if (std::any_of(m_queue.cbegin(), m_queue.cend(), isSame)) return;

    m_queue.enqueue({kind, id, data});
    if (m_queue.size() == 1) startNext();
}

void TransferService::updateConnection()
{
    if (m_device->state() == Device::State::Connected) return;
    m_queue.clear();
    m_replyTimer.stop();
}

void TransferService::handleStatus(const TransferStatus &status)
{
    if (m_queue.isEmpty() || status.objectId != m_queue.head().id) return;

    switch (status.state) {
    case TransferStatus::State::Receiving:
        if (status.nextOffset >= quint32(m_queue.head().data.size())) return;
        m_isStarted = true;
        m_retryCount = 0;
        m_offset = status.nextOffset;
        sendPart();
        break;
    case TransferStatus::State::Done:
        qCInfo(lcTransfer) << "Sent object" << Qt::hex << status.objectId;
        finishCurrent();
        break;
    case TransferStatus::State::Failed:
        qCWarning(lcTransfer) << "Box refused object" << Qt::hex << status.objectId
                              << "error" << status.error;
        finishCurrent();
        break;
    }
}

void TransferService::startNext()
{
    m_isStarted = false;
    m_retryCount = 0;
    if (!m_queue.isEmpty()) sendBegin();
}

void TransferService::finishCurrent()
{
    m_replyTimer.stop();
    m_queue.dequeue();
    startNext();
}

void TransferService::sendBegin()
{
    const Object &object = m_queue.head();
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << quint8(object.kind) << object.id << quint32(object.data.size());
    m_device->send(MessageType::TransferBegin, payload);
    m_replyTimer.start();
}

void TransferService::sendPart()
{
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << m_offset;
    m_device->send(
        MessageType::TransferData,
        payload + m_queue.head().data.mid(m_offset, MaxPartSize)
    );
    m_replyTimer.start();
}

void TransferService::retry()
{
    if (m_retryCount == MaxRetries) {
        const quint32 id = m_queue.head().id;
        qCWarning(lcTransfer) << "Box did not reply, dropped object" << Qt::hex << id;
        QByteArray payload;
        QDataStream stream(&payload, QIODevice::WriteOnly);
        stream.setByteOrder(QDataStream::LittleEndian);
        stream << id;
        m_device->send(MessageType::TransferCancel, payload);
        finishCurrent();
        return;
    }

    ++m_retryCount;
    if (m_isStarted) sendPart();
    else sendBegin();
}
