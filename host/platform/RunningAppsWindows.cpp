#include "RunningApps.h"

#include <windows.h>
#include <dwmapi.h>

#include <QFileInfo>

#include <iterator>

namespace {

constexpr int ClassNameSize = 256;
constexpr int PathSize = 1024;

// App từ Microsoft Store nằm trong cửa sổ của file này
const QString StoreAppHost = "ApplicationFrameHost.exe";

// Cửa sổ của Windows chỉ hiện trong lúc người dùng chuyển qua lại giữa các app
const QStringList SwitcherClasses{
    "Shell_TrayWnd",
    "Shell_SecondaryTrayWnd",
    "NotifyIconOverflowWindow",
    "TopLevelWindowForOverflowXamlIsland",
    "XamlExplorerHostIslandWindow",
    "MultitaskingViewFrame",
    "ForegroundStaging",
};

const QString DesktopClass = "Progman";

struct ChildSearch {
    DWORD hostProcess;
    DWORD childProcess;
};

QString className(HWND window)
{
    wchar_t name[ClassNameSize];
    const int length = GetClassNameW(window, name, ClassNameSize);
    return QString::fromWCharArray(name, length);
}

DWORD processOf(HWND window)
{
    DWORD process = 0;
    GetWindowThreadProcessId(window, &process);
    return process;
}

QString fileName(DWORD process)
{
    const HANDLE handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process);
    if (!handle) return {};

    wchar_t path[PathSize];
    DWORD length = DWORD(std::size(path));
    const BOOL isRead = QueryFullProcessImageNameW(handle, 0, path, &length);
    CloseHandle(handle);
    if (!isRead) return {};
    return QFileInfo(QString::fromWCharArray(path, int(length))).fileName();
}

BOOL CALLBACK findStoreApp(HWND child, LPARAM param)
{
    auto *search = reinterpret_cast<ChildSearch *>(param);
    const DWORD process = processOf(child);
    if (process == search->hostProcess) return TRUE;

    search->childProcess = process;
    return FALSE;
}

QString appOf(HWND window)
{
    const DWORD process = processOf(window);
    if (process == GetCurrentProcessId()) return {};

    const QString name = fileName(process);
    if (name.compare(StoreAppHost, Qt::CaseInsensitive) != 0) return name;

    ChildSearch search{process, 0};
    EnumChildWindows(window, findStoreApp, reinterpret_cast<LPARAM>(&search));
    return search.childProcess ? fileName(search.childProcess) : QString();
}

bool isAppWindow(HWND window)
{
    // Windows giữ sẵn cửa sổ ẩn của app Store đã đóng, vẫn tính là visible nhưng bị cloaked
    DWORD cloaked = 0;
    DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));

    return IsWindowVisible(window)
        && !cloaked
        && !GetWindow(window, GW_OWNER)
        && GetWindowTextLengthW(window) > 0
        && !(GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)
        && className(window) != DesktopClass;
}

BOOL CALLBACK collectApp(HWND window, LPARAM param)
{
    auto *apps = reinterpret_cast<QStringList *>(param);
    if (!isAppWindow(window)) return TRUE;

    const QString app = appOf(window);
    if (!app.isEmpty() && !apps->contains(app, Qt::CaseInsensitive)) apps->append(app);
    return TRUE;
}

} // namespace

QString RunningApps::foreground()
{
    const HWND window = GetForegroundWindow();
    if (!window || SwitcherClasses.contains(className(window))) return {};
    return appOf(window);
}

QStringList RunningApps::withWindow()
{
    QStringList apps;
    EnumWindows(collectApp, reinterpret_cast<LPARAM>(&apps));
    apps.sort(Qt::CaseInsensitive);
    return apps;
}
