#pragma once

#include <QTimer>

#include "FramelessWindow.h"

class ConfirmDialog;
class Device;
class MonitorPage;
class OverviewPage;
class Page;
struct PcStats;
class QStackedWidget;
class SettingsPage;
class Sidebar;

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
     * @param device  Box mà cửa sổ hiển thị và điều khiển, phải tồn tại lâu hơn cửa sổ
     */
    explicit MainWindow(Device *device, QWidget *parent = nullptr);

    /**
     * Thêm một dòng vào log ở mục Chẩn đoán.
     *
     * @param line  Nội dung, không có ký tự xuống dòng ở cuối
     */
    void appendLog(const QString &line);

    /**
     * Đổi số liệu PC đang hiện.
     *
     * @param stats  Số liệu mới
     */
    void showPcStats(const PcStats &stats);

private:
    void updateConnection();
    void updateInfo();
    void updateUptime();
    void updateSettings();
    void updateRestarting();
    void updateScreen();
    void updateScreenImage();
    void addPages();
    void addPage(const QString &icon, Page *page);
    void openMacroPage();
    void openDiagnostics();

    Device *m_device;
    Sidebar *m_sidebar;
    QStackedWidget *m_pages;
    OverviewPage *m_overviewPage;
    Page *m_macroPage;
    MonitorPage *m_monitorPage;
    SettingsPage *m_settingsPage;
    ConfirmDialog *m_resetDialog;
    QTimer m_uptimeTimer;
};
