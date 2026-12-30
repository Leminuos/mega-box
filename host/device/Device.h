#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QSerialPort>
#include <QTimer>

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
        Disconnected,   /* Chưa mở được cổng, đang thử lại định kỳ */
        Connecting,     /* Đã mở cổng, đang chờ box trả lời */
        Connected,      /* Box đang trả lời đều */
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
     * Lấy tên cổng đang dùng.
     *
     * @return Tên cổng như COM5, rỗng khi chưa kết nối
     */
    QString portName() const;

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
    void disconnectFromBox(const QString &reason);
    void setState(State state);
    void sendPing();
    quint16 sendFrame(MessageType type, const QByteArray &payload = {});
    void readFrames();
    void handleFrame(const Frame &frame);
    void handlePong(const Frame &pong);
    void handlePortError(QSerialPort::SerialPortError error);
    void logOpenError(const QString &portName);

    QSerialPort m_port;
    FrameReader m_reader;
    State m_state = State::Disconnected;
    quint16 m_nextSeq = 0;
    quint16 m_pingSeq = 0;
    QElapsedTimer m_pingClock;
    QTimer m_pingTimer;
    QTimer m_timeoutTimer;
    QTimer m_retryTimer;
    QString m_openError;
    QString m_incompatiblePort;
};
