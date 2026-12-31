#include "MacroService.h"

#include <QDataStream>
#include <QKeySequence>
#include <QLoggingCategory>

#include "../device/Device.h"
#include "../platform/SystemActions.h"
#include "TransferService.h"

Q_LOGGING_CATEGORY(lcMacro, "macro")

// Giá trị của MACRO_RESULT, xem docs/protocol.md
enum class MacroService::Result : quint8 {
    Done = 0,
    Failed = 1,
    UnknownKey = 2,
};

namespace {

// Payload của SET_MACRO_PAGE, box hiện có một trang
QByteArray encodeLayout(const MacroLayout &layout, quint16 layoutId)
{
    constexpr quint8 Page = 0;
    constexpr quint8 PageCount = 1;
    constexpr quint8 IsSaved = 1;

    quint8 keyCount = 0;
    QByteArray keyData;
    QDataStream keyStream(&keyData, QIODevice::WriteOnly);
    keyStream.setByteOrder(QDataStream::LittleEndian);
    for (int slot = 0; slot < MacroLayout::SlotCount; ++slot) {
        const std::optional<MacroKey> &key = layout.keys[slot];
        if (!key) continue;

        const QByteArray name = key->name.toUtf8();
        keyStream << quint8(slot) << key->id << key->icon.id() << quint8(name.size());
        keyStream.writeRawData(name.constData(), int(name.size()));
        ++keyCount;
    }

    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << layoutId << Page << PageCount << IsSaved << keyCount;
    return payload + keyData;
}

} // namespace

MacroService::MacroService(Device *device, TransferService *transfers, QObject *parent)
    : QObject(parent),
      m_device(device),
      m_transfers(transfers),
      m_layout(MacroLayout::load())
{
    connect(m_device, &Device::macroPressed, this, &MacroService::runKey);
    connect(m_device, &Device::stateChanged, this, &MacroService::updateConnection);
    connect(m_device, &Device::objectRequested, this, &MacroService::sendIcon);
}

const MacroLayout &MacroService::layout() const
{
    return m_layout;
}

void MacroService::setLayout(const MacroLayout &layout)
{
    m_layout = layout;
    m_layout.save();
    sendLayout();
    emit layoutChanged();
}

void MacroService::testAction(const MacroAction &action)
{
    qCInfo(lcMacro) << "Testing an action";
    runAction(action).then(this, [this](bool isDone) { emit actionTested(isDone); });
}

void MacroService::updateConnection()
{
    if (m_device->state() == Device::State::Connected) sendLayout();
}

void MacroService::sendLayout()
{
    m_device->sendRequest(MessageType::SetMacroPage, encodeLayout(m_layout, ++m_layoutId));
}

void MacroService::sendIcon(quint8 kind, quint32 iconId)
{
    if (kind != quint8(TransferService::Kind::MacroIcon)) return;

    for (const std::optional<MacroKey> &key : m_layout.keys) {
        if (!key || key->icon.id() != iconId) continue;

        m_transfers->sendObject(TransferService::Kind::MacroIcon, key->icon.pixels());
        return;
    }
    qCWarning(lcMacro) << "Box asked for unknown icon" << Qt::hex << iconId;
}

void MacroService::runKey(quint16 keyId)
{
    const std::optional<MacroKey> key = m_layout.findKey(keyId);
    if (!key) {
        qCWarning(lcMacro) << "Key" << keyId << "has no action";
        sendResult(keyId, Result::UnknownKey);
        return;
    }

    qCInfo(lcMacro) << "Running key" << keyId;
    runAction(key->action).then(this, [this, keyId](bool isDone) {
        if (!isDone) qCWarning(lcMacro) << "Key" << keyId << "failed";
        sendResult(keyId, isDone ? Result::Done : Result::Failed);
    });
}

QFuture<bool> MacroService::runAction(const MacroAction &action)
{
    switch (action.type) {
    case MacroAction::Type::OpenApp:
        return SystemActions::openApp(action.value, action.arguments);
    case MacroAction::Type::Shortcut:
        return QtFuture::makeReadyValueFuture(
            SystemActions::pressShortcut(QKeySequence(action.value, QKeySequence::PortableText))
        );
    case MacroAction::Type::Text:
        return QtFuture::makeReadyValueFuture(SystemActions::typeText(action.value));
    case MacroAction::Type::Command:
        return SystemActions::runCommand(action.value, action.folder);
    }
    return QtFuture::makeReadyValueFuture(false);
}

void MacroService::sendResult(quint16 keyId, Result result)
{
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << keyId << quint8(result);
    m_device->send(MessageType::MacroResult, payload);
}
