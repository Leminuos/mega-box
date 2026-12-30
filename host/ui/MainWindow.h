#pragma once

#include "FramelessWindow.h"
#include "pages/SettingsPage.h"

class Device;
class OverviewPage;
class Page;
class QStackedWidget;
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

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void updateConnection();
    void addPages();
    void addPage(const QString &icon, Page *page);
    void openMacroPage();
    void openFirmwareSettings();
    void openDiagnostics();
    void openSettings(SettingsPage::Section section);

    Device *m_device;
    Sidebar *m_sidebar;
    QStackedWidget *m_pages;
    OverviewPage *m_overviewPage;
    Page *m_macroPage;
    SettingsPage *m_settingsPage;
};
