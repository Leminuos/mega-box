#pragma once

#include <QList>
#include <QObject>
#include <QThread>

/**
 * Một thông báo trong Trung tâm thông báo của PC.
 */
struct PcNotification
{
    quint32 id = 0;          /* Mã do hệ điều hành đặt, khác 0 */
    qint64 utcSeconds = 0;   /* Thời điểm nhận, tính từ 1/1/1970 */
    QString appId;           /* Mã app do hệ điều hành đặt, là tên app khi không có mã */
    QString app;             /* Tên app */
    QString title;           /* Dòng chữ đầu tiên, rỗng khi không có chữ */
    QString body;            /* Các dòng còn lại, rỗng khi không có */

    bool operator==(const PcNotification &other) const;
};

/**
 * Theo dõi và xóa thông báo của PC. Chạy trên luồng riêng vì có thể phải chờ hệ điều hành trả lời.
 */
class NotificationMonitor : public QObject
{
    Q_OBJECT

public:
    explicit NotificationMonitor(QObject *parent = nullptr);
    ~NotificationMonitor() override;

    /**
     * Bắt đầu theo dõi. Phát changed() ngay sau lần đọc đầu, kể cả khi không có thông báo.
     */
    void start();

    /**
     * Xóa thông báo khỏi PC. Xóa được thì phát changed().
     *
     * @param ids  Mã các thông báo cần xóa
     */
    void remove(const QList<quint32> &ids);

    /**
     * Mở trang cài đặt của hệ điều hành, nơi cho phép app đọc thông báo.
     */
    static void openAccessSettings();

signals:
    /**
     * Báo danh sách thông báo vừa đổi. Không có quyền đọc thì danh sách rỗng.
     *
     * @param notifications  Mọi thông báo đang có, cũ trước mới sau
     */
    void changed(const QList<PcNotification> &notifications);

    /**
     * Báo quyền đọc thông báo vừa đổi. Lúc đầu coi như có quyền.
     *
     * @param isAllowed  false khi hệ điều hành không cho đọc
     */
    void accessChanged(bool isAllowed);

private:
    class Worker;

    QThread m_thread;
    Worker *m_worker;
};
