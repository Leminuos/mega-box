#include "MediaService.h"

#include <QDataStream>
#include <QLoggingCategory>

#include "../protocol/ProtocolString.h"

Q_LOGGING_CATEGORY(lcMediaService, "media")

namespace {

constexpr int MaxTextBytes = 96;

// Các bit của trường switches trong MEDIA, xem docs/protocol.md
constexpr quint8 CanSkipPreviousSwitch = 1 << 1;
constexpr quint8 CanSkipNextSwitch = 1 << 2;

// Giá trị của trường command trong MEDIA_COMMAND
constexpr quint8 PlayCommand = 1;
constexpr quint8 PauseCommand = 2;
constexpr quint8 SkipNextCommand = 3;
constexpr quint8 SkipPreviousCommand = 4;

quint8 toProtocolState(NowPlaying::State state)
{
    switch (state) {
    case NowPlaying::State::Playing: return 1;
    case NowPlaying::State::Paused:  return 2;
    default:                         return 0;
    }
}

} // namespace

MediaService::MediaService(Device *device, QObject *parent) : QObject(parent), m_device(device)
{
    connect(m_device, &Device::stateChanged, this, &MediaService::updateConnection);
    connect(m_device, &Device::mediaCommandReceived, this, &MediaService::runCommand);
    connect(&m_monitor, &MediaMonitor::changed, this, &MediaService::sendNowPlaying);
}

void MediaService::updateConnection(Device::State state)
{
    if (state == Device::State::Connected) m_monitor.start();
    else m_monitor.stop();
}

void MediaService::sendNowPlaying(const NowPlaying &nowPlaying)
{
    quint8 switches = 0;
    if (nowPlaying.canSkipPrevious) switches |= CanSkipPreviousSwitch;
    if (nowPlaying.canSkipNext) switches |= CanSkipNextSwitch;

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << toProtocolState(nowPlaying.state) << switches;
    stream << quint8(0);                  // Kiểu lặp: chưa đọc, báo không lặp
    stream << quint32(0) << quint32(0);   // Vị trí và độ dài: chưa đọc, báo không biết
    stream << quint32(0);                 // Ảnh bìa: chưa có
    payload += toProtocolString(nowPlaying.title, MaxTextBytes);
    payload += toProtocolString(nowPlaying.artist, MaxTextBytes);
    payload += toProtocolString(nowPlaying.album, MaxTextBytes);
    m_device->send(MessageType::Media, payload);

    if (nowPlaying.state == NowPlaying::State::None) {
        qCInfo(lcMediaService) << "Nothing is playing";
        return;
    }
    const bool isPlaying = nowPlaying.state == NowPlaying::State::Playing;
    qCInfo(lcMediaService) << (isPlaying ? "Playing" : "Paused") << nowPlaying.title;
}

void MediaService::runCommand(quint8 command)
{
    switch (command) {
    case PlayCommand:
        m_monitor.run(MediaMonitor::Command::Play);
        break;
    case PauseCommand:
        m_monitor.run(MediaMonitor::Command::Pause);
        break;
    case SkipNextCommand:
        m_monitor.run(MediaMonitor::Command::SkipNext);
        break;
    case SkipPreviousCommand:
        m_monitor.run(MediaMonitor::Command::SkipPrevious);
        break;
    default:
        qCWarning(lcMediaService) << "Unsupported media command" << command;
        break;
    }
}
