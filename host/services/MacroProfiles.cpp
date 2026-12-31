#include "MacroProfiles.h"

#include <QSet>
#include <QSettings>

#include <algorithm>

namespace {

const QString ProfilesArray = "macro/profiles";
const QString LegacyKeysArray = "macro/keys";   // Bản chưa có hồ sơ lưu một trang ở đây
const QString KeysArray = "keys";
const QString ProfileIdKey = "profileId";
const QString AppKey = "app";
const QString PageCountKey = "pageCount";
const QString PageKey = "page";
const QString SlotKey = "slot";
const QString IdKey = "id";
const QString NameKey = "name";
const QString IconKey = "icon";
const QString TypeKey = "type";
const QString ValueKey = "value";
const QString ArgumentsKey = "arguments";
const QString FolderKey = "folder";

MacroKey sampleKey(
    quint16 id,
    const QString &name,
    const QString &icon,
    const MacroAction &action
)
{
    return {id, name, MacroIcon::fromName(icon).value_or(MacroIcon()), action};
}

MacroLayout::Page samplePage()
{
    using Type = MacroAction::Type;

    const QString lockCommand = "rundll32.exe user32.dll,LockWorkStation";
    const QString sleepCommand =
        "Add-Type -AssemblyName System.Windows.Forms; "
        "$ok = [Windows.Forms.Application]::SetSuspendState('Suspend', $false, $false); "
        "if (-not $ok) { exit 1 }";

    return {
        sampleKey(1, "Chữ ký", "macro_text", {Type::Text, "Trân trọng, ", {}, {}}),
        sampleKey(2, "Chụp hình", "macro_screenshot", {Type::Shortcut, "Meta+Shift+S", {}, {}}),
        sampleKey(3, "Khóa PC", "macro_lock", {Type::Command, lockCommand, {}, {}}),
        sampleKey(4, "Terminal", "macro_terminal", {Type::OpenApp, "wt.exe", {}, {}}),
        sampleKey(5, "Ghi hình", "macro_record", {Type::Shortcut, "Meta+Alt+R", {}, {}}),
        sampleKey(6, "Ngủ PC", "macro_sleep", {Type::Command, sleepCommand, {}, {}}),
    };
}

std::optional<MacroKey> readKey(const QSettings &store)
{
    const int id = store.value(IdKey).toInt();
    const int type = store.value(TypeKey, -1).toInt();

    const bool isValid = id > 0 && id <= 0xFFFF
                      && type >= int(MacroAction::Type::OpenApp)
                      && type <= int(MacroAction::Type::Command);
    if (!isValid) return std::nullopt;

    MacroKey key;
    key.id = quint16(id);
    key.name = store.value(NameKey).toString().left(MacroKey::MaxNameLength);
    key.action.type = MacroAction::Type(type);
    key.icon = MacroIcon::fromName(store.value(IconKey).toString())
                   .value_or(MacroIcon::forAction(key.action.type));
    key.action.value = store.value(ValueKey).toString();
    key.action.arguments = store.value(ArgumentsKey).toString();
    key.action.folder = store.value(FolderKey).toString();
    return key;
}

void writeKey(QSettings &store, const MacroKey &key)
{
    store.setValue(IdKey, key.id);
    store.setValue(NameKey, key.name);
    store.setValue(IconKey, key.icon.name());
    store.setValue(TypeKey, int(key.action.type));
    store.setValue(ValueKey, key.action.value);
    store.setValue(ArgumentsKey, key.action.arguments);
    store.setValue(FolderKey, key.action.folder);
}

void readLayout(QSettings &store, const QString &array, MacroLayout &layout, QSet<int> &usedIds)
{
    const int count = store.beginReadArray(array);
    for (int i = 0; i < count; ++i) {
        store.setArrayIndex(i);
        const int page = store.value(PageKey, 0).toInt();
        const int slot = store.value(SlotKey, -1).toInt();
        const std::optional<MacroKey> key = readKey(store);

        const bool isValid = key
                          && page >= 0 && page < layout.pages.size()
                          && slot >= 0 && slot < MacroLayout::SlotCount
                          && !usedIds.contains(key->id);
        if (!isValid) continue;

        layout.pages[page][slot] = key;
        usedIds.insert(key->id);
    }
    store.endArray();
}

void writeLayout(QSettings &store, const MacroLayout &layout)
{
    store.beginWriteArray(KeysArray);
    int index = 0;
    for (int page = 0; page < layout.pages.size(); ++page) {
        for (int slot = 0; slot < MacroLayout::SlotCount; ++slot) {
            const std::optional<MacroKey> &key = layout.pages.at(page)[slot];
            if (!key) continue;

            store.setArrayIndex(index++);
            store.setValue(PageKey, page);
            store.setValue(SlotKey, slot);
            writeKey(store, *key);
        }
    }
    store.endArray();
}

int countLayoutChanges(const MacroLayout &first, const MacroLayout &second)
{
    const int common = int(qMin(first.pages.size(), second.pages.size()));
    int count = int(qMax(first.pages.size(), second.pages.size())) - common;
    for (int page = 0; page < common; ++page) {
        for (int slot = 0; slot < MacroLayout::SlotCount; ++slot) {
            if (!(first.pages.at(page)[slot] == second.pages.at(page)[slot])) ++count;
        }
    }
    return count;
}

} // namespace

MacroProfiles MacroProfiles::load()
{
    QSettings store;
    MacroProfiles profiles;
    QSet<int> usedKeyIds;
    if (!store.contains(ProfilesArray + "/size")) {
        MacroLayout &layout = profiles.items.first().layout;
        if (store.contains(LegacyKeysArray + "/size"))
            readLayout(store, LegacyKeysArray, layout, usedKeyIds);
        else
            layout.pages.first() = samplePage();
        return profiles;
    }

    const int count = store.beginReadArray(ProfilesArray);
    for (int i = 0; i < count; ++i) {
        store.setArrayIndex(i);
        const int id = store.value(ProfileIdKey).toInt();
        const bool isDefault = id == DefaultId;
        const bool isRepeated = !isDefault && profiles.indexOf(id) != 0;
        if (id <= 0 || isRepeated) continue;

        MacroProfile profile = profiles.items.first();
        if (!isDefault) {
            profile.id = id;
            profile.name = store.value(NameKey).toString().left(MacroProfile::MaxNameLength);
            profile.app = store.value(AppKey).toString();
        }
        const int pageCount = qBound(1, store.value(PageCountKey).toInt(), MacroLayout::MaxPages);
        profile.layout.pages = QList<MacroLayout::Page>(pageCount);
        readLayout(store, KeysArray, profile.layout, usedKeyIds);

        if (isDefault) profiles.items.first() = profile;
        else profiles.items.append(profile);
    }
    store.endArray();
    return profiles;
}

void MacroProfiles::save() const
{
    QSettings store;
    store.remove(ProfilesArray);
    store.beginWriteArray(ProfilesArray, int(items.size()));
    for (int i = 0; i < items.size(); ++i) {
        const MacroProfile &profile = items.at(i);
        store.setArrayIndex(i);
        store.setValue(ProfileIdKey, profile.id);
        store.setValue(NameKey, profile.name);
        store.setValue(AppKey, profile.app);
        store.setValue(PageCountKey, int(profile.layout.pages.size()));
        writeLayout(store, profile.layout);
    }
    store.endArray();
    store.remove(LegacyKeysArray);
}

int MacroProfiles::indexOf(int id) const
{
    for (int i = 0; i < items.size(); ++i) {
        if (items.at(i).id == id) return i;
    }
    return 0;
}

int MacroProfiles::idForApp(const QString &app) const
{
    for (const MacroProfile &profile : items) {
        const bool isSame = profile.app.compare(app, Qt::CaseInsensitive) == 0;
        if (!profile.app.isEmpty() && isSame) return profile.id;
    }
    return DefaultId;
}

QStringList MacroProfiles::names() const
{
    QStringList names;
    for (const MacroProfile &profile : items)
        names.append(profile.name);
    return names;
}

std::optional<MacroKey> MacroProfiles::findKey(quint16 id) const
{
    for (const MacroProfile &profile : items) {
        const std::optional<MacroKey> key = profile.layout.findKey(id);
        if (key) return key;
    }
    return std::nullopt;
}

std::optional<MacroIcon> MacroProfiles::findIcon(quint32 id) const
{
    for (const MacroProfile &profile : items) {
        for (const MacroLayout::Page &page : profile.layout.pages) {
            for (const std::optional<MacroKey> &key : page) {
                if (key && key->icon.id() == id) return key->icon;
            }
        }
    }
    return std::nullopt;
}

quint16 MacroProfiles::nextKeyId() const
{
    quint16 id = 1;
    while (findKey(id)) ++id;
    return id;
}

int MacroProfiles::add(const QString &name, MacroLayout layout)
{
    int id = DefaultId;
    for (const MacroProfile &profile : items)
        id = qMax(id, profile.id);
    ++id;

    quint16 keyId = nextKeyId();
    for (MacroLayout::Page &page : layout.pages) {
        for (std::optional<MacroKey> &key : page) {
            if (!key) continue;

            key->id = keyId++;
            while (findKey(keyId)) ++keyId;
        }
    }
    items.append({id, name, {}, layout});
    return id;
}

int MacroProfiles::countChanges(const MacroProfiles &other) const
{
    int count = 0;
    int commonCount = 0;
    for (const MacroProfile &profile : items) {
        const MacroProfile &match = other.items.at(other.indexOf(profile.id));
        if (match.id != profile.id) {
            ++count;
            continue;
        }

        ++commonCount;
        if (match.name != profile.name) ++count;
        if (match.app != profile.app) ++count;
        count += countLayoutChanges(profile.layout, match.layout);
    }
    return count + int(other.items.size()) - commonCount;
}
