#include "MainWindow.h"

#include <QGridLayout>
#include <QStackedWidget>

#include <chrono>

#include "../device/Device.h"
#include "Sidebar.h"
#include "TitleBar.h"
#include "pages/OverviewPage.h"
#include "pages/Page.h"
#include "pages/SettingsPage.h"

using namespace std::chrono_literals;

namespace {

constexpr QSize WindowSize{1080, 720};
constexpr auto UptimeInterval = 1s;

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
    setWindowFlag(Qt::WindowMaximizeButtonHint, false);
    setFixedSize(WindowSize);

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
    connect(m_device, &Device::infoChanged, this, &MainWindow::updateInfo);
    connect(m_device, &Device::settingsChanged, this, &MainWindow::updateSettings);
    connect(m_device, &Device::screenChanged, this, &MainWindow::updateScreen);
    connect(m_device, &Device::screenImageChanged, this, &MainWindow::updateScreenImage);
    connect(&m_uptimeTimer, &QTimer::timeout, this, &MainWindow::updateUptime);
    m_uptimeTimer.start(UptimeInterval);
    addPages();
}

void MainWindow::appendLog(const QString &line)
{
    m_settingsPage->appendLog(line);
}

void MainWindow::updateConnection()
{
    const Device::State state = m_device->state();
    const QString portName = m_device->portName();
    m_sidebar->setConnection(state, portName);
    m_overviewPage->setConnection(state, portName);
    m_settingsPage->setConnection(state, portName);
    updateInfo();
    updateSettings();
    updateScreenImage();
}

void MainWindow::updateInfo()
{
    m_overviewPage->setInfo(m_device->info());
    updateUptime();
}

void MainWindow::updateUptime()
{
    m_overviewPage->setUptime(m_device->uptimeSeconds());
}

void MainWindow::updateSettings()
{
    const std::optional<BoxSettings> settings = m_device->settings();
    if (settings) m_overviewPage->setSettings(*settings);
    m_settingsPage->setSettings(settings, m_device->isSettingsSaved());
}

void MainWindow::updateScreen()
{
    m_overviewPage->setScreen(m_device->screen());
}

void MainWindow::updateScreenImage()
{
    m_overviewPage->setScreenImage(m_device->screenImage());
}

void MainWindow::addPages()
{
    connect(m_overviewPage, &OverviewPage::macroEditRequested, this, &MainWindow::openMacroPage);
    connect(m_overviewPage, &OverviewPage::screenRequested, m_device, &Device::showScreen);
    connect(
        m_overviewPage,
        &OverviewPage::visibilityChanged,
        m_device,
        &Device::setPreviewEnabled
    );
    connect(m_overviewPage, &OverviewPage::retryRequested, m_device, &Device::retry);
    connect(
        m_overviewPage,
        &OverviewPage::diagnosticsRequested,
        this,
        &MainWindow::openDiagnostics
    );
    connect(m_overviewPage, &OverviewPage::settingsEdited, m_device, &Device::changeSettings);
    connect(m_settingsPage, &SettingsPage::settingsEdited, m_device, &Device::changeSettings);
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

void MainWindow::openDiagnostics()
{
    m_settingsPage->showSection(SettingsPage::Section::Diagnostics);
    m_sidebar->selectItem(m_pages->indexOf(m_settingsPage));
}
