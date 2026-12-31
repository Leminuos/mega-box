#pragma once

#include <QObject>
#include <QQueue>
#include <QTimer>

class Device;
struct TransferStatus;

/**
 * Gửi các khối dữ liệu lớn sang box, lần lượt từng khối. Mất kết nối thì bỏ mọi khối chưa gửi.
 */
class TransferService : public QObject
{
    Q_OBJECT

public:
    /**
     * Loại khối, giá trị là kind trong docs/protocol.md.
     */
    enum class Kind : quint8 {
        MacroIcon = 1,   /* Icon macro */
        Cover = 2,       /* Ảnh bìa của bài đang phát */
    };

    /**
     * Tạo dịch vụ.
     *
     * @param device  Box nhận dữ liệu, phải tồn tại lâu hơn dịch vụ
     */
    explicit TransferService(Device *device, QObject *parent = nullptr);

    /**
     * Tính mã của một khối.
     *
     * @param data  Toàn bộ dữ liệu của khối
     * @return object_id trong docs/protocol.md
     */
    static quint32 objectId(const QByteArray &data);

    /**
     * Xếp hàng để gửi một khối. Khối đang chờ gửi rồi thì bỏ qua.
     *
     * @param kind  Loại khối
     * @param data  Toàn bộ dữ liệu của khối
     */
    void sendObject(Kind kind, const QByteArray &data);

private:
    struct Object {
        Kind kind;
        quint32 id;
        QByteArray data;
    };

    void updateConnection();
    void handleStatus(const TransferStatus &status);
    void startNext();
    void finishCurrent();
    void sendBegin();
    void sendPart();
    void retry();

    Device *m_device;
    QQueue<Object> m_queue;   /* Khối đứng đầu là khối đang gửi */
    QTimer m_replyTimer;
    bool m_isStarted = false;
    quint32 m_offset = 0;
    int m_retryCount = 0;
};
