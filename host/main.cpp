#include <QApplication>
#include <QLoggingCategory>

#include "device/Device.h"
#include "services/LogService.h"
#include "services/PcStatsService.h"
#include "services/TimeService.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

Q_LOGGING_CATEGORY(lcApp, "app")

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Mega Box Studio");
    QApplication::setApplicationVersion(APP_VERSION);
    LogService logService;
    Theme::apply(app);

    Device device;
    TimeService timeService(&device);
    PcStatsService pcStatsService;
    MainWindow window(&device);
    QObject::connect(&logService, &LogService::lineLogged, &window, &MainWindow::appendLog);
    QObject::connect(
        &pcStatsService,
        &PcStatsService::statsChanged,
        &window,
        &MainWindow::showPcStats
    );
    window.show();

    qCInfo(lcApp) << "Mega Box Studio" << APP_VERSION << "started, Qt" << qVersion();
    device.start();
    pcStatsService.start();
    return app.exec();
}
