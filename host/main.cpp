#include <QApplication>
#include <QLoggingCategory>

#include "ui/MainWindow.h"
#include "ui/Theme.h"

Q_LOGGING_CATEGORY(lcApp, "app")

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Mega Box Studio");
    QApplication::setApplicationVersion(APP_VERSION);
    Theme::apply(app);

    MainWindow window;
    window.show();

    qCInfo(lcApp) << "Mega Box Studio" << APP_VERSION << "started, Qt" << qVersion();
    return app.exec();
}
