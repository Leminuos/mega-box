#pragma once

#include <QObject>
#include <QSet>
#include <QTimer>

#include <optional>

#include "../device/Device.h"
#include "../platform/NotificationMonitor.h"
#include "NotificationSettings.h"

/**
 * Lọc thông báo của PC theo lựa chọn của người dùng, gửi sang box và xóa theo yêu cầu của box.
 */
class NotificationService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ, chưa đọc gì tới khi gọi start().
     *
     * @param device  Box nhận thông báo, phải tồn tại lâu hơn dịch vụ
     */
    explicit NotificationService(Device *device, QObject *parent = nullptr);

    /**
     * Bắt đầu theo dõi, kể cả khi chưa có box, để biết những app nào gửi thông báo.
     */
    void start();

    /**
     * Lấy lựa chọn đang dùng.
     *
     * @return Lựa chọn đã lưu hoặc vừa đổi, gồm cả các app vừa thấy
     */
    const NotificationSettings &settings() const;

    /**
     * Đổi lựa chọn, lưu lại và cập nhật ngay danh sách trên box.
     *
     * @param settings  Toàn bộ lựa chọn mới
     */
    void setSettings(const NotificationSettings &settings);

    /**
     * Gửi một thông báo mẫu sang box, kể cả trong giờ yên lặng. Chưa kết nối thì bỏ qua.
     */
    void sendTest();

signals:
    /**
     * Báo lựa chọn vừa đổi, hoặc vừa thấy thêm app.
     */
    void settingsChanged();

    /**
     * Báo quyền đọc thông báo vừa đổi. Lúc đầu coi như có quyền.
     *
     * @param isAllowed  false khi hệ điều hành không cho đọc
     */
    void accessChanged(bool isAllowed);

private:
    void updateConnection(Device::State state);
    void updateAccess(bool isAllowed);
    void updateNotifications(const QList<PcNotification> &notifications);
    void rememberApps();
    void checkQuietHours();
    void clear(quint32 id);
    QList<PcNotification> allowedNotifications() const;
    QList<PcNotification> createBoxList() const;
    void sync(const QSet<quint32> &newIds = {});
    void sendNotification(const PcNotification &notification, bool isQuiet);
    void sendRemove(quint32 id);

    Device *m_device;
    NotificationMonitor m_monitor;
    NotificationSettings m_settings;
    QTimer m_quietTimer;
    bool m_isQuiet = false;                 /* Kết quả lần xem giờ yên lặng gần nhất */
    QList<PcNotification> m_notifications;  /* Mọi thông báo của PC */
    bool m_hasNotifications = false;        /* Đã nhận danh sách từ lúc có quyền */
    std::optional<PcNotification> m_test;   /* Thông báo thử box đang giữ */
    QList<PcNotification> m_sent;           /* Các thông báo box đang giữ */
    bool m_isFirstSync = true;              /* Chưa gửi gì từ lúc kết nối */
};
