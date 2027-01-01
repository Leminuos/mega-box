#include "NotificationService.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QIODevice>
#include <QLoggingCategory>

#include <algorithm>
#include <chrono>

#include "../protocol/ProtocolString.h"

Q_LOGGING_CATEGORY(lcNotificationService, "notifications")

using namespace std::chrono_literals;

namespace {

constexpr int MaxCount = 20;   // Box chỉ giữ chừng này thông báo
constexpr int MaxTextBytes = 255;
constexpr quint32 AllNotifications = 0;
constexpr quint8 QuietSwitch = 1 << 0;

constexpr quint32 TestId = 0xFFFFFFFF;
constexpr auto QuietCheckInterval = 1s;
constexpr QRgb RgbMask = 0x00FFFFFF;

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
    : QObject(parent), m_device(device), m_settings(NotificationSettings::load())
{
    m_quietTimer.setInterval(QuietCheckInterval);
    connect(&m_quietTimer, &QTimer::timeout, this, &NotificationService::checkQuietHours);
    connect(m_device, &Device::stateChanged, this, &NotificationService::updateConnection);
    connect(m_device, &Device::notificationClearRequested, this, &NotificationService::clear);
    connect(
        &m_monitor,
        &NotificationMonitor::changed,
        this,
        &NotificationService::updateNotifications
    );
    connect(
        &m_monitor,
        &NotificationMonitor::accessChanged,
        this,
        &NotificationService::updateAccess
    );
}

void NotificationService::start()
{
    m_isQuiet = m_settings.quietStart(QDateTime::currentDateTime()).has_value();
    m_quietTimer.start();
    m_monitor.start();
}

const NotificationSettings &NotificationService::settings() const
{
    return m_settings;
}

void NotificationService::setSettings(const NotificationSettings &settings)
{
    m_settings = settings;
    m_settings.save();
    sync();
    emit settingsChanged();
}

void NotificationService::sendTest()
{
    if (m_device->state() != Device::State::Connected) return;

    PcNotification test;
    test.id = TestId;
    test.utcSeconds = QDateTime::currentSecsSinceEpoch();
    test.app = QCoreApplication::applicationName();
    test.title = "Thông báo thử";
    test.body = "Box đã nhận được thông báo từ PC";
    m_test = test;
    sync({TestId});
}

void NotificationService::updateConnection(Device::State state)
{
    if (state != Device::State::Connected) return;

    m_isFirstSync = true;
    m_test.reset();
    sync();
}

void NotificationService::updateAccess(bool isAllowed)
{
    // Lúc mất quyền danh sách rỗng, không được coi mọi tin cũ là tin mới khi có quyền lại
    m_hasNotifications = false;
    emit accessChanged(isAllowed);
}

void NotificationService::updateNotifications(const QList<PcNotification> &notifications)
{
    // Danh sách đọc lần đầu là các tin đã có từ trước, không phải tin mới
    QSet<quint32> newIds;
    for (const PcNotification &notification : notifications) {
        if (m_hasNotifications && !hasId(m_notifications, notification.id))
            newIds.insert(notification.id);
    }
    m_notifications = notifications;
    m_hasNotifications = true;
    rememberApps();
    sync(newIds);
}

void NotificationService::rememberApps()
{
    QList<NotificationSettings::App> apps = m_settings.apps;
    for (const PcNotification &notification : std::as_const(m_notifications)) {
        const auto known = std::find_if(apps.begin(), apps.end(), [&](const auto &app) {
            return app.id == notification.appId;
        });
        if (known == apps.end()) apps.append({notification.appId, notification.app, true});
        else known->name = notification.app;
    }
    if (apps == m_settings.apps) return;

    m_settings.apps = apps;
    m_settings.save();
    emit settingsChanged();
}

void NotificationService::checkQuietHours()
{
    const bool isQuiet = m_settings.quietStart(QDateTime::currentDateTime()).has_value();
    if (isQuiet == m_isQuiet) return;

    m_isQuiet = isQuiet;
    qCInfo(lcNotificationService) << "Quiet hours" << (isQuiet ? "started" : "ended");
    sync();
}

void NotificationService::clear(quint32 id)
{
    const bool isAll = id == AllNotifications;
    if (isAll || id == TestId) {
        m_test.reset();
        sync();
    }
    if (id == TestId) return;

    // Chỉ xóa những tin được phép hiện, để không mất tin mà người dùng chưa thấy trên box
    QList<quint32> ids;
    const QList<PcNotification> allowed = allowedNotifications();
    for (const PcNotification &notification : allowed) {
        if (isAll || notification.id == id) ids.append(notification.id);
    }
    m_monitor.remove(ids);
}

QList<PcNotification> NotificationService::allowedNotifications() const
{
    const std::optional<QDateTime> quietStart =
        m_settings.quietStart(QDateTime::currentDateTime());
    QList<PcNotification> allowed;
    for (const PcNotification &notification : m_notifications) {
        const bool isHeld = quietStart
                         && notification.utcSeconds >= quietStart->toSecsSinceEpoch();
        if (!isHeld && m_settings.isAppOn(notification.appId)) allowed.append(notification);
    }
    return allowed;
}

QList<PcNotification> NotificationService::createBoxList() const
{
    QList<PcNotification> list = allowedNotifications();
    if (m_test) list.append(*m_test);
    std::stable_sort(list.begin(), list.end(), [](const auto &left, const auto &right) {
        return left.utcSeconds < right.utcSeconds;
    });
    if (list.size() > MaxCount) list.remove(0, list.size() - MaxCount);

    if (m_settings.isContentHidden) {
        for (PcNotification &notification : list) {
            notification.title.clear();
            notification.body.clear();
        }
    }
    return list;
}

void NotificationService::sync(const QSet<quint32> &newIds)
{
    if (m_device->state() != Device::State::Connected) return;

    const QList<PcNotification> list = createBoxList();
    if (m_isFirstSync) m_sent.clear();
    if (m_isFirstSync || (list.isEmpty() && !m_sent.isEmpty())) {
        sendRemove(AllNotifications);
    } else {
        for (const PcNotification &sent : std::as_const(m_sent)) {
            if (!hasId(list, sent.id)) sendRemove(sent.id);
        }
    }
    m_isFirstSync = false;

    for (const PcNotification &notification : list) {
        if (!m_sent.contains(notification))
            sendNotification(notification, !newIds.contains(notification.id));
    }
    m_sent = list;
}

void NotificationService::sendNotification(const PcNotification &notification, bool isQuiet)
{
    const quint32 color = NotificationSettings::appColor(notification.app).rgb() & RgbMask;
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << notification.id << quint32(notification.utcSeconds) << color;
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
