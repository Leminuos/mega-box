#include "NotificationService.h"

#include <QDataStream>
#include <QLoggingCategory>

#include <algorithm>
#include <iterator>

#include "../protocol/ProtocolString.h"

Q_LOGGING_CATEGORY(lcNotificationService, "notifications")

namespace {

constexpr int MaxCount = 20;   // Box chỉ giữ chừng này thông báo
constexpr int MaxTextBytes = 255;
constexpr quint32 AllNotifications = 0;
constexpr quint8 QuietSwitch = 1 << 0;

constexpr quint32 AppColors[] = {
    0x5B47A8, 0x2463A6, 0x237032, 0xC2410C, 0x0F766E, 0xA83A6B, 0x4D7C0F, 0x8A5A00,
};

quint32 appColor(const QString &app)
{
    return AppColors[qChecksum(app.toUtf8()) % std::size(AppColors)];
}

// Font trên box không có emoji, để nguyên thì hiện thành ô vuông
bool isEmoji(QChar character)
{
    constexpr char16_t ZeroWidthJoiner = 0x200D;
    constexpr char16_t FirstSymbol = 0x2000;
    return character.isSurrogate()
        || character == QChar(ZeroWidthJoiner)
        || character.category() == QChar::Mark_Enclosing
        || (character >= QChar(0xFE00) && character <= QChar(0xFE0F))
        || (character >= QChar(FirstSymbol) && character.category() == QChar::Symbol_Other);
}

QByteArray toBoxText(QString text)
{
    text.removeIf(isEmoji);
    return toProtocolString(text.simplified(), MaxTextBytes);
}

bool hasId(const QList<PcNotification> &notifications, quint32 id)
{
    return std::any_of(notifications.begin(), notifications.end(), [id](const auto &notification) {
        return notification.id == id;
    });
}

} // namespace

NotificationService::NotificationService(Device *device, QObject *parent)
    : QObject(parent), m_device(device), m_monitor(MaxCount)
{
    connect(m_device, &Device::stateChanged, this, &NotificationService::updateConnection);
    connect(
        m_device,
        &Device::notificationClearRequested,
        &m_monitor,
        &NotificationMonitor::remove
    );
    connect(&m_monitor, &NotificationMonitor::changed, this, &NotificationService::sendChanges);
}

void NotificationService::updateConnection(Device::State state)
{
    if (state != Device::State::Connected) {
        m_monitor.stop();
        return;
    }
    m_isFirstSend = true;
    m_monitor.start();
}

void NotificationService::sendChanges(const QList<PcNotification> &notifications)
{
    const bool isFirstSend = m_isFirstSend;
    m_isFirstSend = false;
    if (isFirstSend) m_sent.clear();

    if (isFirstSend || notifications.isEmpty()) {
        sendRemove(AllNotifications);
    } else {
        for (const PcNotification &sent : std::as_const(m_sent)) {
            if (!hasId(notifications, sent.id)) sendRemove(sent.id);
        }
    }

    for (const PcNotification &notification : notifications) {
        if (!m_sent.contains(notification)) sendNotification(notification, isFirstSend);
    }
    m_sent = notifications;
    if (isFirstSend) qCInfo(lcNotificationService) << "Sent" << m_sent.size() << "notifications";
}

void NotificationService::sendNotification(const PcNotification &notification, bool isQuiet)
{
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << notification.id << quint32(notification.utcSeconds) << appColor(notification.app);
    stream << quint8(isQuiet ? QuietSwitch : 0);
    payload += toBoxText(notification.app);
    payload += toBoxText(notification.title);
    payload += toBoxText(notification.body);
    m_device->send(MessageType::Notification, payload);
    if (!isQuiet) qCInfo(lcNotificationService) << "New notification from" << notification.app;
}

void NotificationService::sendRemove(quint32 id)
{
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << id;
    m_device->send(MessageType::NotificationRemove, payload);
}
