#include "SystemActions.h"

#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <wtsapi32.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QList>
#include <QLoggingCategory>
#include <QProcess>
#include <QPromise>
#include <QThreadPool>

#include <memory>

Q_LOGGING_CATEGORY(lcActions, "actions")

static const wchar_t *toWide(const QString &text)
{
    return reinterpret_cast<const wchar_t *>(text.utf16());
}

// WTSSessionInfoEx và WTS_SESSIONSTATE_LOCK, header của MinGW chưa có
static const auto sessionInfoClass = WTS_INFO_CLASS(25);
static const LONG sessionLockedFlag = 0;

// Phần đầu của WTSINFOEXW, dữ liệu sau level nằm ở địa chỉ chia hết cho 8
struct SessionInfo {
    DWORD level;
    alignas(8) ULONG sessionId;
    WTS_CONNECTSTATE_CLASS connectState;
    LONG flags;
};

static bool isSessionLocked()
{
    LPWSTR buffer = nullptr;
    DWORD size = 0;
    const BOOL isRead = WTSQuerySessionInformationW(
        WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION, sessionInfoClass, &buffer, &size
    );
    if (!isRead) return false;

    const auto *info = reinterpret_cast<const SessionInfo *>(buffer);
    const bool isLocked = info->flags == sessionLockedFlag;
    WTSFreeMemory(buffer);
    return isLocked;
}

static bool sendInputs(QList<INPUT> &inputs)
{
    // SendInput vẫn báo thành công khi PC đang khóa, dù không app nào nhận được phím
    if (isSessionLocked()) {
        qCWarning(lcActions) << "Cannot send keys, the PC is locked";
        return false;
    }

    const UINT count = UINT(inputs.size());
    return SendInput(count, inputs.data(), sizeof(INPUT)) == count;
}

// Các phím này cần cờ riêng, không có cờ thì Windows hiểu là phím trên bàn phím số
static bool isExtendedKey(WORD key)
{
    switch (key) {
    case VK_LEFT:
    case VK_RIGHT:
    case VK_UP:
    case VK_DOWN:
    case VK_HOME:
    case VK_END:
    case VK_PRIOR:
    case VK_NEXT:
    case VK_INSERT:
    case VK_DELETE:
    case VK_SNAPSHOT:
    case VK_LWIN:
        return true;
    default:
        return key >= VK_VOLUME_MUTE && key <= VK_MEDIA_PLAY_PAUSE;
    }
}

static INPUT keyInput(WORD key, bool isDown)
{
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = key;
    input.ki.wScan = WORD(MapVirtualKeyW(key, MAPVK_VK_TO_VSC));
    if (isExtendedKey(key)) input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    if (!isDown) input.ki.dwFlags |= KEYEVENTF_KEYUP;
    return input;
}

static INPUT characterInput(QChar character, bool isDown)
{
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wScan = character.unicode();
    input.ki.dwFlags = KEYEVENTF_UNICODE;
    if (!isDown) input.ki.dwFlags |= KEYEVENTF_KEYUP;
    return input;
}

// Trả về 0 khi không có phím tương ứng
static WORD toVirtualKey(Qt::Key key)
{
    static const QHash<Qt::Key, WORD> specialKeys{
        {Qt::Key_Escape, VK_ESCAPE},
        {Qt::Key_Tab, VK_TAB},
        {Qt::Key_Backspace, VK_BACK},
        {Qt::Key_Return, VK_RETURN},
        {Qt::Key_Enter, VK_RETURN},
        {Qt::Key_Insert, VK_INSERT},
        {Qt::Key_Delete, VK_DELETE},
        {Qt::Key_Pause, VK_PAUSE},
        {Qt::Key_Print, VK_SNAPSHOT},
        {Qt::Key_Home, VK_HOME},
        {Qt::Key_End, VK_END},
        {Qt::Key_Left, VK_LEFT},
        {Qt::Key_Up, VK_UP},
        {Qt::Key_Right, VK_RIGHT},
        {Qt::Key_Down, VK_DOWN},
        {Qt::Key_PageUp, VK_PRIOR},
        {Qt::Key_PageDown, VK_NEXT},
        {Qt::Key_Space, VK_SPACE},
        {Qt::Key_VolumeMute, VK_VOLUME_MUTE},
        {Qt::Key_VolumeDown, VK_VOLUME_DOWN},
        {Qt::Key_VolumeUp, VK_VOLUME_UP},
        {Qt::Key_MediaPlay, VK_MEDIA_PLAY_PAUSE},
        {Qt::Key_MediaNext, VK_MEDIA_NEXT_TRACK},
        {Qt::Key_MediaPrevious, VK_MEDIA_PREV_TRACK},
        {Qt::Key_MediaStop, VK_MEDIA_STOP},
    };

    if (specialKeys.contains(key)) return specialKeys.value(key);
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24) return WORD(VK_F1 + (key - Qt::Key_F1));
    if (key > 0x7F) return 0;

    const SHORT scanned = VkKeyScanW(wchar_t(key));
    return scanned == -1 ? 0 : LOBYTE(scanned);
}

static bool openWithShell(const QString &target, const QString &arguments)
{
    const QFileInfo file(target);
    const QString folder = file.isAbsolute() ? file.absolutePath() : QDir::homePath();
    const QString nativeFolder = QDir::toNativeSeparators(folder);

    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpFile = toWide(target);
    info.lpParameters = toWide(arguments);
    info.lpDirectory = toWide(nativeFolder);
    info.nShow = SW_SHOWNORMAL;
    if (ShellExecuteExW(&info)) return true;

    const DWORD error = GetLastError();
    qCWarning(lcActions) << "Cannot open" << target << "-"
                         << qPrintable(qt_error_string(int(error)));
    return false;
}

QFuture<bool> SystemActions::openApp(const QString &target, const QString &arguments)
{
    // Windows chỉ cho app mới hiện lên trước nếu app gọi nó vừa có thao tác nhập
    INPUT emptyInput{};
    emptyInput.type = INPUT_MOUSE;
    SendInput(1, &emptyInput, sizeof(INPUT));

    // Có thể phải chờ người dùng trả lời hộp thoại cấp quyền nên chạy ở luồng khác
    const auto promise = std::make_shared<QPromise<bool>>();
    promise->start();
    QThreadPool::globalInstance()->start([promise, target, arguments] {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        promise->addResult(openWithShell(target, arguments));
        if (SUCCEEDED(com)) CoUninitialize();
        promise->finish();
    });
    return promise->future();
}

bool SystemActions::pressShortcut(const QKeySequence &shortcut)
{
    if (shortcut.isEmpty()) return false;

    const QKeyCombination combination = shortcut[0];
    const WORD mainKey = toVirtualKey(combination.key());
    if (mainKey == 0) return false;

    const Qt::KeyboardModifiers modifiers = combination.keyboardModifiers();
    QList<WORD> keys;
    if (modifiers & Qt::ControlModifier) keys << VK_CONTROL;
    if (modifiers & Qt::AltModifier) keys << VK_MENU;
    if (modifiers & Qt::ShiftModifier) keys << VK_SHIFT;
    if (modifiers & Qt::MetaModifier) keys << VK_LWIN;
    keys << mainKey;

    QList<INPUT> inputs;
    for (const WORD key : std::as_const(keys))
        inputs << keyInput(key, true);
    for (auto key = keys.crbegin(); key != keys.crend(); ++key)
        inputs << keyInput(*key, false);
    return sendInputs(inputs);
}

bool SystemActions::typeText(const QString &text)
{
    QList<INPUT> inputs;
    for (const QChar character : text) {
        if (character == '\n')
            inputs << keyInput(VK_RETURN, true) << keyInput(VK_RETURN, false);
        else
            inputs << characterInput(character, true) << characterInput(character, false);
    }
    return sendInputs(inputs);
}

QFuture<bool> SystemActions::runCommand(const QString &command, const QString &folder)
{
    const auto promise = std::make_shared<QPromise<bool>>();
    promise->start();

    auto *process = new QProcess(QCoreApplication::instance());
    process->setWorkingDirectory(folder.isEmpty() ? QDir::homePath() : folder);
    process->setStandardInputFile(QProcess::nullDevice());
    process->setStandardOutputFile(QProcess::nullDevice());

    const auto finish = [process, promise](bool isDone) {
        if (!isDone) {
            const QString error = QString::fromLocal8Bit(process->readAllStandardError());
            qCWarning(lcActions) << "Command failed, exit code" << process->exitCode()
                                 << qPrintable(error.section('\n', 0, 0).trimmed());
        }
        promise->addResult(isDone);
        promise->finish();
        process->deleteLater();
    };
    QObject::connect(
        process,
        &QProcess::finished,
        process,
        [finish](int exitCode, QProcess::ExitStatus status) {
            finish(status == QProcess::NormalExit && exitCode == 0);
        }
    );
    QObject::connect(
        process,
        &QProcess::errorOccurred,
        process,
        [finish](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) finish(false);
        }
    );
    process->start("powershell.exe", {"-NoProfile", "-NonInteractive", "-Command", command});
    return promise->future();
}
