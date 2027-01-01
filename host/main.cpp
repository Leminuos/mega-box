#include <QApplication>
#include <QLoggingCategory>

#include "device/Device.h"
#include "services/AudioService.h"
#include "services/LogService.h"
#include "services/MacroService.h"
#include "services/MediaService.h"
#include "services/NotificationService.h"
#include "services/PcStatsService.h"
#include "services/TimeService.h"
#include "services/TransferService.h"
#include "services/WeatherService.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

Q_LOGGING_CATEGORY(lcApp, "app")

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("Mega Box");
    QApplication::setApplicationName("Mega Box Studio");
    QApplication::setApplicationVersion(APP_VERSION);
    LogService logService;
    Theme::apply(app);

    Device device;
    TimeService timeService(&device);
    TransferService transferService(&device);
    MacroService macroService(&device, &transferService);
    MediaService mediaService(&device, &transferService);
    AudioService audioService(&device);
    NotificationService notificationService(&device);
    PcStatsService pcStatsService(&device);
    WeatherService weatherService(&device);
    MainWindow window(
        &device,
        &pcStatsService,
        &macroService,
        &notificationService,
        &weatherService
    );
    QObject::connect(&logService, &LogService::lineLogged, &window, &MainWindow::appendLog);
    window.show();

    qCInfo(lcApp) << "Mega Box Studio" << APP_VERSION << "started, Qt" << qVersion();
    device.start();
    pcStatsService.start();
    notificationService.start();
    return app.exec();
}
