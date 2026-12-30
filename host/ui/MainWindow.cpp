#include "MainWindow.h"

#include <QGridLayout>
#include <QStackedWidget>

#include "../device/Device.h"
#include "Sidebar.h"
#include "TitleBar.h"
#include "pages/OverviewPage.h"
#include "pages/Page.h"

namespace {

constexpr QSize MinimumSize{960, 600};
constexpr QSize DefaultSize{1280, 800};
constexpr int FullSidebarMinWidth = 1100;

} // namespace

MainWindow::MainWindow(Device *device, QWidget *parent)
    : FramelessWindow(parent),
      m_device(device),
      m_sidebar(new Sidebar),
      m_pages(new QStackedWidget),
      m_overviewPage(new OverviewPage),
      m_macroPage(new Page("Macro")),
      m_settingsPage(new SettingsPage)
{
    setWindowTitle("Mega Box Studio");
    setMinimumSize(MinimumSize);
    resize(DefaultSize);

    auto *titleBar = new TitleBar(this);
    setTitleBar(titleBar);

    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(titleBar, 0, 0, 1, 2);
    layout->addWidget(m_sidebar, 1, 0);
    layout->addWidget(m_pages, 1, 1);

    connect(m_sidebar, &Sidebar::itemSelected, m_pages, &QStackedWidget::setCurrentIndex);
    connect(m_device, &Device::stateChanged, this, &MainWindow::updateConnection);
    addPages();
}

void MainWindow::appendLog(const QString &line)
{
    m_settingsPage->appendLog(line);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    FramelessWindow::resizeEvent(event);
    m_sidebar->setCompact(width() < FullSidebarMinWidth);
}

void MainWindow::updateConnection()
{
    const Device::State state = m_device->state();
    const QString portName = m_device->portName();
    m_sidebar->setConnection(state, portName);
    m_overviewPage->setConnection(state, portName);
    m_settingsPage->setConnection(state, portName);
}

void MainWindow::addPages()
{
    connect(m_overviewPage, &OverviewPage::macroEditRequested, this, &MainWindow::openMacroPage);
    connect(
        m_overviewPage,
        &OverviewPage::firmwareUpdateRequested,
        this,
        &MainWindow::openFirmwareSettings
    );
    connect(m_overviewPage, &OverviewPage::retryRequested, m_device, &Device::retry);
    connect(
        m_overviewPage,
        &OverviewPage::diagnosticsRequested,
        this,
        &MainWindow::openDiagnostics
    );
    connect(m_settingsPage, &SettingsPage::pingRequested, m_device, &Device::ping);

    addPage("nav_overview", m_overviewPage);
    addPage("nav_macro", m_macroPage);
    addPage("nav_home", new Page("Trang chính & Dock"));
    addPage("nav_monitor", new Page("Theo dõi PC"));
    addPage("nav_audio", new Page("Âm thanh & Media"));
    addPage("nav_notifications", new Page("Thông báo"));
    addPage("nav_power", new Page("Nguồn"));
    m_sidebar->addStretch();
    addPage("nav_settings", m_settingsPage);
}

void MainWindow::addPage(const QString &icon, Page *page)
{
    m_sidebar->addItem(icon, page->title());
    m_pages->addWidget(page);
}

void MainWindow::openMacroPage()
{
    m_sidebar->selectItem(m_pages->indexOf(m_macroPage));
}

void MainWindow::openFirmwareSettings()
{
    openSettings(SettingsPage::Section::Firmware);
}

void MainWindow::openDiagnostics()
{
    openSettings(SettingsPage::Section::Diagnostics);
}

void MainWindow::openSettings(SettingsPage::Section section)
{
    m_settingsPage->showSection(section);
    m_sidebar->selectItem(m_pages->indexOf(m_settingsPage));
}
