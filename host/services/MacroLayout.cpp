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

MacroKey sampleKey(
    quint16 id,
    const QString &name,
    const QString &icon,
    const MacroAction &action
)
{
    return {id, name, MacroIcon::fromName(icon).value_or(MacroIcon()), action};
}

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
        sampleKey(1, "Chữ ký", "macro_text", {Type::Text, "Trân trọng, ", {}, {}}),
        sampleKey(2, "Chụp hình", "macro_screenshot", {Type::Shortcut, "Meta+Shift+S", {}, {}}),
        sampleKey(3, "Khóa PC", "macro_lock", {Type::Command, lockCommand, {}, {}}),
        sampleKey(4, "Terminal", "macro_terminal", {Type::OpenApp, "wt.exe", {}, {}}),
        sampleKey(5, "Ghi hình", "macro_record", {Type::Shortcut, "Meta+Alt+R", {}, {}}),
        sampleKey(6, "Ngủ PC", "macro_sleep", {Type::Command, sleepCommand, {}, {}}),
    };
    return layout;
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

} // namespace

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
        store.setValue(IconKey, key->icon.name());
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
