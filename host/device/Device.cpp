#include "Device.h"

#include <QLoggingCategory>
#include <QSerialPortInfo>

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

    connect(&m_pingTimer, &QTimer::timeout, this, &Device::sendPing);
    connect(&m_retryTimer, &QTimer::timeout, this, &Device::connectToBox);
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

quint16 Device::sendFrame(MessageType type, const QByteArray &payload)
{
    Frame frame;
    frame.type = type;
    frame.seq = m_nextSeq++;
    frame.payload = payload;
    m_port.write(frame.encode());
    return frame.seq;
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
    const bool isValidPong = (frame.type == MessageType::Pong)
                          && (frame.flags == 0)
                          && frame.payload.isEmpty();
    if (!isValidPong) {
        qCWarning(lcDevice) << "Dropped message type" << quint8(frame.type)
                            << "flags" << frame.flags << "length" << frame.payload.size();
        return;
    }
    handlePong(frame);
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
