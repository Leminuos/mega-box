#include "MacroLayout.h"

#include <QSettings>

namespace {

const QString KeysArray = "macro/keys";
const QString SlotKey = "slot";
const QString IdKey = "id";
const QString NameKey = "name";
const QString IconKey = "icon";
const QString TypeKey = "type";
const QString ValueKey = "value";
const QString ArgumentsKey = "arguments";
const QString FolderKey = "folder";

MacroLayout sampleLayout()
{
    using Type = MacroAction::Type;

    const QString lockCommand = "rundll32.exe user32.dll,LockWorkStation";
    const QString sleepCommand =
        "Add-Type -AssemblyName System.Windows.Forms; "
        "$ok = [Windows.Forms.Application]::SetSuspendState('Suspend', $false, $false); "
        "if (-not $ok) { exit 1 }";

    MacroLayout layout;
    layout.keys = {
        MacroKey{1, "Chữ ký", MacroIcon::Text, {Type::Text, "Trân trọng, ", {}, {}}},
        MacroKey{2, "Chụp hình", MacroIcon::Screenshot, {Type::Shortcut, "Meta+Shift+S", {}, {}}},
        MacroKey{3, "Khóa PC", MacroIcon::Lock, {Type::Command, lockCommand, {}, {}}},
        MacroKey{4, "Terminal", MacroIcon::Command, {Type::OpenApp, "wt.exe", {}, {}}},
        MacroKey{5, "Ghi hình", MacroIcon::Record, {Type::Shortcut, "Meta+Alt+R", {}, {}}},
        MacroKey{6, "Ngủ PC", MacroIcon::Sleep, {Type::Command, sleepCommand, {}, {}}},
    };
    return layout;
}

std::optional<MacroKey> readKey(const QSettings &store)
{
    const int id = store.value(IdKey).toInt();
    const int icon = store.value(IconKey).toInt();
    const int type = store.value(TypeKey, -1).toInt();

    const bool isValid = id > 0 && id <= 0xFFFF
                      && icon >= int(MacroIcon::App) && icon <= int(MacroIcon::Sleep)
                      && type >= int(MacroAction::Type::OpenApp)
                      && type <= int(MacroAction::Type::Command);
    if (!isValid) return std::nullopt;

    MacroKey key;
    key.id = quint16(id);
    key.name = store.value(NameKey).toString().left(MacroKey::MaxNameLength);
    key.icon = MacroIcon(icon);
    key.action.type = MacroAction::Type(type);
    key.action.value = store.value(ValueKey).toString();
    key.action.arguments = store.value(ArgumentsKey).toString();
    key.action.folder = store.value(FolderKey).toString();
    return key;
}

} // namespace

QString macroIconName(MacroIcon icon)
{
    switch (icon) {
    case MacroIcon::App:        return "macro_app";
    case MacroIcon::Shortcut:   return "macro_shortcut";
    case MacroIcon::Text:       return "macro_text";
    case MacroIcon::Command:    return "macro_terminal";
    case MacroIcon::Screenshot: return "macro_screenshot";
    case MacroIcon::Lock:       return "macro_lock";
    case MacroIcon::Record:     return "macro_record";
    case MacroIcon::Sleep:      return "macro_sleep";
    }
    Q_UNREACHABLE_RETURN({});
}

MacroIcon defaultMacroIcon(MacroAction::Type type)
{
    switch (type) {
    case MacroAction::Type::OpenApp:  return MacroIcon::App;
    case MacroAction::Type::Shortcut: return MacroIcon::Shortcut;
    case MacroAction::Type::Text:     return MacroIcon::Text;
    case MacroAction::Type::Command:  return MacroIcon::Command;
    }
    Q_UNREACHABLE_RETURN(MacroIcon::App);
}

MacroLayout MacroLayout::load()
{
    QSettings store;
    if (!store.contains(KeysArray + "/size")) return sampleLayout();

    MacroLayout layout;
    const int count = store.beginReadArray(KeysArray);
    for (int i = 0; i < count; ++i) {
        store.setArrayIndex(i);
        const int slot = store.value(SlotKey, -1).toInt();
        if (slot < 0 || slot >= SlotCount) continue;

        const std::optional<MacroKey> key = readKey(store);
        if (key && !layout.findKey(key->id)) layout.keys[slot] = key;
    }
    store.endArray();
    return layout;
}

void MacroLayout::save() const
{
    int count = 0;
    for (const std::optional<MacroKey> &key : keys) {
        if (key) ++count;
    }

    QSettings store;
    store.remove(KeysArray);
    store.beginWriteArray(KeysArray, count);
    int index = 0;
    for (int slot = 0; slot < SlotCount; ++slot) {
        const std::optional<MacroKey> &key = keys[slot];
        if (!key) continue;

        store.setArrayIndex(index++);
        store.setValue(SlotKey, slot);
        store.setValue(IdKey, key->id);
        store.setValue(NameKey, key->name);
        store.setValue(IconKey, int(key->icon));
        store.setValue(TypeKey, int(key->action.type));
        store.setValue(ValueKey, key->action.value);
        store.setValue(ArgumentsKey, key->action.arguments);
        store.setValue(FolderKey, key->action.folder);
    }
    store.endArray();
}

std::optional<MacroKey> MacroLayout::findKey(quint16 id) const
{
    for (const std::optional<MacroKey> &key : keys) {
        if (key && key->id == id) return key;
    }
    return std::nullopt;
}

quint16 MacroLayout::nextId() const
{
    quint16 id = 1;
    while (findKey(id)) ++id;
    return id;
}

std::optional<int> MacroLayout::firstEmptySlot() const
{
    for (int slot = 0; slot < SlotCount; ++slot) {
        if (!keys[slot]) return slot;
    }
    return std::nullopt;
}
