#include "MediaService.h"

#include <QDataStream>
#include <QLoggingCategory>
#include <QPainter>

#include "../protocol/ProtocolString.h"
#include "TransferService.h"

Q_LOGGING_CATEGORY(lcMediaService, "media")

namespace {

constexpr int MaxTextBytes = 96;
constexpr int CoverSize = 116;

// Các bit của trường switches trong MEDIA, xem docs/protocol.md
constexpr quint8 ShuffleSwitch = 1 << 0;
constexpr quint8 CanSkipPreviousSwitch = 1 << 1;
constexpr quint8 CanSkipNextSwitch = 1 << 2;
constexpr quint8 CanSeekSwitch = 1 << 3;
constexpr quint8 CanShuffleSwitch = 1 << 4;
constexpr quint8 CanRepeatSwitch = 1 << 5;

// Giá trị của trường command trong MEDIA_COMMAND
constexpr quint8 PlayCommand = 1;
constexpr quint8 PauseCommand = 2;
constexpr quint8 SkipNextCommand = 3;
constexpr quint8 SkipPreviousCommand = 4;
constexpr quint8 SeekCommand = 5;
constexpr quint8 ShuffleCommand = 6;
constexpr quint8 RepeatCommand = 7;

quint8 toProtocolState(NowPlaying::State state)
{
    switch (state) {
    case NowPlaying::State::Playing: return 1;
    case NowPlaying::State::Paused:  return 2;
    default:                         return 0;
    }
}

// Cùng giá trị cho trường repeat của MEDIA và value của lệnh lặp lại
quint8 toProtocolRepeat(NowPlaying::Repeat repeat)
{
    switch (repeat) {
    case NowPlaying::Repeat::List: return 1;
    case NowPlaying::Repeat::Song: return 2;
    default:                       return 0;
    }
}

NowPlaying::Repeat fromProtocolRepeat(quint32 value)
{
    switch (value) {
    case 1:  return NowPlaying::Repeat::List;
    case 2:  return NowPlaying::Repeat::Song;
    default: return NowPlaying::Repeat::Off;
    }
}

quint8 encodeSwitches(const NowPlaying &nowPlaying)
{
    quint8 switches = 0;
    if (nowPlaying.isShuffled) switches |= ShuffleSwitch;
    if (nowPlaying.canSkipPrevious) switches |= CanSkipPreviousSwitch;
    if (nowPlaying.canSkipNext) switches |= CanSkipNextSwitch;
    if (nowPlaying.canSeek) switches |= CanSeekSwitch;
    if (nowPlaying.canShuffle) switches |= CanShuffleSwitch;
    if (nowPlaying.canRepeat) switches |= CanRepeatSwitch;
    return switches;
}

// Cắt phần giữa thành hình vuông, vì ảnh của video thường là hình ngang
QByteArray toCoverPixels(const QImage &cover)
{
    const QSize size(CoverSize, CoverSize);
    const QImage scaled =
        cover.scaled(size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    QImage square(size, QImage::Format_RGB16);
    square.fill(Qt::white);
    QPainter painter(&square);
    painter.drawImage(
        (CoverSize - scaled.width()) / 2,
        (CoverSize - scaled.height()) / 2,
        scaled
    );
    painter.end();

    QByteArray pixels;
    for (int y = 0; y < CoverSize; ++y) {
        const auto *row = reinterpret_cast<const char *>(square.constScanLine(y));
        pixels.append(row, CoverSize * qsizetype(sizeof(quint16)));
    }
    return pixels;
}

} // namespace

MediaService::MediaService(Device *device, TransferService *transfers, QObject *parent)
    : QObject(parent), m_device(device), m_transfers(transfers)
{
    connect(m_device, &Device::stateChanged, this, &MediaService::updateConnection);
    connect(m_device, &Device::mediaCommandReceived, this, &MediaService::runCommand);
    connect(m_device, &Device::objectRequested, this, &MediaService::sendCover);
    connect(&m_monitor, &MediaMonitor::changed, this, &MediaService::sendNowPlaying);
}

void MediaService::updateConnection(Device::State state)
{
    if (state == Device::State::Connected) m_monitor.start();
    else m_monitor.stop();
}

void MediaService::sendNowPlaying(const NowPlaying &nowPlaying)
{
    setCover(nowPlaying.cover);

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << toProtocolState(nowPlaying.state) << encodeSwitches(nowPlaying);
    stream << toProtocolRepeat(nowPlaying.repeat);
    stream << quint32(nowPlaying.positionMs / 1000) << quint32(nowPlaying.durationSeconds);
    stream << m_coverId;
    payload += toProtocolString(nowPlaying.title, MaxTextBytes);
    payload += toProtocolString(nowPlaying.artist, MaxTextBytes);
    payload += toProtocolString(nowPlaying.album, MaxTextBytes);
    m_device->send(MessageType::Media, payload);
    logSong(nowPlaying);
}

void MediaService::setCover(const QImage &cover)
{
    if (cover == m_cover) return;

    m_cover = cover;
    m_coverPixels = cover.isNull() ? QByteArray() : toCoverPixels(cover);
    m_coverId = cover.isNull() ? 0 : TransferService::objectId(m_coverPixels);
}

void MediaService::sendCover(quint8 kind, quint32 coverId)
{
    // Khác mã là box xin ảnh của bài vừa chuyển đi, không cần nữa
    if (kind != quint8(TransferService::Kind::Cover) || coverId != m_coverId) return;
    if (!m_coverPixels.isEmpty())
        m_transfers->sendObject(TransferService::Kind::Cover, m_coverPixels);
}

void MediaService::logSong(const NowPlaying &nowPlaying)
{
    if (nowPlaying.state == m_logged.state && nowPlaying.title == m_logged.title) return;

    m_logged = nowPlaying;
    if (nowPlaying.state == NowPlaying::State::None) {
        qCInfo(lcMediaService) << "Nothing is playing";
        return;
    }
    const bool isPlaying = nowPlaying.state == NowPlaying::State::Playing;
    qCInfo(lcMediaService) << (isPlaying ? "Playing" : "Paused") << nowPlaying.title;
}

void MediaService::runCommand(quint8 command, quint32 value)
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
    case SeekCommand:
        m_monitor.run(MediaMonitor::Command::Seek, value);
        break;
    case ShuffleCommand:
        m_monitor.run(MediaMonitor::Command::SetShuffle, value);
        break;
    case RepeatCommand:
        m_monitor.run(MediaMonitor::Command::SetRepeat, quint32(fromProtocolRepeat(value)));
        break;
    default:
        qCWarning(lcMediaService) << "Unsupported media command" << command;
        break;
    }
}
