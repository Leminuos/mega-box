#include "NotificationMonitor.h"

#include <QDesktopServices>
#include <QLoggingCategory>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <chrono>
#include <optional>

#include "WindowsRuntime.h"

Q_LOGGING_CATEGORY(lcNotifications, "notifications")

using namespace WindowsRuntime;
using namespace std::chrono_literals;

namespace {

constexpr auto ReadInterval = 1s;
constexpr qint64 SecondsFrom1601To1970 = 11'644'473'600;

// Các khai báo lấy theo windows.ui.notifications.management.h, windows.ui.notifications.h và
// windows.applicationmodel.h của Windows SDK, vì MinGW không có các file này
const QString ListenerClass = "Windows.UI.Notifications.Management.UserNotificationListener";
const QString ToastTemplate = "ToastGeneric";
const QString AccessSettingsUrl = "ms-settings:privacy-notifications";
const QString UnknownAppName = "Windows";

constexpr IID ListenerStaticsId{
    0xff6123cf, 0x4386, 0x4aa3, {0xb7, 0x3d, 0xb8, 0x04, 0xe5, 0xb6, 0x3b, 0x23}
};

enum class AccessStatus : int {
    Unspecified,
    Allowed,
    Denied,
};

enum class Kinds : unsigned int {
    Toast = 1,
};

template <typename T>
struct VectorView : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetAt(unsigned index, T *item) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Size(unsigned *size) = 0;
};

struct Text : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Text(HSTRING *value) = 0;
};

struct Binding : IInspectable {
    UNUSED_METHOD(get_Template);
    UNUSED_METHOD(put_Template);
    UNUSED_METHOD(get_Language);
    UNUSED_METHOD(put_Language);
    UNUSED_METHOD(get_Hints);
    virtual HRESULT STDMETHODCALLTYPE GetTextElements(VectorView<Text *> **value) = 0;
};

struct Visual : IInspectable {
    UNUSED_METHOD(get_Language);
    UNUSED_METHOD(put_Language);
    UNUSED_METHOD(get_Bindings);
    virtual HRESULT STDMETHODCALLTYPE GetBinding(HSTRING templateName, Binding **value) = 0;
};

struct Notification : IInspectable {
    UNUSED_METHOD(get_ExpirationTime);
    UNUSED_METHOD(put_ExpirationTime);
    virtual HRESULT STDMETHODCALLTYPE get_Visual(Visual **value) = 0;
};

struct DisplayInfo : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_DisplayName(HSTRING *value) = 0;
};

struct AppInfo : IInspectable {
    UNUSED_METHOD(get_Id);
    virtual HRESULT STDMETHODCALLTYPE get_AppUserModelId(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DisplayInfo(DisplayInfo **value) = 0;
};

struct UserNotification : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Notification(Notification **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AppInfo(AppInfo **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Id(UINT32 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_CreationTime(INT64 *value) = 0;
};

using AccessOperation = AsyncOperation<AccessStatus>;
using NotificationList = VectorView<UserNotification *>;
using ListOperation = AsyncOperation<NotificationList *>;

struct Listener : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE RequestAccessAsync(AccessOperation **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAccessStatus(AccessStatus *value) = 0;
    UNUSED_METHOD(add_NotificationChanged);
    UNUSED_METHOD(remove_NotificationChanged);
    virtual HRESULT STDMETHODCALLTYPE GetNotificationsAsync(Kinds kinds, ListOperation **value) = 0;
    UNUSED_METHOD(GetNotification);
    UNUSED_METHOD(ClearNotifications);
    virtual HRESULT STDMETHODCALLTYPE RemoveNotification(UINT32 id) = 0;
};

struct ListenerStatics : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Current(Listener **value) = 0;
};

struct Item {
    ComPtr<UserNotification> notification;
    UINT32 id = 0;
    INT64 created = 0;   /* Tính bằng 100 ns từ năm 1601 */
};

ComPtr<Listener> currentListener()
{
    const auto statics = activationFactory<ListenerStatics>(ListenerClass, ListenerStaticsId);
    ComPtr<Listener> listener;
    if (statics) statics->get_Current(listener.GetAddressOf());
    return listener;
}

bool isAllowed(Listener *listener)
{
    AccessStatus status = AccessStatus::Unspecified;
    return SUCCEEDED(listener->GetAccessStatus(&status)) && status == AccessStatus::Allowed;
}

bool requestAccess(Listener *listener)
{
    ComPtr<AccessOperation> operation;
    AccessStatus status = AccessStatus::Unspecified;
    if (FAILED(listener->RequestAccessAsync(operation.GetAddressOf()))) return false;
    return SUCCEEDED(waitFor(operation.Get(), &status)) && status == AccessStatus::Allowed;
}

// Cũ trước mới sau. Trống khi Windows không trả lời
std::optional<QList<Item>> readItems(Listener *listener)
{
    ComPtr<ListOperation> operation;
    ComPtr<NotificationList> list;
    unsigned count = 0;
    HRESULT result = listener->GetNotificationsAsync(Kinds::Toast, operation.GetAddressOf());
    if (SUCCEEDED(result)) result = waitFor(operation.Get(), list.GetAddressOf());
    if (FAILED(result) || !list || FAILED(list->get_Size(&count))) return std::nullopt;

    QList<Item> items;
    for (unsigned i = 0; i < count; ++i) {
        Item item;
        const bool isRead = SUCCEEDED(list->GetAt(i, item.notification.GetAddressOf()))
                         && item.notification
                         && SUCCEEDED(item.notification->get_Id(&item.id))
                         && SUCCEEDED(item.notification->get_CreationTime(&item.created));
        if (isRead && item.id != 0) items.append(item);
    }
    std::sort(items.begin(), items.end(), [](const Item &left, const Item &right) {
        return left.created != right.created ? left.created < right.created : left.id < right.id;
    });
    return items;
}

void readApp(UserNotification *source, PcNotification &notification)
{
    ComPtr<AppInfo> app;
    ComPtr<DisplayInfo> display;
    if (SUCCEEDED(source->get_AppInfo(app.GetAddressOf())) && app) {
        notification.appId = readText(app.Get(), &AppInfo::get_AppUserModelId);
        app->get_DisplayInfo(display.GetAddressOf());
    }
    if (display) notification.app = readText(display.Get(), &DisplayInfo::get_DisplayName);
    if (notification.app.isEmpty()) notification.app = UnknownAppName;
    if (notification.appId.isEmpty()) notification.appId = notification.app;
}

QStringList readLines(UserNotification *notification)
{
    ComPtr<Notification> content;
    ComPtr<Visual> visual;
    ComPtr<Binding> binding;
    ComPtr<VectorView<Text *>> texts;
    if (FAILED(notification->get_Notification(content.GetAddressOf())) || !content) return {};
    if (FAILED(content->get_Visual(visual.GetAddressOf())) || !visual) return {};

    HSTRING templateName = nullptr;
    WindowsCreateString(
        reinterpret_cast<const wchar_t *>(ToastTemplate.utf16()),
        UINT32(ToastTemplate.size()),
        &templateName
    );
    const HRESULT found = visual->GetBinding(templateName, binding.GetAddressOf());
    WindowsDeleteString(templateName);
    if (FAILED(found) || !binding) return {};

    unsigned count = 0;
    if (FAILED(binding->GetTextElements(texts.GetAddressOf())) || !texts) return {};
    if (FAILED(texts->get_Size(&count))) return {};

    QStringList lines;
    for (unsigned i = 0; i < count; ++i) {
        ComPtr<Text> text;
        if (FAILED(texts->GetAt(i, text.GetAddressOf())) || !text) continue;
        const QString line = readText(text.Get(), &Text::get_Text);
        if (!line.isEmpty()) lines.append(line);
    }
    return lines;
}

PcNotification toPcNotification(const Item &item)
{
    QStringList lines = readLines(item.notification.Get());
    PcNotification notification;
    notification.id = item.id;
    notification.utcSeconds = item.created / (TicksPerMs * 1000) - SecondsFrom1601To1970;
    readApp(item.notification.Get(), notification);
    if (!lines.isEmpty()) notification.title = lines.takeFirst();
    notification.body = lines.join('\n');
    return notification;
}

} // namespace

bool PcNotification::operator==(const PcNotification &other) const
{
    return id == other.id
        && utcSeconds == other.utcSeconds
        && appId == other.appId
        && app == other.app
        && title == other.title
        && body == other.body;
}

/**
 * Phần chạy trên luồng riêng. Mọi hàm chỉ được gọi từ luồng đó.
 */
class NotificationMonitor::Worker : public QObject
{
public:
    explicit Worker(NotificationMonitor *monitor) : m_monitor(monitor), m_timer(this)
    {
        m_timer.setInterval(ReadInterval);
        connect(&m_timer, &QTimer::timeout, this, &Worker::update);
    }

    void open()
    {
        RoInitialize(RO_INIT_MULTITHREADED);
    }

    void close()
    {
        m_timer.stop();
        m_listener.Reset();
        RoUninitialize();
    }

    void start()
    {
        m_last.reset();
        m_timer.start();
        if (openListener() && !isAllowed(m_listener.Get())) requestAccess(m_listener.Get());
        update();
    }

    void remove(const QList<quint32> &ids)
    {
        if (!openListener()) return;

        int failedCount = 0;
        for (const quint32 id : ids) {
            if (FAILED(m_listener->RemoveNotification(id))) ++failedCount;
        }
        if (failedCount > 0) {
            qCWarning(lcNotifications) << "Windows did not remove" << failedCount << "notifications";
        }
        update();
    }

private:
    bool openListener()
    {
        if (!m_listener) m_listener = currentListener();
        return m_listener != nullptr;
    }

    void setAvailable(bool isAvailable)
    {
        if (isAvailable == m_isAvailable) return;

        m_isAvailable = isAvailable;
        if (isAvailable) qCInfo(lcNotifications) << "Notification access available again";
        else qCWarning(lcNotifications) << "Windows does not let this app read notifications";
        QMetaObject::invokeMethod(
            m_monitor,
            [monitor = m_monitor, isAvailable] { emit monitor->accessChanged(isAvailable); },
            Qt::QueuedConnection
        );
    }

    void update()
    {
        const bool canRead = openListener() && isAllowed(m_listener.Get());
        setAvailable(canRead);
        if (!canRead) {
            report({});
            return;
        }

        const std::optional<QList<Item>> items = readItems(m_listener.Get());
        if (!items) return;

        QList<PcNotification> notifications;
        for (const Item &item : *items) notifications.append(toPcNotification(item));
        report(notifications);
    }

    void report(const QList<PcNotification> &notifications)
    {
        if (m_last == notifications) return;

        m_last = notifications;
        QMetaObject::invokeMethod(
            m_monitor,
            [monitor = m_monitor, notifications] { emit monitor->changed(notifications); },
            Qt::QueuedConnection
        );
    }

    NotificationMonitor *m_monitor;
    QTimer m_timer;
    ComPtr<Listener> m_listener;
    std::optional<QList<PcNotification>> m_last;   /* Danh sách đã báo gần nhất */
    bool m_isAvailable = true;
};

NotificationMonitor::NotificationMonitor(QObject *parent)
    : QObject(parent), m_worker(new Worker(this))
{
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::started, m_worker, &Worker::open);
    connect(&m_thread, &QThread::finished, m_worker, &Worker::close);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    m_thread.start();
}

NotificationMonitor::~NotificationMonitor()
{
    m_thread.quit();
    m_thread.wait();
}

void NotificationMonitor::start()
{
    QMetaObject::invokeMethod(m_worker, &Worker::start);
}

void NotificationMonitor::remove(const QList<quint32> &ids)
{
    QMetaObject::invokeMethod(m_worker, [worker = m_worker, ids] { worker->remove(ids); });
}

void NotificationMonitor::openAccessSettings()
{
    QDesktopServices::openUrl(QUrl(AccessSettingsUrl));
}
