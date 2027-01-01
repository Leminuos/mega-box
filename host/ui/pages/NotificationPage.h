#pragma once

#include "../../services/NotificationSettings.h"
#include "Page.h"

class Button;
class QVBoxLayout;
class Switch;
class TextLabel;
class TimeField;

/**
 * Trang Thông báo: chọn app được gửi sang box, giờ yên lặng và ẩn nội dung.
 */
class NotificationPage : public Page
{
    Q_OBJECT

public:
    explicit NotificationPage(QWidget *parent = nullptr);

    /**
     * Đổi các lựa chọn đang hiện.
     *
     * @param settings  Lựa chọn đang dùng
     */
    void setSettings(const NotificationSettings &settings);

    /**
     * Cho phép gửi thông báo thử.
     *
     * @param isConnected  true khi box đang kết nối
     */
    void setConnected(bool isConnected);

    /**
     * Hiện hoặc ẩn phần hướng dẫn cấp quyền.
     *
     * @param isAllowed  false khi Windows không cho đọc thông báo
     */
    void setAccessAllowed(bool isAllowed);

signals:
    /**
     * Báo người dùng vừa đổi lựa chọn.
     *
     * @param settings  Toàn bộ lựa chọn mới
     */
    void settingsEdited(const NotificationSettings &settings);

    /**
     * Báo người dùng muốn gửi một thông báo thử sang box.
     */
    void testRequested();

    /**
     * Báo người dùng muốn mở trang cấp quyền của Windows.
     */
    void accessSettingsRequested();

private:
    QWidget *createScrollContent();
    QWidget *createAccessNotice();
    void addApps(QVBoxLayout *layout);
    void addQuietHours(QVBoxLayout *layout);
    void addContentOptions(QVBoxLayout *layout);
    void showApps();
    QWidget *createAppRow(qsizetype index);
    void updateAppCount();
    void changeApp(qsizetype index, bool isOn);
    void changeOptions();
    void changeQuietTime();

    NotificationSettings m_settings;
    QWidget *m_accessNotice;
    TextLabel *m_appCount;
    QVBoxLayout *m_appLayout;
    QWidget *m_appList = nullptr;
    QList<Switch *> m_appSwitches;
    Switch *m_quietSwitch;
    TimeField *m_quietFromField;
    TimeField *m_quietToField;
    Switch *m_hideSwitch;
    Button *m_testButton;
};
