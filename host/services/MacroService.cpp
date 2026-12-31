#include "MacroService.h"

#include <QKeySequence>
#include <QLoggingCategory>
#include <QtEndian>

#include "../device/Device.h"
#include "../platform/SystemActions.h"

Q_LOGGING_CATEGORY(lcMacro, "macro")

// Giá trị của MACRO_RESULT, xem docs/protocol.md
enum class MacroService::Result : quint8 {
    Done = 0,
    Failed = 1,
    UnknownKey = 2,
};

namespace {

// Dữ liệu mẫu khớp với bộ phím trên box, tới khi người dùng tự đặt được phím
QHash<quint16, MacroAction> sampleActions()
{
    using Type = MacroAction::Type;

    const QString lockCommand = "rundll32.exe user32.dll,LockWorkStation";
    const QString sleepCommand =
        "Add-Type -AssemblyName System.Windows.Forms; "
        "$ok = [Windows.Forms.Application]::SetSuspendState('Suspend', $false, $false); "
        "if (-not $ok) { exit 1 }";
    return {
        {1, {Type::Text, "Trân trọng, "}},
        {2, {Type::Shortcut, "Meta+Shift+S"}},
        {3, {Type::Command, lockCommand}},
        {4, {Type::OpenApp, "wt.exe"}},
        {5, {Type::Shortcut, "Meta+Alt+R"}},
        {6, {Type::Command, sleepCommand}},
    };
}

} // namespace

MacroService::MacroService(Device *device, QObject *parent)
    : QObject(parent), m_device(device), m_actions(sampleActions())
{
    connect(m_device, &Device::macroPressed, this, &MacroService::runKey);
}

void MacroService::runKey(quint16 keyId)
{
    if (!m_actions.contains(keyId)) {
        qCWarning(lcMacro) << "Key" << keyId << "has no action";
        sendResult(keyId, Result::UnknownKey);
        return;
    }

    qCInfo(lcMacro) << "Running key" << keyId;
    runAction(m_actions.value(keyId)).then(this, [this, keyId](bool isDone) {
        if (!isDone) qCWarning(lcMacro) << "Key" << keyId << "failed";
        sendResult(keyId, isDone ? Result::Done : Result::Failed);
    });
}

QFuture<bool> MacroService::runAction(const MacroAction &action)
{
    switch (action.type) {
    case MacroAction::Type::OpenApp:
        return SystemActions::openApp(action.value);
    case MacroAction::Type::Shortcut:
        return QtFuture::makeReadyValueFuture(
            SystemActions::pressShortcut(QKeySequence(action.value, QKeySequence::PortableText))
        );
    case MacroAction::Type::Text:
        return QtFuture::makeReadyValueFuture(SystemActions::typeText(action.value));
    case MacroAction::Type::Command:
        return SystemActions::runCommand(action.value);
    }
    return QtFuture::makeReadyValueFuture(false);
}

void MacroService::sendResult(quint16 keyId, Result result)
{
    QByteArray payload(sizeof(keyId), 0);
    qToLittleEndian<quint16>(keyId, payload.data());
    payload.append(char(result));
    m_device->send(MessageType::MacroResult, payload);
}
