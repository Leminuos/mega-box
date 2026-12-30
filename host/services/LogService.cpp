#include "LogService.h"

#include <QTime>

namespace {

constexpr int CategoryWidth = 10;

LogService *instance = nullptr;
QtMessageHandler previousHandler = nullptr;

void handleMessage(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    previousHandler(type, context, message);
    if (type == QtDebugMsg) return;

    const QString time = QTime::currentTime().toString("HH:mm:ss");
    const QString category = QString(context.category).leftJustified(CategoryWidth);
    const QString line = time + "  " + category + message;

    // Log có thể được ghi từ luồng khác hoặc giữa lúc đang vẽ
    QMetaObject::invokeMethod(
        instance,
        [line] { emit instance->lineLogged(line); },
        Qt::QueuedConnection
    );
}

} // namespace

LogService::LogService(QObject *parent) : QObject(parent)
{
    instance = this;
    previousHandler = qInstallMessageHandler(handleMessage);
}

LogService::~LogService()
{
    qInstallMessageHandler(previousHandler);
}
