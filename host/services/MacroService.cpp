#include "MacroService.h"

#include <QDataStream>
#include <QKeySequence>
#include <QLoggingCategory>
#include <QSettings>

#include <chrono>

#include "../device/Device.h"
#include "../platform/RunningApps.h"
#include "../platform/SystemActions.h"
#include "TransferService.h"

Q_LOGGING_CATEGORY(lcMacro, "macro")

using namespace std::chrono_literals;

// Giá trị của MACRO_RESULT, xem docs/protocol.md
enum class MacroService::Result : quint8 {
    Done = 0,
    Failed = 1,
    UnknownKey = 2,
};

namespace {

const QString PinnedKey = "macro/pinnedProfile";

// Thấy cùng một app hai lần liền mới đổi hồ sơ, để box không nhảy khi lướt qua nhiều cửa sổ
constexpr auto AppCheckInterval = 250ms;

// Danh sách nút trong payload của SET_MACRO_PAGE, bắt đầu bằng số nút
QByteArray encodeKeys(const MacroLayout::Page &page)
{
    quint8 keyCount = 0;
    QByteArray keyData;
    QDataStream keyStream(&keyData, QIODevice::WriteOnly);
    keyStream.setByteOrder(QDataStream::LittleEndian);
    for (int slot = 0; slot < MacroLayout::SlotCount; ++slot) {
        const std::optional<MacroKey> &key = page[slot];
        if (!key) continue;

        const QByteArray name = key->name.toUtf8();
        keyStream << quint8(slot) << key->id << key->icon.id() << quint8(name.size());
        keyStream.writeRawData(name.constData(), int(name.size()));
        ++keyCount;
    }

    return char(keyCount) + keyData;
}

} // namespace

MacroService::MacroService(Device *device, TransferService *transfers, QObject *parent)
    : QObject(parent),
      m_device(device),
      m_transfers(transfers),
      m_profiles(MacroProfiles::load()),
      m_pinnedId(QSettings().value(PinnedKey, NoPin).toInt())
{
    connect(m_device, &Device::macroPressed, this, &MacroService::runKey);
    connect(m_device, &Device::stateChanged, this, &MacroService::updateConnection);
    connect(m_device, &Device::objectRequested, this, &MacroService::sendIcon);
    connect(&m_appTimer, &QTimer::timeout, this, &MacroService::checkForegroundApp);
    m_appTimer.setInterval(AppCheckInterval);
    updateActiveProfile();
}

const MacroProfiles &MacroService::profiles() const
{
    return m_profiles;
}

void MacroService::setProfiles(const MacroProfiles &profiles)
{
    m_profiles = profiles;
    m_profiles.save();
    updateActiveProfile();
    sendProfiles();
    emit profilesChanged();
}

int MacroService::activeProfileId() const
{
    return m_activeId;
}

int MacroService::pinnedProfileId() const
{
    return m_pinnedId;
}

void MacroService::setPinnedProfile(int id)
{
    m_pinnedId = id;
    QSettings().setValue(PinnedKey, id);
    if (updateActiveProfile()) sendProfile(m_activeId);
    emit activeProfileChanged();
}

void MacroService::testAction(const MacroAction &action)
{
    qCInfo(lcMacro) << "Testing an action";
    runAction(action).then(this, [this](bool isDone) { emit actionTested(isDone); });
}

void MacroService::updateConnection()
{
    if (m_device->state() != Device::State::Connected) {
        m_appTimer.stop();
        return;
    }
    sendProfiles();
    m_appTimer.start();
}

void MacroService::checkForegroundApp()
{
    const QString app = RunningApps::foreground();
    const bool isSteady = app == m_seenApp;
    m_seenApp = app;
    if (app.isEmpty() || !isSteady || app == m_currentApp) return;

    m_currentApp = app;
    if (!updateActiveProfile()) return;

    sendProfile(m_activeId);
    emit activeProfileChanged();
}

bool MacroService::updateActiveProfile()
{
    const bool isPinned = m_profiles.items.at(m_profiles.indexOf(m_pinnedId)).id == m_pinnedId;
    if (!isPinned) m_pinnedId = NoPin;

    const int id = isPinned ? m_pinnedId : m_profiles.idForApp(m_currentApp);
    if (id == m_activeId) return false;

    m_activeId = id;
    qCInfo(lcMacro) << "Using profile" << id;
    return true;
}

void MacroService::sendProfiles()
{
    // Hồ sơ Mặc định luôn được gửi để box có bản mới nhất cho lúc không có app
    sendProfile(MacroProfiles::DefaultId);
    if (m_activeId != MacroProfiles::DefaultId) sendProfile(m_activeId);
}

void MacroService::sendProfile(int id)
{
    const MacroLayout &layout = m_profiles.items.at(m_profiles.indexOf(id)).layout;
    const bool isSaved = id == MacroProfiles::DefaultId;
    ++m_layoutId;

    for (int page = 0; page < layout.pages.size(); ++page) {
        QByteArray payload;
        QDataStream stream(&payload, QIODevice::WriteOnly);
        stream.setByteOrder(QDataStream::LittleEndian);
        stream << m_layoutId << quint8(page) << quint8(layout.pages.size()) << quint8(isSaved);
        m_device->sendRequest(
            MessageType::SetMacroPage,
            payload + encodeKeys(layout.pages.at(page))
        );
    }
}

void MacroService::sendIcon(quint8 kind, quint32 iconId)
{
    if (kind != quint8(TransferService::Kind::MacroIcon)) return;

    const std::optional<MacroIcon> icon = m_profiles.findIcon(iconId);
    if (!icon) {
        qCWarning(lcMacro) << "Box asked for unknown icon" << Qt::hex << iconId;
        return;
    }
    m_transfers->sendObject(TransferService::Kind::MacroIcon, icon->pixels());
}

void MacroService::runKey(quint16 keyId)
{
    const std::optional<MacroKey> key = m_profiles.findKey(keyId);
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
