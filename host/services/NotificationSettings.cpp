#include "NotificationSettings.h"

#include <QSettings>

#include <algorithm>
#include <iterator>

namespace {

const QString Group = "notifications";
const QString AppsKey = "apps";
const QString AppIdKey = "id";
const QString AppNameKey = "name";
const QString AppOnKey = "on";
const QString QuietKey = "quiet";
const QString QuietFromKey = "quietFrom";
const QString QuietToKey = "quietTo";
const QString HideContentKey = "hideContent";
const QString TimeFormat = "HH:mm";

constexpr QRgb AppColors[] = {
    0x5B47A8, 0x2463A6, 0x237032, 0xC2410C, 0x0F766E, 0xA83A6B, 0x4D7C0F, 0x8A5A00,
};

QList<NotificationSettings::App> loadApps(QSettings &store)
{
    QList<NotificationSettings::App> apps;
    const int count = store.beginReadArray(AppsKey);
    for (int i = 0; i < count; ++i) {
        store.setArrayIndex(i);
        NotificationSettings::App app;
        app.id = store.value(AppIdKey).toString();
        app.name = store.value(AppNameKey).toString();
        app.isOn = store.value(AppOnKey, true).toBool();
        if (!app.id.isEmpty()) apps.append(app);
    }
    store.endArray();
    return apps;
}

} // namespace

bool NotificationSettings::App::operator==(const App &other) const
{
    return id == other.id && name == other.name && isOn == other.isOn;
}

NotificationSettings NotificationSettings::load()
{
    QSettings store;
    store.beginGroup(Group);

    NotificationSettings settings;
    settings.apps = loadApps(store);
    settings.isQuietOn = store.value(QuietKey, false).toBool();
    settings.isContentHidden = store.value(HideContentKey, false).toBool();

    const QTime from = QTime::fromString(store.value(QuietFromKey).toString(), TimeFormat);
    const QTime to = QTime::fromString(store.value(QuietToKey).toString(), TimeFormat);
    if (from.isValid() && to.isValid() && from != to) {
        settings.quietFrom = from;
        settings.quietTo = to;
    }
    return settings;
}

void NotificationSettings::save() const
{
    QSettings store;
    store.beginGroup(Group);
    store.beginWriteArray(AppsKey, int(apps.size()));
    for (qsizetype i = 0; i < apps.size(); ++i) {
        store.setArrayIndex(int(i));
        store.setValue(AppIdKey, apps[i].id);
        store.setValue(AppNameKey, apps[i].name);
        store.setValue(AppOnKey, apps[i].isOn);
    }
    store.endArray();
    store.setValue(QuietKey, isQuietOn);
    store.setValue(QuietFromKey, quietFrom.toString(TimeFormat));
    store.setValue(QuietToKey, quietTo.toString(TimeFormat));
    store.setValue(HideContentKey, isContentHidden);
}

bool NotificationSettings::isAppOn(const QString &appId) const
{
    const auto app = std::find_if(apps.begin(), apps.end(), [&appId](const App &item) {
        return item.id == appId;
    });
    return app == apps.end() || app->isOn;
}

std::optional<QDateTime> NotificationSettings::quietStart(const QDateTime &now) const
{
    if (!isQuietOn) return std::nullopt;

    const bool isAfterStart = now.time() >= quietFrom;
    const bool isBeforeEnd = now.time() < quietTo;
    const bool isOvernight = quietFrom > quietTo;
    const bool isQuiet = isOvernight ? isAfterStart || isBeforeEnd : isAfterStart && isBeforeEnd;
    if (!isQuiet) return std::nullopt;

    const QDate startDate = isAfterStart ? now.date() : now.date().addDays(-1);
    return QDateTime(startDate, quietFrom);
}

QColor NotificationSettings::appColor(const QString &appName)
{
    return QColor::fromRgb(AppColors[qChecksum(appName.toUtf8()) % std::size(AppColors)]);
}
