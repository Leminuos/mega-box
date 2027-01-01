#pragma once

#include <QObject>

#include "../device/Device.h"
#include "../platform/NotificationMonitor.h"

/**
 * Gửi thông báo của PC sang box và xóa thông báo theo yêu cầu của box.
 */
class NotificationService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ, tự theo dõi thông báo trong lúc box đang kết nối.
     *
     * @param device  Box nhận thông báo, phải tồn tại lâu hơn dịch vụ
     */
    explicit NotificationService(Device *device, QObject *parent = nullptr);

private:
    void updateConnection(Device::State state);
    void sendChanges(const QList<PcNotification> &notifications);
    void sendNotification(const PcNotification &notification, bool isQuiet);
    void sendRemove(quint32 id);

    Device *m_device;
    NotificationMonitor m_monitor;
    QList<PcNotification> m_sent;   /* Các thông báo box đang giữ */
    bool m_isFirstSend = true;      /* Chưa gửi gì từ lúc kết nối */
};
