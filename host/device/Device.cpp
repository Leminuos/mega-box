#include "Device.h"

#include <QLoggingCategory>
#include <QSerialPortInfo>
#include <QtEndian>

#include <chrono>

Q_LOGGING_CATEGORY(lcDevice, "device")

using namespace std::chrono_literals;

namespace {

constexpr quint16 BoxVendorId = 0x303A;
constexpr quint16 BoxProductId = 0x4001;

constexpr qint32 BaudRate = 115200;

constexpr auto PingInterval = 1s;
constexpr auto LinkTimeout = 3s;
constexpr auto RetryDelay = 2s;
constexpr auto AckTimeout = 1s;

constexpr auto SettingsDelay = 100ms;
constexpr auto RestartTimeout = 15s;

constexpr int UnknownBattery = 255;
constexpr int InfoFixedSize = 6;
constexpr int SettingsSize = 7;
constexpr int MaxPercent = 100;
constexpr int MediaCommandSize = 5;
constexpr int SetVolumeSize = 3;
constexpr int ObjectRequestSize = 5;
constexpr int TransferStatusSize = 10;

constexpr quint8 AutoDimSwitch = 0x01;
constexpr quint8 StartupSoundSwitch = 0x02;
constexpr quint8 TouchSoundSwitch = 0x04;
constexpr quint8 MutedSwitch = 0x08;
constexpr quint8 SilentSwitch = 0x10;

QByteArray encodeSettings(const BoxSettings &settings)
{
    quint8 switches = 0;
    if (settings.isAutoDimOn) switches |= AutoDimSwitch;
    if (settings.isStartupSoundOn) switches |= StartupSoundSwitch;
    if (settings.isTouchSoundOn) switches |= TouchSoundSwitch;
    if (settings.isMuted) switches |= MutedSwitch;
    if (settings.isSilent) switches |= SilentSwitch;

    QByteArray payload(SettingsSize, 0);
    payload[0] = char(settings.brightness);
    payload[1] = char(settings.speakerVolume);
    qToLittleEndian<quint16>(quint16(settings.dimAfterSeconds), payload.data() + 2);
    payload[4] = char(switches);
    payload[5] = char(settings.notificationSound);
    payload[6] = char(settings.focusSound);
    return payload;
}

std::optional<BoxSettings> decodeSettings(const QByteArray &payload)
{
    if (payload.size() != SettingsSize) return std::nullopt;

    const quint8 switches = quint8(payload.at(4));
    BoxSettings settings;
    settings.brightness = quint8(payload.at(0));
    settings.speakerVolume = quint8(payload.at(1));
    settings.dimAfterSeconds = qFromLittleEndian<quint16>(payload.constData() + 2);
    settings.isAutoDimOn = switches & AutoDimSwitch;
    settings.isStartupSoundOn = switches & StartupSoundSwitch;
    settings.isTouchSoundOn = switches & TouchSoundSwitch;
    settings.isMuted = switches & MutedSwitch;
    settings.isSilent = switches & SilentSwitch;
    settings.notificationSound = quint8(payload.at(5));
    settings.focusSound = quint8(payload.at(6));

    if (settings.brightness > MaxPercent) return std::nullopt;
    if (settings.speakerVolume > MaxPercent) return std::nullopt;
    return settings;
}

QString findBoxPort()
{
    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &port : ports) {
        const bool isBox = port.vendorIdentifier() == BoxVendorId
                        && port.productIdentifier() == BoxProductId;
        if (isBox) return port.portName();
    }
    return {};
}

} // namespace

Device::Device(QObject *parent) : QObject(parent)
{
    m_pingTimer.setInterval(PingInterval);
    m_timeoutTimer.setInterval(LinkTimeout);
    m_timeoutTimer.setSingleShot(true);
    m_retryTimer.setInterval(RetryDelay);
    m_retryTimer.setSingleShot(true);
    m_settingsTimer.setInterval(SettingsDelay);
    m_settingsTimer.setSingleShot(true);
    m_restartTimer.setInterval(RestartTimeout);
    m_restartTimer.setSingleShot(true);

    connect(&m_pingTimer, &QTimer::timeout, this, &Device::sendPing);
    connect(&m_pingTimer, &QTimer::timeout, this, &Device::checkAcks);
    connect(&m_retryTimer, &QTimer::timeout, this, &Device::connectToBox);
    connect(&m_settingsTimer, &QTimer::timeout, this, &Device::sendSettings);
    connect(&m_restartTimer, &QTimer::timeout, this, &Device::restartingChanged);
    connect(
        &m_timeoutTimer,
        &QTimer::timeout,
        this,
        [this] { disconnectFromBox("no reply from box"); }
    );
    connect(&m_port, &QSerialPort::readyRead, this, &Device::readFrames);

    connect(
        &m_port,
        &QSerialPort::errorOccurred,
        this,
        &Device::handlePortError,
        Qt::QueuedConnection
    );
}

void Device::start()
{
    qCInfo(lcDevice) << "Looking for box";
    connectToBox();
}

Device::State Device::state() const
{
    return m_state;
}

QString Device::portName() const
{
    return m_state == State::Disconnected ? QString() : m_port.portName();
}

const Device::Info &Device::info() const
{
    return m_info;
}

qint64 Device::uptimeSeconds() const
{
    if (m_uptimeAtInfo < 0) return -1;
    return m_uptimeAtInfo + m_sinceInfo.elapsed() / 1000;
}

std::optional<BoxSettings> Device::settings() const
{
    return m_requestedSettings ? m_requestedSettings : m_settings;
}

bool Device::isSettingsSaved() const
{
    return m_settings && !m_requestedSettings;
}

void Device::changeSettings(const BoxSettings &settings)
{
    if (m_state != State::Connected || !m_settings) return;

    m_requestedSettings = settings;
    m_settingsTimer.start();
    emit settingsChanged();
}

BoxScreen Device::screen() const
{
    return m_screen;
}

const QImage &Device::screenImage() const
{
    return m_screenImage.image();
}

void Device::showScreen(BoxScreen screen)
{
    sendRequest(MessageType::ShowScreen, QByteArray(1, char(screen)));
}

void Device::reboot()
{
    restartBox(MessageType::Reboot);
}

void Device::resetToFactory()
{
    restartBox(MessageType::FactoryReset);
}

bool Device::isRestarting() const
{
    return m_restartTimer.isActive();
}

void Device::setPreviewEnabled(bool isEnabled)
{
    if (m_isPreviewEnabled == isEnabled) return;

    m_isPreviewEnabled = isEnabled;
    sendRequest(MessageType::SetPreview, QByteArray(1, char(isEnabled)));
}

void Device::retry()
{
    if (m_port.isOpen()) return;

    m_openError.clear();
    m_incompatiblePort.clear();
    connectToBox();
}

void Device::ping()
{
    if (m_state != State::Connected) return;

    m_userPingClock.start();
    m_userPingSeq = sendFrame(MessageType::Ping);
    qCInfo(lcDevice) << "Ping" << *m_userPingSeq << "sent";
}

void Device::send(MessageType type, const QByteArray &payload)
{
    if (m_state != State::Connected) return;
    sendFrame(type, payload);
}

void Device::sendRequest(MessageType type, const QByteArray &payload)
{
    if (m_state != State::Connected) return;
    m_pendingAcks[sendFrame(type, payload, AckRequestFlag)].start();
}

void Device::connectToBox()
{
    const QString portName = findBoxPort();
    if (portName != m_incompatiblePort) m_incompatiblePort.clear();
    if (portName.isEmpty()) {
        m_openError.clear();
        m_retryTimer.start();
        setState(State::Disconnected);
        return;
    }
    if (portName == m_incompatiblePort) {
        m_retryTimer.start();
        return;
    }

    m_port.setPortName(portName);
    m_port.setBaudRate(BaudRate);
    if (!m_port.open(QIODevice::ReadWrite)) {
        m_retryTimer.start();
        handleOpenError();
        return;
    }

    // Box dựa vào DTR để biết cổng đang mở
    m_port.setDataTerminalReady(true);
    m_openError.clear();
    m_reader.clear();
    m_userPingSeq.reset();
    m_pendingAcks.clear();
    m_info = {};
    m_uptimeAtInfo = -1;
    m_screenImage.clear();
    m_nextSeq = 0;
    setState(State::Connecting);

    m_timeoutTimer.start();
    m_pingTimer.start();
    sendPing();
}

void Device::disconnectFromBox(const QString &reason, State nextState)
{
    qCWarning(lcDevice) << "Closed" << m_port.portName() << "-" << qPrintable(reason);
    m_pingTimer.stop();
    m_timeoutTimer.stop();
    m_port.close();
    clearSettings();
    m_retryTimer.start();
    setState(nextState);
}

void Device::setState(State state)
{
    if (m_state == state) return;

    m_state = state;
    emit stateChanged(state);
}

void Device::sendPing()
{
    sendFrame(MessageType::Ping);
}

quint16 Device::sendFrame(MessageType type, const QByteArray &payload, quint8 flags)
{
    Frame frame;
    frame.type = type;
    frame.flags = flags;
    frame.seq = m_nextSeq++;
    frame.payload = payload;
    m_port.write(frame.encode());
    return frame.seq;
}

void Device::confirm(const Frame &request)
{
    if (!(request.flags & AckRequestFlag)) return;

    Frame ack;
    ack.type = MessageType::Ack;
    ack.seq = request.seq;
    m_port.write(ack.encode());
}

void Device::restartBox(MessageType request)
{
    if (m_state != State::Connected || isRestarting()) return;

    qCInfo(lcDevice) << "Restarting box";
    sendRequest(request);
    m_restartTimer.start();
    emit restartingChanged();
}

void Device::stopWaitingRestart()
{
    if (!isRestarting()) return;

    m_restartTimer.stop();
    emit restartingChanged();
}

void Device::sendSettings()
{
    if (m_requestedSettings) {
        sendRequest(MessageType::SetSettings, encodeSettings(*m_requestedSettings));
    }
}

void Device::clearSettings()
{
    m_settingsTimer.stop();
    m_settings.reset();
    m_requestedSettings.reset();
}

void Device::checkAcks()
{
    const auto isExpired = [](const auto &pending) {
        return pending.value().durationElapsed() > AckTimeout;
    };
    const qsizetype lostCount = m_pendingAcks.removeIf(isExpired);
    if (lostCount == 0) return;

    qCWarning(lcDevice) << "Box did not confirm" << lostCount << "messages";
    m_settingsTimer.stop();
    m_requestedSettings.reset();
    stopWaitingRestart();
    emit settingsChanged();
    emit screenChanged();
}

void Device::readFrames()
{
    const QList<Frame> frames = m_reader.append(m_port.readAll());
    for (const Frame &frame : frames) {
        // Frame trước có thể đã làm đóng cổng
        if (!m_port.isOpen()) return;
        handleFrame(frame);
    }
}

void Device::handleFrame(const Frame &frame)
{
    if (frame.type == MessageType::Pong && frame.flags == 0 && frame.payload.isEmpty()) {
        handlePong(frame);
        return;
    }

    const bool isAccepted = m_state == State::Connected
                         && frame.version == ProtocolVersion
                         && (frame.flags & ~AckRequestFlag) == 0
                         && handleMessage(frame);
    if (!isAccepted) {
        qCWarning(lcDevice) << "Dropped message type" << quint8(frame.type)
                            << "flags" << frame.flags << "length" << frame.payload.size();
        return;
    }
    m_timeoutTimer.start();
}

bool Device::handleMessage(const Frame &frame)
{
    switch (frame.type) {
    case MessageType::Ack:            return handleAck(frame);
    case MessageType::Info:           return handleInfo(frame.payload);
    case MessageType::Settings:       return handleSettings(frame.payload);
    case MessageType::Screen:         return handleScreen(frame.payload);
    case MessageType::ScreenImage:    return handleScreenImage(frame.payload);
    case MessageType::MacroPress:     return handleMacroPress(frame);
    case MessageType::MediaCommand:   return handleMediaCommand(frame);
    case MessageType::SetVolume:      return handleSetVolume(frame);
    case MessageType::ClearNotification: return handleClearNotification(frame);
    case MessageType::ObjectRequest:  return handleObjectRequest(frame.payload);
    case MessageType::TransferStatus: return handleTransferStatus(frame.payload);
    default:                          return false;
    }
}

void Device::handlePong(const Frame &pong)
{
    if (pong.version != ProtocolVersion) {
        qCWarning(lcDevice) << "Box uses protocol" << pong.version << "but app uses"
                            << ProtocolVersion << "- update the older one, then replug the box";
        m_incompatiblePort = m_port.portName();
        disconnectFromBox("different protocol version", State::Incompatible);
        return;
    }

    m_timeoutTimer.start();
    if (pong.seq == m_userPingSeq) {
        qCInfo(lcDevice) << "Ping" << pong.seq << "answered in"
                         << m_userPingClock.elapsed() << "ms";
        m_userPingSeq.reset();
    }
    if (m_state == State::Connected) return;

    qCInfo(lcDevice) << "Connected to" << m_port.portName() << "protocol" << pong.version;
    setState(State::Connected);
    stopWaitingRestart();
    sendRequest(MessageType::GetState);
    sendRequest(MessageType::SetPreview, QByteArray(1, char(m_isPreviewEnabled)));
}

bool Device::handleAck(const Frame &ack)
{
    return ack.payload.isEmpty() && m_pendingAcks.remove(ack.seq);
}

bool Device::handleInfo(const QByteArray &payload)
{
    if (payload.size() < InfoFixedSize) return false;

    const int firmwareSize = quint8(payload.at(5));
    if (payload.size() != InfoFixedSize + firmwareSize) return false;

    const int battery = quint8(payload.at(0));
    m_info.battery = battery == UnknownBattery ? -1 : battery;
    m_info.firmware = QString::fromUtf8(payload.sliced(InfoFixedSize));
    m_uptimeAtInfo = qFromLittleEndian<quint32>(payload.constData() + 1);
    m_sinceInfo.start();
    emit infoChanged();
    return true;
}

bool Device::handleSettings(const QByteArray &payload)
{
    const std::optional<BoxSettings> settings = decodeSettings(payload);
    if (!settings) return false;

    m_settings = settings;
    // Người dùng vừa đổi tiếp thì giữ giá trị mới, box sẽ báo lại sau lần gửi sắp tới
    if (!m_settingsTimer.isActive()) m_requestedSettings.reset();
    emit settingsChanged();
    return true;
}

bool Device::handleScreen(const QByteArray &payload)
{
    if (payload.size() != 1) return false;
    if (quint8(payload.at(0)) > quint8(BoxScreen::SettingsDevice)) return false;

    m_screen = BoxScreen(payload.at(0));
    emit screenChanged();
    return true;
}

bool Device::handleScreenImage(const QByteArray &payload)
{
    const ScreenImage::Result result = m_screenImage.update(payload);
    if (result == ScreenImage::Result::Complete) emit screenImageChanged();
    return result != ScreenImage::Result::Invalid;
}

bool Device::handleMacroPress(const Frame &press)
{
    if (press.payload.size() != sizeof(quint16)) return false;

    confirm(press);
    emit macroPressed(qFromLittleEndian<quint16>(press.payload.constData()));
    return true;
}

bool Device::handleMediaCommand(const Frame &command)
{
    if (command.payload.size() != MediaCommandSize) return false;

    confirm(command);
    const quint32 value = qFromLittleEndian<quint32>(command.payload.constData() + 1);
    emit mediaCommandReceived(quint8(command.payload.at(0)), value);
    return true;
}

bool Device::handleSetVolume(const Frame &request)
{
    const QByteArray &payload = request.payload;
    if (payload.size() != SetVolumeSize || quint8(payload.at(1)) > MaxPercent) return false;

    confirm(request);
    emit volumeRequested(quint8(payload.at(0)), quint8(payload.at(1)), payload.at(2) != 0);
    return true;
}

bool Device::handleClearNotification(const Frame &request)
{
    if (request.payload.size() != sizeof(quint32)) return false;

    confirm(request);
    emit notificationClearRequested(qFromLittleEndian<quint32>(request.payload.constData()));
    return true;
}

bool Device::handleObjectRequest(const QByteArray &payload)
{
    if (payload.size() != ObjectRequestSize) return false;

    const quint32 objectId = qFromLittleEndian<quint32>(payload.constData() + 1);
    emit objectRequested(quint8(payload.at(0)), objectId);
    return true;
}

bool Device::handleTransferStatus(const QByteArray &payload)
{
    if (payload.size() != TransferStatusSize) return false;
    if (quint8(payload.at(4)) > quint8(TransferStatus::State::Failed)) return false;

    TransferStatus status;
    status.objectId = qFromLittleEndian<quint32>(payload.constData());
    status.state = TransferStatus::State(payload.at(4));
    status.error = quint8(payload.at(5));
    status.nextOffset = qFromLittleEndian<quint32>(payload.constData() + 6);
    emit transferStatusReceived(status);
    return true;
}

void Device::handlePortError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError || !m_port.isOpen()) return;
    disconnectFromBox(m_port.errorString());
}

void Device::handleOpenError()
{
    // Thử lại mỗi 2 giây nên chỉ ghi khi lỗi thay đổi
    if (m_openError != m_port.errorString()) {
        m_openError = m_port.errorString();
        qCWarning(lcDevice) << "Cannot open" << m_port.portName() << "-"
                            << qPrintable(m_openError);
    }

    const bool isBusy = m_port.error() == QSerialPort::PermissionError;
    setState(isBusy ? State::PortBusy : State::Disconnected);
}
