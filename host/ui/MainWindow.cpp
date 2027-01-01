#include "MainWindow.h"

#include <QGridLayout>
#include <QStackedWidget>

#include <chrono>

#include "../device/Device.h"
#include "../services/MacroService.h"
#include "../services/NotificationService.h"
#include "../services/PcStatsService.h"
#include "../services/WeatherService.h"
#include "Sidebar.h"
#include "TitleBar.h"
#include "pages/HomePage.h"
#include "pages/MacroPage.h"
#include "pages/MonitorPage.h"
#include "pages/NotificationPage.h"
#include "pages/OverviewPage.h"
#include "pages/Page.h"
#include "pages/SettingsPage.h"
#include "widgets/ConfirmDialog.h"
#include "widgets/IconDialog.h"
#include "widgets/ProfileDialog.h"

using namespace std::chrono_literals;

namespace {

constexpr QSize WindowSize{1080, 720};
constexpr auto UptimeInterval = 1s;

const QString ResetTitle = "Đặt lại box từ đầu?";
const QString ResetMessage = "Mọi cài đặt trên box sẽ bị xóa và không lấy lại được. "
                             "Box sẽ tự khởi động lại khi xong.";

} // namespace

MainWindow::MainWindow(
    Device *device,
    PcStatsService *pcStats,
    MacroService *macros,
    NotificationService *notifications,
    WeatherService *weather,
    QWidget *parent
)
    : FramelessWindow(parent),
      m_device(device),
      m_pcStats(pcStats),
      m_macros(macros),
      m_notifications(notifications),
      m_weather(weather),
      m_sidebar(new Sidebar),
      m_pages(new QStackedWidget),
      m_overviewPage(new OverviewPage),
      m_macroPage(new MacroPage),
      m_homePage(new HomePage),
      m_monitorPage(new MonitorPage),
      m_notificationPage(new NotificationPage),
      m_settingsPage(new SettingsPage),
      m_resetDialog(new ConfirmDialog(ResetTitle, ResetMessage, "Đặt lại")),
      m_iconDialog(new IconDialog),
      m_profileDialog(new ProfileDialog)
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
    layout->addWidget(m_resetDialog, 1, 0, 1, 2);
    layout->addWidget(m_iconDialog, 1, 0, 1, 2);
    layout->addWidget(m_profileDialog, 1, 0, 1, 2);

    connect(m_sidebar, &Sidebar::itemSelected, m_pages, &QStackedWidget::setCurrentIndex);
    connect(m_device, &Device::stateChanged, this, &MainWindow::updateConnection);
    connect(m_device, &Device::infoChanged, this, &MainWindow::updateInfo);
    connect(m_device, &Device::settingsChanged, this, &MainWindow::updateSettings);
    connect(m_device, &Device::restartingChanged, this, &MainWindow::updateRestarting);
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
    m_macroPage->setConnected(state == Device::State::Connected);
    m_notificationPage->setConnected(state == Device::State::Connected);
    if (state != Device::State::Connected) m_resetDialog->cancel();
    updateInfo();
    updateSettings();
    updateScreenImage();
}

void MainWindow::updateInfo()
{
    m_overviewPage->setInfo(m_device->info());
    m_settingsPage->setFirmwareVersion(m_device->info().firmware);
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

void MainWindow::updateRestarting()
{
    m_settingsPage->setRestarting(m_device->isRestarting());
}

void MainWindow::updateScreen()
{
    m_overviewPage->setScreen(m_device->screen());
}

void MainWindow::updateScreenImage()
{
    m_overviewPage->setScreenImage(m_device->screenImage());
}

void MainWindow::updateMonitorDevices()
{
    QStringList disks;
    for (const SystemStats::DiskUsage &disk : SystemStats::readDisks())
        disks.append(disk.name);
    m_monitorPage->setDevices(disks, SystemStats::readNetworkAdapters());
}

void MainWindow::updateMacroProfiles()
{
    m_macroPage->setProfiles(m_macros->profiles());
    updateActiveProfile();
}

void MainWindow::updateActiveProfile()
{
    const bool isPinned = m_macros->pinnedProfileId() != MacroService::NoPin;
    m_overviewPage->setMacroProfiles(
        m_macros->profiles(),
        m_macros->activeProfileId(),
        isPinned
    );
}

void MainWindow::updateNotificationSettings()
{
    m_notificationPage->setSettings(m_notifications->settings());
}

void MainWindow::connectMacroPage()
{
    connect(m_macroPage, &MacroPage::profilesApplied, m_macros, &MacroService::setProfiles);
    connect(m_macroPage, &MacroPage::testRequested, m_macros, &MacroService::testAction);
    connect(m_macros, &MacroService::actionTested, m_macroPage, &MacroPage::showTestResult);
    connect(m_macros, &MacroService::profilesChanged, this, &MainWindow::updateMacroProfiles);
    connect(
        m_macros,
        &MacroService::activeProfileChanged,
        this,
        &MainWindow::updateActiveProfile
    );
    connect(m_macroPage, &MacroPage::manageRequested, m_profileDialog, &ProfileDialog::open);
    connect(m_profileDialog, &ProfileDialog::profilesEdited, m_macroPage, &MacroPage::editProfiles);
    connect(
        m_overviewPage,
        &OverviewPage::macroProfilePicked,
        m_macros,
        &MacroService::setPinnedProfile
    );
    connect(
        m_overviewPage,
        &OverviewPage::automaticProfilePicked,
        m_macros,
        [this] { m_macros->setPinnedProfile(MacroService::NoPin); }
    );
    connect(m_macroPage, &MacroPage::iconListRequested, m_iconDialog, &IconDialog::open);
    connect(m_iconDialog, &IconDialog::iconPicked, m_macroPage, &MacroPage::setKeyIcon);
    updateMacroProfiles();
}

void MainWindow::connectNotificationPage()
{
    connect(
        m_notificationPage,
        &NotificationPage::settingsEdited,
        m_notifications,
        &NotificationService::setSettings
    );
    connect(
        m_notificationPage,
        &NotificationPage::testRequested,
        m_notifications,
        &NotificationService::sendTest
    );
    connect(
        m_notificationPage,
        &NotificationPage::accessSettingsRequested,
        &NotificationMonitor::openAccessSettings
    );
    connect(
        m_notifications,
        &NotificationService::settingsChanged,
        this,
        &MainWindow::updateNotificationSettings
    );
    connect(
        m_notifications,
        &NotificationService::accessChanged,
        m_notificationPage,
        &NotificationPage::setAccessAllowed
    );
    updateNotificationSettings();
}

void MainWindow::updateWeather()
{
    m_homePage->setWeather(m_weather->settings(), m_weather->weather(), m_weather->hasError());
}

void MainWindow::connectHomePage()
{
    connect(m_homePage, &HomePage::opened, m_weather, &WeatherService::refresh);
    connect(m_homePage, &HomePage::citySearched, m_weather, &WeatherService::searchCities);
    connect(m_homePage, &HomePage::cityPicked, m_weather, &WeatherService::setCity);
    connect(m_homePage, &HomePage::unitPicked, m_weather, &WeatherService::setFahrenheit);
    connect(m_weather, &WeatherService::citiesFound, m_homePage, &HomePage::showCities);
    connect(m_weather, &WeatherService::citySearchFailed, m_homePage, &HomePage::showSearchError);
    connect(m_weather, &WeatherService::changed, this, &MainWindow::updateWeather);
    updateWeather();
}

void MainWindow::addPages()
{
    connectMacroPage();
    connectNotificationPage();
    connectHomePage();
    connect(m_overviewPage, &OverviewPage::macroEditRequested, this, &MainWindow::openMacroPage);
    connect(m_overviewPage, &OverviewPage::screenRequested, m_device, &Device::showScreen);
    connect(
        m_overviewPage,
        &OverviewPage::visibilityChanged,
        m_device,
        &Device::setPreviewEnabled
    );
    connect(
        m_overviewPage,
        &OverviewPage::pauseRequested,
        m_pcStats,
        &PcStatsService::setPaused
    );
    connect(m_pcStats, &PcStatsService::pausedChanged, m_overviewPage, &OverviewPage::setPaused);
    connect(m_pcStats, &PcStatsService::statsChanged, m_monitorPage, &MonitorPage::setStats);
    connect(m_monitorPage, &MonitorPage::opened, this, &MainWindow::updateMonitorDevices);
    connect(
        m_monitorPage,
        &MonitorPage::settingsEdited,
        m_pcStats,
        &PcStatsService::setSettings
    );
    m_monitorPage->setSettings(m_pcStats->settings());
    connect(m_overviewPage, &OverviewPage::retryRequested, m_device, &Device::retry);
    connect(
        m_overviewPage,
        &OverviewPage::diagnosticsRequested,
        this,
        &MainWindow::openDiagnostics
    );
    connect(m_overviewPage, &OverviewPage::settingsEdited, m_device, &Device::changeSettings);
    connect(m_settingsPage, &SettingsPage::settingsEdited, m_device, &Device::changeSettings);
    connect(m_settingsPage, &SettingsPage::rebootRequested, m_device, &Device::reboot);
    connect(
        m_settingsPage,
        &SettingsPage::factoryResetRequested,
        m_resetDialog,
        &ConfirmDialog::open
    );
    connect(m_resetDialog, &ConfirmDialog::confirmed, m_device, &Device::resetToFactory);
    connect(m_settingsPage, &SettingsPage::pingRequested, m_device, &Device::ping);

    addPage("nav_overview", m_overviewPage);
    addPage("nav_macro", m_macroPage);
    addPage("nav_home", m_homePage);
    addPage("nav_monitor", m_monitorPage);
    addPage("nav_audio", new Page("Âm thanh & Media"));
    addPage("nav_notifications", m_notificationPage);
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
    m_macroPage->openProfile(m_macros->activeProfileId());
    m_sidebar->selectItem(m_pages->indexOf(m_macroPage));
}

void MainWindow::openDiagnostics()
{
    m_settingsPage->showSection(SettingsPage::Section::Diagnostics);
    m_sidebar->selectItem(m_pages->indexOf(m_settingsPage));
}
