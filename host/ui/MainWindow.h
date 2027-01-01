#pragma once

#include <QTimer>

#include "FramelessWindow.h"

class ConfirmDialog;
class Device;
class HomePage;
class IconDialog;
class MacroPage;
class MacroService;
class MonitorPage;
class NotificationPage;
class NotificationService;
class OverviewPage;
class Page;
class PcStatsService;
class ProfileDialog;
class QStackedWidget;
class SettingsPage;
class Sidebar;
class WeatherService;

/**
 * Cửa sổ chính của app, gồm thanh tiêu đề, menu bên trái và trang đang mở.
 */
class MainWindow : public FramelessWindow
{
    Q_OBJECT

public:
    /**
     * Tạo cửa sổ.
     *
     * @param device         Box mà cửa sổ hiển thị và điều khiển, phải tồn tại lâu hơn cửa sổ
     * @param pcStats        Nơi lấy số liệu PC, phải tồn tại lâu hơn cửa sổ
     * @param macros         Nơi giữ các hồ sơ macro, phải tồn tại lâu hơn cửa sổ
     * @param notifications  Nơi giữ lựa chọn thông báo, phải tồn tại lâu hơn cửa sổ
     * @param weather        Nơi lấy thời tiết, phải tồn tại lâu hơn cửa sổ
     */
    MainWindow(
        Device *device,
        PcStatsService *pcStats,
        MacroService *macros,
        NotificationService *notifications,
        WeatherService *weather,
        QWidget *parent = nullptr
    );

    /**
     * Thêm một dòng vào log ở mục Chẩn đoán.
     *
     * @param line  Nội dung, không có ký tự xuống dòng ở cuối
     */
    void appendLog(const QString &line);

private:
    void updateConnection();
    void updateInfo();
    void updateUptime();
    void updateSettings();
    void updateRestarting();
    void updateScreen();
    void updateScreenImage();
    void updateMonitorDevices();
    void updateMacroProfiles();
    void updateActiveProfile();
    void updateNotificationSettings();
    void updateWeather();
    void connectMacroPage();
    void connectNotificationPage();
    void connectHomePage();
    void addPages();
    void addPage(const QString &icon, Page *page);
    void openMacroPage();
    void openDiagnostics();

    Device *m_device;
    PcStatsService *m_pcStats;
    MacroService *m_macros;
    NotificationService *m_notifications;
    WeatherService *m_weather;
    Sidebar *m_sidebar;
    QStackedWidget *m_pages;
    OverviewPage *m_overviewPage;
    MacroPage *m_macroPage;
    HomePage *m_homePage;
    MonitorPage *m_monitorPage;
    NotificationPage *m_notificationPage;
    SettingsPage *m_settingsPage;
    ConfirmDialog *m_resetDialog;
    IconDialog *m_iconDialog;
    ProfileDialog *m_profileDialog;
    QTimer m_uptimeTimer;
};
