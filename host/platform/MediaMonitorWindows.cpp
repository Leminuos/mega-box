#include "MediaMonitor.h"

#include <windows.h>
#include <asyncinfo.h>
#include <roapi.h>
#include <winstring.h>
#include <wrl/client.h>

#include <QDeadlineTimer>
#include <QLoggingCategory>
#include <QTimer>

#include <chrono>
#include <iterator>
#include <optional>

Q_LOGGING_CATEGORY(lcMedia, "media")

using Microsoft::WRL::ComPtr;
using namespace std::chrono_literals;

namespace {

constexpr auto ReadInterval = 250ms;
constexpr auto ReplyTimeout = 1s;       // Trình phát bị treo thì không trả lời
constexpr DWORD ReplyCheckMs = 2;
const HRESULT ReplyTimeoutError = HRESULT_FROM_WIN32(ERROR_TIMEOUT);

// Các khai báo lấy theo windows.media.control.h của Windows SDK, vì MinGW không có file này.
// Hàm không dùng tới chỉ giữ chỗ để các hàm sau nằm đúng vị trí
#define UNUSED_METHOD(name) virtual HRESULT STDMETHODCALLTYPE name() = 0

const wchar_t ManagerClass[] =
    L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager";

constexpr IID ManagerStaticsId{
    0x2050c4ee, 0x11a0, 0x57de, {0xae, 0xd7, 0xc9, 0x7c, 0x70, 0x33, 0x82, 0x45}
};

enum class PlaybackStatus : int {
    Closed,
    Opened,
    Changing,
    Stopped,
    Playing,
    Paused,
};

template <typename T>
struct AsyncOperation : IInspectable {
    UNUSED_METHOD(put_Completed);
    UNUSED_METHOD(get_Completed);
    virtual HRESULT STDMETHODCALLTYPE GetResults(T *result) = 0;
};

struct Controls : IInspectable {
    UNUSED_METHOD(get_IsPlayEnabled);
    UNUSED_METHOD(get_IsPauseEnabled);
    UNUSED_METHOD(get_IsStopEnabled);
    UNUSED_METHOD(get_IsRecordEnabled);
    UNUSED_METHOD(get_IsFastForwardEnabled);
    UNUSED_METHOD(get_IsRewindEnabled);
    virtual HRESULT STDMETHODCALLTYPE get_IsNextEnabled(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsPreviousEnabled(boolean *value) = 0;
};

struct PlaybackInfo : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Controls(Controls **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PlaybackStatus(PlaybackStatus *value) = 0;
};

struct MediaProperties : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Title(HSTRING *value) = 0;
    UNUSED_METHOD(get_Subtitle);
    UNUSED_METHOD(get_AlbumArtist);
    virtual HRESULT STDMETHODCALLTYPE get_Artist(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AlbumTitle(HSTRING *value) = 0;
};

using PropertiesOperation = AsyncOperation<MediaProperties *>;
using CommandOperation = AsyncOperation<boolean>;

struct Session : IInspectable {
    UNUSED_METHOD(get_SourceAppUserModelId);
    virtual HRESULT STDMETHODCALLTYPE TryGetMediaPropertiesAsync(PropertiesOperation **value) = 0;
    UNUSED_METHOD(GetTimelineProperties);
    virtual HRESULT STDMETHODCALLTYPE GetPlaybackInfo(PlaybackInfo **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryPlayAsync(CommandOperation **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryPauseAsync(CommandOperation **value) = 0;
    UNUSED_METHOD(TryStopAsync);
    UNUSED_METHOD(TryRecordAsync);
    UNUSED_METHOD(TryFastForwardAsync);
    UNUSED_METHOD(TryRewindAsync);
    virtual HRESULT STDMETHODCALLTYPE TrySkipNextAsync(CommandOperation **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE TrySkipPreviousAsync(CommandOperation **value) = 0;
};

struct Manager : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetCurrentSession(Session **value) = 0;
};

using ManagerOperation = AsyncOperation<Manager *>;

struct ManagerStatics : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE RequestAsync(ManagerOperation **value) = 0;
};

#undef UNUSED_METHOD

template <typename T>
HRESULT waitFor(AsyncOperation<T> *operation, T *result)
{
    ComPtr<IAsyncInfo> info;
    const HRESULT queried = operation->QueryInterface(
        __uuidof(IAsyncInfo),
        reinterpret_cast<void **>(info.GetAddressOf())
    );
    if (FAILED(queried)) return queried;

    const QDeadlineTimer deadline(ReplyTimeout);
    AsyncStatus status = Started;
    while (SUCCEEDED(info->get_Status(&status)) && status == Started) {
        if (deadline.hasExpired()) {
            info->Cancel();
            return ReplyTimeoutError;
        }
        Sleep(ReplyCheckMs);
    }
    return operation->GetResults(result);
}

using TextGetter = HRESULT (STDMETHODCALLTYPE MediaProperties::*)(HSTRING *);

QString readText(MediaProperties *properties, TextGetter getter)
{
    HSTRING text = nullptr;
    if (FAILED((properties->*getter)(&text))) return {};

    UINT32 length = 0;
    const wchar_t *characters = WindowsGetStringRawBuffer(text, &length);
    const QString result = QString::fromWCharArray(characters, int(length)).trimmed();
    WindowsDeleteString(text);
    return result;
}

NowPlaying::State toState(PlaybackStatus status)
{
    switch (status) {
    case PlaybackStatus::Closed:
        return NowPlaying::State::None;
    case PlaybackStatus::Playing:
    case PlaybackStatus::Changing:   // Đang chuyển giữa hai bài
        return NowPlaying::State::Playing;
    default:
        return NowPlaying::State::Paused;
    }
}

ComPtr<Manager> requestManager()
{
    HSTRING className = nullptr;
    WindowsCreateString(ManagerClass, UINT32(std::size(ManagerClass) - 1), &className);
    ComPtr<ManagerStatics> statics;
    HRESULT result = RoGetActivationFactory(
        className,
        ManagerStaticsId,
        reinterpret_cast<void **>(statics.GetAddressOf())
    );
    WindowsDeleteString(className);

    ComPtr<ManagerOperation> operation;
    ComPtr<Manager> manager;
    if (SUCCEEDED(result)) result = statics->RequestAsync(operation.GetAddressOf());
    if (SUCCEEDED(result)) result = waitFor(operation.Get(), manager.GetAddressOf());
    return SUCCEEDED(result) ? manager : nullptr;
}

} // namespace

bool NowPlaying::operator==(const NowPlaying &other) const
{
    return state == other.state
        && title == other.title
        && artist == other.artist
        && album == other.album
        && canSkipPrevious == other.canSkipPrevious
        && canSkipNext == other.canSkipNext;
}

/**
 * Phần chạy trên luồng riêng. Mọi hàm chỉ được gọi từ luồng đó.
 */
class MediaMonitor::Worker : public QObject
{
public:
    explicit Worker(MediaMonitor *monitor) : m_monitor(monitor), m_timer(this)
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
        m_manager.Reset();
        RoUninitialize();
    }

    void start()
    {
        m_last.reset();
        m_timer.start();
        update();
    }

    void stop()
    {
        m_timer.stop();
    }

    void run(Command command)
    {
        const ComPtr<Session> session = currentSession();
        if (!session || !send(session.Get(), command))
            qCWarning(lcMedia) << "Player did not accept the command";
        if (!m_timer.isActive()) return;

        m_last.reset();
        update();
    }

private:
    // Trống khi không có trình phát nào hoặc Windows không trả lời
    ComPtr<Session> currentSession()
    {
        if (!m_manager) m_manager = requestManager();
        setAvailable(m_manager != nullptr);
        if (!m_manager) return nullptr;

        ComPtr<Session> session;
        if (FAILED(m_manager->GetCurrentSession(session.GetAddressOf()))) m_manager.Reset();
        return session;
    }

    void setAvailable(bool isAvailable)
    {
        if (isAvailable == m_isAvailable) return;

        m_isAvailable = isAvailable;
        if (isAvailable) qCInfo(lcMedia) << "Media control available again";
        else qCWarning(lcMedia) << "Cannot access media control of Windows";
    }

    bool send(Session *session, Command command)
    {
        ComPtr<CommandOperation> operation;
        HRESULT result = E_INVALIDARG;
        switch (command) {
        case Command::Play:
            result = session->TryPlayAsync(operation.GetAddressOf());
            break;
        case Command::Pause:
            result = session->TryPauseAsync(operation.GetAddressOf());
            break;
        case Command::SkipNext:
            result = session->TrySkipNextAsync(operation.GetAddressOf());
            break;
        case Command::SkipPrevious:
            result = session->TrySkipPreviousAsync(operation.GetAddressOf());
            break;
        }

        boolean isAccepted = false;
        if (SUCCEEDED(result)) result = waitFor(operation.Get(), &isAccepted);
        return SUCCEEDED(result) && isAccepted;
    }

    // Trống khi trình phát chưa trả lời, lúc đó giữ bài cũ
    std::optional<NowPlaying> read(Session *session)
    {
        ComPtr<PlaybackInfo> playback;
        ComPtr<Controls> controls;
        ComPtr<PropertiesOperation> operation;
        ComPtr<MediaProperties> properties;
        PlaybackStatus status = PlaybackStatus::Closed;
        if (FAILED(session->GetPlaybackInfo(playback.GetAddressOf()))) return std::nullopt;
        if (FAILED(playback->get_PlaybackStatus(&status))) return std::nullopt;
        if (FAILED(playback->get_Controls(controls.GetAddressOf()))) return std::nullopt;
        if (toState(status) == NowPlaying::State::None) return NowPlaying();

        HRESULT result = session->TryGetMediaPropertiesAsync(operation.GetAddressOf());
        if (SUCCEEDED(result)) result = waitFor(operation.Get(), properties.GetAddressOf());
        if (result == ReplyTimeoutError) return std::nullopt;

        boolean canSkipPrevious = false;
        boolean canSkipNext = false;
        controls->get_IsPreviousEnabled(&canSkipPrevious);
        controls->get_IsNextEnabled(&canSkipNext);

        NowPlaying nowPlaying;
        nowPlaying.state = toState(status);
        if (properties) {
            nowPlaying.title = readText(properties.Get(), &MediaProperties::get_Title);
            nowPlaying.artist = readText(properties.Get(), &MediaProperties::get_Artist);
            nowPlaying.album = readText(properties.Get(), &MediaProperties::get_AlbumTitle);
        }
        nowPlaying.canSkipPrevious = canSkipPrevious;
        nowPlaying.canSkipNext = canSkipNext;

        // Trình phát vừa mở, chưa có bài nào
        const bool isIdle = nowPlaying.state == NowPlaying::State::Paused
                         && nowPlaying.title.isEmpty();
        return isIdle ? NowPlaying() : nowPlaying;
    }

    void update()
    {
        const ComPtr<Session> session = currentSession();
        const std::optional<NowPlaying> now = session ? read(session.Get()) : NowPlaying();
        if (!now || now == m_last) return;

        m_last = now;
        QMetaObject::invokeMethod(
            m_monitor,
            [monitor = m_monitor, nowPlaying = *now] { emit monitor->changed(nowPlaying); },
            Qt::QueuedConnection
        );
    }

    MediaMonitor *m_monitor;
    QTimer m_timer;
    ComPtr<Manager> m_manager;
    std::optional<NowPlaying> m_last;   /* Bài đã báo gần nhất */
    bool m_isAvailable = true;
};

MediaMonitor::MediaMonitor(QObject *parent) : QObject(parent), m_worker(new Worker(this))
{
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::started, m_worker, &Worker::open);
    connect(&m_thread, &QThread::finished, m_worker, &Worker::close);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    m_thread.start();
}

MediaMonitor::~MediaMonitor()
{
    m_thread.quit();
    m_thread.wait();
}

void MediaMonitor::start()
{
    QMetaObject::invokeMethod(m_worker, &Worker::start);
}

void MediaMonitor::stop()
{
    QMetaObject::invokeMethod(m_worker, &Worker::stop);
}

void MediaMonitor::run(Command command)
{
    QMetaObject::invokeMethod(m_worker, [worker = m_worker, command] { worker->run(command); });
}
