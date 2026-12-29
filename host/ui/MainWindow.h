#pragma once

#include "FramelessWindow.h"

class Page;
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
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void addPages();
    void addPage(const QString &icon, Page *page);
    void openMacroPage();
    void openFirmwareSettings();

    Sidebar *m_sidebar;
    QStackedWidget *m_pages;
    Page *m_macroPage;
    SettingsPage *m_settingsPage;
};
