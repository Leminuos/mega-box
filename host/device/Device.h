#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QSerialPort>
#include <QTimer>

#include <optional>

#include "../protocol/Frame.h"

/**
 * Đại diện cho box: tự tìm box, giữ kết nối và tự kết nối lại khi mất.
 */
class Device : public QObject
{
    Q_OBJECT

public:
    /**
     * Trạng thái kết nối với box.
     */
    enum class State {
        Disconnected,   /* Không thấy box, đang tìm lại định kỳ */
        Connecting,     /* Đã mở cổng, đang chờ box trả lời */
        Connected,      /* Box đang trả lời đều */
        PortBusy,       /* App khác đang giữ cổng của box, đang thử lại định kỳ */
        Incompatible,   /* Box dùng phiên bản giao thức khác */
    };
    Q_ENUM(State)

    explicit Device(QObject *parent = nullptr);

    /**
     * Bắt đầu tìm box và kết nối. Gọi một lần.
     */
    void start();

    /**
     * Lấy trạng thái kết nối hiện tại.
     *
     * @return Trạng thái kết nối
     */
    State state() const;

    /**
     * Lấy tên cổng của box.
     *
     * @return Tên cổng như COM5, kể cả khi cổng đang lỗi. Rỗng khi không thấy box
     */
    QString portName() const;

    /**
     * Tìm và kết nối ngay, không chờ lần thử lại tiếp theo. Cổng đang mở thì bỏ qua.
     */
    void retry();

    /**
     * Gửi Ping, kết quả ghi vào log. Chưa kết nối thì bỏ qua.
     */
    void ping();

    /**
     * Gửi một message tới box. Chưa kết nối thì bỏ qua.
     *
     * @param type     Loại message
     * @param payload  Dữ liệu của message, xem docs/protocol.md
     */
    void send(MessageType type, const QByteArray &payload);

signals:
    /**
     * Báo trạng thái kết nối vừa đổi.
     *
     * @param state  Trạng thái mới
     */
    void stateChanged(Device::State state);

private:
    void connectToBox();
    void disconnectFromBox(const QString &reason, State nextState = State::Disconnected);
    void setState(State state);
    void sendPing();
    quint16 sendFrame(MessageType type, const QByteArray &payload = {});
    void readFrames();
    void handleFrame(const Frame &frame);
    void handlePong(const Frame &pong);
    void handlePortError(QSerialPort::SerialPortError error);
    void handleOpenError();

    QSerialPort m_port;
    FrameReader m_reader;
    State m_state = State::Disconnected;
    quint16 m_nextSeq = 0;
    std::optional<quint16> m_userPingSeq;
    QElapsedTimer m_userPingClock;
    QTimer m_pingTimer;
    QTimer m_timeoutTimer;
    QTimer m_retryTimer;
    QString m_openError;
    QString m_incompatiblePort;
};
