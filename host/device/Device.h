#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QSerialPort>
#include <QTimer>

#include <optional>

#include "../protocol/Frame.h"
#include "../protocol/ScreenImage.h"
#include "BoxScreen.h"
#include "BoxSettings.h"
#include "TransferStatus.h"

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

    /**
     * Thông tin box gửi khi kết nối.
     */
    struct Info {
        int battery = -1;   /* Phần trăm pin, -1 khi chưa đọc được */
        QString firmware;   /* Phiên bản firmware */
    };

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
     * Lấy thông tin box.
     *
     * @return Bản nhận gần nhất, trống khi chưa nhận được
     */
    const Info &info() const;

    /**
     * Lấy thời gian box đã chạy, tự tính tiếp giữa hai lần nhận.
     *
     * @return Số giây, -1 khi chưa nhận được thông tin box
     */
    qint64 uptimeSeconds() const;

    /**
     * Lấy cài đặt của box.
     *
     * @return Gồm cả thay đổi box chưa xác nhận, trống khi chưa nhận được
     */
    std::optional<BoxSettings> settings() const;

    /**
     * Kiểm tra cài đặt đang có đã được box lưu chưa.
     *
     * @return true nếu box đã xác nhận mọi thay đổi
     */
    bool isSettingsSaved() const;

    /**
     * Đổi cài đặt của box. Box lưu xong thì phát settingsChanged().
     *
     * Các lần đổi liền nhau được gộp lại để box không phải ghi flash nhiều lần.
     *
     * @param settings  Toàn bộ cài đặt mới
     */
    void changeSettings(const BoxSettings &settings);

    /**
     * Lấy màn đang mở trên box.
     *
     * @return Màn box báo gần nhất
     */
    BoxScreen screen() const;

    /**
     * Lấy hình màn hình của box.
     *
     * @return Hình 320x240, rỗng khi chưa nhận được
     */
    const QImage &screenImage() const;

    /**
     * Yêu cầu box mở một màn. Box mở xong thì phát screenChanged().
     *
     * @param screen  Màn cần mở
     */
    void showScreen(BoxScreen screen);

    /**
     * Yêu cầu box khởi động lại. App tự kết nối lại khi box chạy xong.
     */
    void reboot();

    /**
     * Yêu cầu box xóa mọi dữ liệu đã lưu rồi khởi động lại. Hỏi lại người dùng trước khi gọi.
     */
    void resetToFactory();

    /**
     * Kiểm tra có đang chờ box khởi động lại không.
     *
     * @return true từ lúc yêu cầu tới khi kết nối lại hoặc chờ quá lâu
     */
    bool isRestarting() const;

    /**
     * Bật hoặc tắt nhận hình màn hình của box. Lựa chọn được giữ khi kết nối lại.
     *
     * @param isEnabled  true để nhận hình
     */
    void setPreviewEnabled(bool isEnabled);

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

    /**
     * Gửi một message cần box xác nhận, box không xác nhận thì ghi vào log. Chưa kết nối thì bỏ qua.
     *
     * @param type     Loại message
     * @param payload  Dữ liệu của message, xem docs/protocol.md
     */
    void sendRequest(MessageType type, const QByteArray &payload = {});

signals:
    /**
     * Báo bắt đầu hoặc thôi chờ box khởi động lại.
     */
    void restartingChanged();

    /**
     * Báo trạng thái kết nối vừa đổi.
     *
     * @param state  Trạng thái mới
     */
    void stateChanged(Device::State state);

    /**
     * Báo vừa nhận thông tin box.
     */
    void infoChanged();

    /**
     * Báo cài đặt của box hoặc trạng thái đã lưu vừa đổi.
     */
    void settingsChanged();

    /**
     * Báo màn đang mở trên box.
     *
     * Phát cả khi box không đổi màn được theo yêu cầu, để giao diện hiện lại đúng màn.
     */
    void screenChanged();

    /**
     * Báo hình màn hình của box vừa đổi.
     */
    void screenImageChanged();

    /**
     * Báo người dùng vừa chạm một phím macro trên box.
     *
     * @param keyId  Mã phím
     */
    void macroPressed(quint16 keyId);

    /**
     * Báo người dùng vừa điều khiển nhạc trên box.
     *
     * @param command  Mã lệnh, xem MEDIA_COMMAND trong docs/protocol.md
     * @param value    Giá trị đi kèm lệnh
     */
    void mediaCommandReceived(quint8 command, quint32 value);

    /**
     * Báo người dùng vừa đổi âm lượng PC trên box.
     *
     * @param channelId  Mã kênh, 0 là âm lượng tổng
     * @param percent    Âm lượng, 0 đến 100
     * @param isMuted    true: tắt tiếng
     */
    void volumeRequested(quint8 channelId, int percent, bool isMuted);

    /**
     * Báo người dùng vừa xóa thông báo trên box.
     *
     * @param id  Mã thông báo, 0 là xóa tất cả
     */
    void notificationClearRequested(quint32 id);

    /**
     * Báo box cần một khối dữ liệu mà mình chưa có.
     *
     * @param kind      Loại khối, xem docs/protocol.md
     * @param objectId  Mã của khối
     */
    void objectRequested(quint8 kind, quint32 objectId);

    /**
     * Báo box vừa cho biết tiến độ nhận một khối dữ liệu.
     *
     * @param status  Tiến độ nhận
     */
    void transferStatusReceived(const TransferStatus &status);

private:
    void connectToBox();
    void disconnectFromBox(const QString &reason, State nextState = State::Disconnected);
    void setState(State state);
    void sendPing();
    quint16 sendFrame(MessageType type, const QByteArray &payload = {}, quint8 flags = 0);
    void confirm(const Frame &request);
    void restartBox(MessageType request);
    void stopWaitingRestart();
    void sendSettings();
    void clearSettings();
    void checkAcks();
    void readFrames();
    void handleFrame(const Frame &frame);
    bool handleMessage(const Frame &frame);
    void handlePong(const Frame &pong);
    bool handleAck(const Frame &ack);
    bool handleInfo(const QByteArray &payload);
    bool handleSettings(const QByteArray &payload);
    bool handleScreen(const QByteArray &payload);
    bool handleScreenImage(const QByteArray &payload);
    bool handleMacroPress(const Frame &press);
    bool handleMediaCommand(const Frame &command);
    bool handleSetVolume(const Frame &request);
    bool handleClearNotification(const Frame &request);
    bool handleObjectRequest(const QByteArray &payload);
    bool handleTransferStatus(const QByteArray &payload);
    void handlePortError(QSerialPort::SerialPortError error);
    void handleOpenError();

    QSerialPort m_port;
    FrameReader m_reader;
    State m_state = State::Disconnected;
    quint16 m_nextSeq = 0;
    std::optional<quint16> m_userPingSeq;
    QElapsedTimer m_userPingClock;
    QHash<quint16, QElapsedTimer> m_pendingAcks;
    Info m_info;
    qint64 m_uptimeAtInfo = -1;
    QElapsedTimer m_sinceInfo;
    std::optional<BoxSettings> m_settings;
    std::optional<BoxSettings> m_requestedSettings;
    QTimer m_settingsTimer;
    QTimer m_restartTimer;
    BoxScreen m_screen = BoxScreen::Home;
    ScreenImage m_screenImage;
    bool m_isPreviewEnabled = false;
    QTimer m_pingTimer;
    QTimer m_timeoutTimer;
    QTimer m_retryTimer;
    QString m_openError;
    QString m_incompatiblePort;
};
