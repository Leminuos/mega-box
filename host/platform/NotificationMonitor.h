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
    QString app;             /* Tên app, rỗng khi không biết */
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
    /**
     * Tạo bộ theo dõi, chưa đọc gì tới khi gọi start().
     *
     * @param maxCount  Số thông báo mới nhất cần báo
     */
    explicit NotificationMonitor(int maxCount, QObject *parent = nullptr);
    ~NotificationMonitor() override;

    /**
     * Bắt đầu theo dõi. Phát changed() ngay sau lần đọc đầu, kể cả khi không có thông báo.
     */
    void start();

    /**
     * Ngừng theo dõi.
     */
    void stop();

    /**
     * Xóa một thông báo khỏi PC. Xóa được thì phát changed().
     *
     * @param id  Mã thông báo. 0: xóa mọi thông báo đã thấy, kể cả phần vượt quá maxCount
     */
    void remove(quint32 id);

signals:
    /**
     * Báo danh sách thông báo vừa đổi. Không có quyền đọc thì danh sách rỗng.
     *
     * @param notifications  Các thông báo mới nhất, cũ trước mới sau
     */
    void changed(const QList<PcNotification> &notifications);

private:
    class Worker;

    QThread m_thread;
    Worker *m_worker;
};
