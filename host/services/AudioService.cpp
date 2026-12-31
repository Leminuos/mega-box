#include "AudioService.h"

#include <QDataStream>
#include <QLoggingCategory>

#include <chrono>

#include "../protocol/ProtocolString.h"

Q_LOGGING_CATEGORY(lcAudio, "audio")

using namespace std::chrono_literals;

namespace {

constexpr auto CheckInterval = 250ms;
constexpr quint8 MasterChannel = 0;
constexpr int MaxNameBytes = 32;

} // namespace

AudioService::AudioService(Device *device, QObject *parent) : QObject(parent), m_device(device)
{
    m_checkTimer.setInterval(CheckInterval);
    connect(&m_checkTimer, &QTimer::timeout, this, &AudioService::checkVolume);
    connect(m_device, &Device::stateChanged, this, &AudioService::updateConnection);
    connect(m_device, &Device::volumeRequested, this, &AudioService::setVolume);
}

void AudioService::updateConnection(Device::State state)
{
    if (state != Device::State::Connected) {
        m_checkTimer.stop();
        return;
    }
    m_volume = SystemVolume::read();
    if (m_volume) qCInfo(lcAudio) << "PC volume" << m_volume->percent << "muted" << m_volume->isMuted;
    else qCWarning(lcAudio) << "PC has no speaker";
    sendVolume();
    m_checkTimer.start();
}

void AudioService::checkVolume()
{
    const std::optional<SystemVolume::Volume> volume = SystemVolume::read();
    if (volume == m_volume) return;

    m_volume = volume;
    sendVolume();
}

void AudioService::setVolume(quint8 channelId, int percent, bool isMuted)
{
    if (channelId != MasterChannel) {
        qCWarning(lcAudio) << "Unknown audio channel" << channelId;
        return;
    }
    if (!SystemVolume::set({percent, isMuted})) qCWarning(lcAudio) << "Cannot change PC volume";

    // Luôn trả lời, để box hiện lại đúng khi không đổi được
    m_volume = SystemVolume::read();
    sendVolume();
}

void AudioService::sendVolume()
{
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << quint8(0);   // Mic: chưa đọc, báo không có
    stream << quint8(m_volume ? 1 : 0);
    if (m_volume) {
        stream << MasterChannel << quint8(m_volume->percent) << quint8(m_volume->isMuted);
        payload += toProtocolString("Tổng", MaxNameBytes);
    }
    m_device->send(MessageType::Audio, payload);
}
