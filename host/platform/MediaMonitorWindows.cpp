#include "MediaMonitor.h"

#include <windows.h>
#include <asyncinfo.h>
#include <roapi.h>
#include <shcore.h>
#include <winstring.h>
#include <wrl/client.h>

#include <QDeadlineTimer>
#include <QElapsedTimer>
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
constexpr auto ReportInterval = 10s;    // Để box đếm giờ không bị lệch dần
constexpr qint64 MaxDriftMs = 1500;     // Lệch hơn mức này là người dùng vừa tua
constexpr auto CoverInterval = 2s;      // Nhiều trình phát đổi ảnh bìa sau khi đổi tên bài
constexpr qsizetype MaxCoverBytes = 16 * 1024 * 1024;
constexpr ULONG CoverChunkBytes = 64 * 1024;
constexpr qint64 TicksPerMs = 10'000;   // Windows tính thời gian theo đơn vị 100 ns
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

enum class RepeatMode : int {
    None,
    Track,
    List,
};

template <typename T>
struct AsyncOperation : IInspectable {
    UNUSED_METHOD(put_Completed);
    UNUSED_METHOD(get_Completed);
    virtual HRESULT STDMETHODCALLTYPE GetResults(T *result) = 0;
};

template <typename T>
struct Reference : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Value(T *value) = 0;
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
    UNUSED_METHOD(get_IsChannelUpEnabled);
    UNUSED_METHOD(get_IsChannelDownEnabled);
    UNUSED_METHOD(get_IsPlayPauseToggleEnabled);
    virtual HRESULT STDMETHODCALLTYPE get_IsShuffleEnabled(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsRepeatEnabled(boolean *value) = 0;
    UNUSED_METHOD(get_IsPlaybackRateEnabled);
    virtual HRESULT STDMETHODCALLTYPE get_IsPlaybackPositionEnabled(boolean *value) = 0;
};

struct PlaybackInfo : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Controls(Controls **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PlaybackStatus(PlaybackStatus *value) = 0;
    UNUSED_METHOD(get_PlaybackType);
    virtual HRESULT STDMETHODCALLTYPE get_AutoRepeatMode(Reference<RepeatMode> **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PlaybackRate(Reference<double> **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsShuffleActive(Reference<boolean> **value) = 0;
};

// Mọi mốc thời gian tính bằng 100 ns
struct Timeline : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_StartTime(INT64 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_EndTime(INT64 *value) = 0;
    UNUSED_METHOD(get_MinSeekTime);
    UNUSED_METHOD(get_MaxSeekTime);
    virtual HRESULT STDMETHODCALLTYPE get_Position(INT64 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_LastUpdatedTime(INT64 *value) = 0;
};

using StreamOperation = AsyncOperation<IInspectable *>;

struct StreamReference : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE OpenReadAsync(StreamOperation **value) = 0;
};

struct MediaProperties : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Title(HSTRING *value) = 0;
    UNUSED_METHOD(get_Subtitle);
    UNUSED_METHOD(get_AlbumArtist);
    virtual HRESULT STDMETHODCALLTYPE get_Artist(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AlbumTitle(HSTRING *value) = 0;
    UNUSED_METHOD(get_TrackNumber);
    UNUSED_METHOD(get_Genres);
    UNUSED_METHOD(get_AlbumTrackCount);
    UNUSED_METHOD(get_PlaybackType);
    virtual HRESULT STDMETHODCALLTYPE get_Thumbnail(StreamReference **value) = 0;
};

using PropertiesOperation = AsyncOperation<MediaProperties *>;
using CommandOperation = AsyncOperation<boolean>;

struct Session : IInspectable {
    UNUSED_METHOD(get_SourceAppUserModelId);
    virtual HRESULT STDMETHODCALLTYPE TryGetMediaPropertiesAsync(PropertiesOperation **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetTimelineProperties(Timeline **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPlaybackInfo(PlaybackInfo **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryPlayAsync(CommandOperation **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryPauseAsync(CommandOperation **value) = 0;
    UNUSED_METHOD(TryStopAsync);
    UNUSED_METHOD(TryRecordAsync);
    UNUSED_METHOD(TryFastForwardAsync);
    UNUSED_METHOD(TryRewindAsync);
    virtual HRESULT STDMETHODCALLTYPE TrySkipNextAsync(CommandOperation **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE TrySkipPreviousAsync(CommandOperation **value) = 0;
    UNUSED_METHOD(TryChangeChannelUpAsync);
    UNUSED_METHOD(TryChangeChannelDownAsync);
    UNUSED_METHOD(TryTogglePlayPauseAsync);
    virtual HRESULT STDMETHODCALLTYPE TryChangeAutoRepeatModeAsync(
        RepeatMode mode,
        CommandOperation **value
    ) = 0;
    UNUSED_METHOD(TryChangePlaybackRateAsync);
    virtual HRESULT STDMETHODCALLTYPE TryChangeShuffleActiveAsync(
        boolean isActive,
        CommandOperation **value
    ) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryChangePlaybackPositionAsync(
        INT64 position,
        CommandOperation **value
    ) = 0;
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

NowPlaying::Repeat toRepeat(RepeatMode mode)
{
    switch (mode) {
    case RepeatMode::Track: return NowPlaying::Repeat::Song;
    case RepeatMode::List:  return NowPlaying::Repeat::List;
    default:                return NowPlaying::Repeat::Off;
    }
}

RepeatMode toRepeatMode(NowPlaying::Repeat repeat)
{
    switch (repeat) {
    case NowPlaying::Repeat::Song: return RepeatMode::Track;
    case NowPlaying::Repeat::List: return RepeatMode::List;
    default:                       return RepeatMode::None;
    }
}

template <typename T>
using ReferenceGetter = HRESULT (STDMETHODCALLTYPE PlaybackInfo::*)(Reference<T> **);

template <typename T>
T readOptional(PlaybackInfo *playback, ReferenceGetter<T> getter, T fallback)
{
    ComPtr<Reference<T>> reference;
    T value = fallback;
    if (FAILED((playback->*getter)(reference.GetAddressOf())) || !reference) return fallback;
    return SUCCEEDED(reference->get_Value(&value)) ? value : fallback;
}

using ControlGetter = HRESULT (STDMETHODCALLTYPE Controls::*)(boolean *);

bool isEnabled(Controls *controls, ControlGetter getter)
{
    boolean value = false;
    return SUCCEEDED((controls->*getter)(&value)) && value;
}

struct TimelineValues {
    INT64 start = 0;
    INT64 end = 0;
    INT64 position = 0;
    INT64 updated = 0;   /* Lúc trình phát báo vị trí, 0 khi không biết */
};

TimelineValues readTimeline(Session *session)
{
    ComPtr<Timeline> timeline;
    TimelineValues values;
    if (FAILED(session->GetTimelineProperties(timeline.GetAddressOf())) || !timeline) return values;

    timeline->get_StartTime(&values.start);
    timeline->get_EndTime(&values.end);
    timeline->get_Position(&values.position);
    timeline->get_LastUpdatedTime(&values.updated);
    return values;
}

INT64 currentTicks()
{
    FILETIME now;
    GetSystemTimePreciseAsFileTime(&now);
    return (INT64(now.dwHighDateTime) << 32) | now.dwLowDateTime;
}

// Trống khi trình phát không trả lời. Mảng rỗng khi bài không có ảnh bìa
std::optional<QByteArray> readCover(MediaProperties *properties)
{
    ComPtr<StreamReference> reference;
    ComPtr<StreamOperation> operation;
    ComPtr<IInspectable> source;
    ComPtr<IStream> stream;
    if (FAILED(properties->get_Thumbnail(reference.GetAddressOf()))) return std::nullopt;
    if (!reference) return QByteArray();
    if (FAILED(reference->OpenReadAsync(operation.GetAddressOf()))) return std::nullopt;
    if (FAILED(waitFor(operation.Get(), source.GetAddressOf())) || !source) return std::nullopt;

    const HRESULT created = CreateStreamOverRandomAccessStream(
        source.Get(),
        __uuidof(IStream),
        reinterpret_cast<void **>(stream.GetAddressOf())
    );
    if (FAILED(created)) return std::nullopt;

    QByteArray data;
    QByteArray chunk(CoverChunkBytes, Qt::Uninitialized);
    ULONG length = 0;
    do {
        if (FAILED(stream->Read(chunk.data(), CoverChunkBytes, &length))) return std::nullopt;
        data.append(chunk.constData(), length);
    } while (length > 0 && data.size() <= MaxCoverBytes);
    return data.size() <= MaxCoverBytes ? data : QByteArray();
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

bool NowPlaying::isSameExceptPosition(const NowPlaying &other) const
{
    return state == other.state
        && title == other.title
        && artist == other.artist
        && album == other.album
        && canSkipPrevious == other.canSkipPrevious
        && canSkipNext == other.canSkipNext
        && isShuffled == other.isShuffled
        && canShuffle == other.canShuffle
        && repeat == other.repeat
        && canRepeat == other.canRepeat
        && canSeek == other.canSeek
        && durationSeconds == other.durationSeconds
        && cover == other.cover;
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

    void run(Command command, quint32 value)
    {
        const ComPtr<Session> session = currentSession();
        const bool isAccepted = session && send(session.Get(), command, value);
        if (!isAccepted) qCWarning(lcMedia) << "Player did not accept the command";

        if (!m_timer.isActive()) return;

        m_last.reset();
        update();
    }

private:
    struct SeekResult {
        TimelineValues replaced;   /* Mốc trình phát báo trước khi tua */
        INT64 position;
        INT64 time;
    };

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

    HRESULT seek(Session *session, quint32 seconds, CommandOperation **operation)
    {
        const TimelineValues timeline = readTimeline(session);
        const INT64 position = timeline.start + INT64(seconds) * 1000 * TicksPerMs;
        m_seek = SeekResult{timeline, position, currentTicks()};
        return session->TryChangePlaybackPositionAsync(position, operation);
    }

    void updateTimeline(Session *session, PlaybackInfo *playback, NowPlaying &nowPlaying)
    {
        TimelineValues timeline = readTimeline(session);
        if (timeline.end <= timeline.start) return;

        // Tua xong có khi vài giây sau trình phát mới báo vị trí mới, trong lúc đó dùng vị trí đã tua
        const bool isSeekPending = m_seek
                                && timeline.updated > 0
                                && timeline.updated == m_seek->replaced.updated
                                && timeline.end == m_seek->replaced.end;
        if (isSeekPending) {
            timeline.position = m_seek->position;
            timeline.updated = m_seek->time;
        } else {
            m_seek.reset();
        }

        // Trình phát chỉ báo vị trí thỉnh thoảng, phải tự tính phần đã phát từ lúc đó
        INT64 position = timeline.position;
        if (nowPlaying.state == NowPlaying::State::Playing && timeline.updated > 0) {
            const double rate = readOptional(playback, &PlaybackInfo::get_PlaybackRate, 1.0);
            const INT64 elapsed = qMax<INT64>(0, currentTicks() - timeline.updated);
            position += INT64(double(elapsed) * rate);
        }
        position = qBound(timeline.start, position, timeline.end);
        nowPlaying.positionMs = (position - timeline.start) / TicksPerMs;
        nowPlaying.durationSeconds = int((timeline.end - timeline.start) / (TicksPerMs * 1000));
    }

    bool send(Session *session, Command command, quint32 value)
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
        case Command::Seek:
            result = seek(session, value, operation.GetAddressOf());
            break;
        case Command::SetShuffle:
            result = session->TryChangeShuffleActiveAsync(value != 0, operation.GetAddressOf());
            break;
        case Command::SetRepeat:
            result = session->TryChangeAutoRepeatModeAsync(
                toRepeatMode(NowPlaying::Repeat(value)),
                operation.GetAddressOf()
            );
            break;
        }

        boolean isAccepted = false;
        if (SUCCEEDED(result)) result = waitFor(operation.Get(), &isAccepted);
        const bool isDone = SUCCEEDED(result) && isAccepted;
        if (command == Command::Seek && !isDone) m_seek.reset();
        return isDone;
    }

    void updateCover(MediaProperties *properties, const NowPlaying &nowPlaying)
    {
        const QStringList song{nowPlaying.title, nowPlaying.artist, nowPlaying.album};
        const bool isNewSong = song != m_coverSong;
        if (!isNewSong && m_sinceCoverRead.durationElapsed() < CoverInterval) return;

        m_sinceCoverRead.start();
        const std::optional<QByteArray> data = readCover(properties);
        if (!data && !isNewSong) return;

        m_coverSong = song;
        if (data.value_or(QByteArray()) == m_coverData) return;
        m_coverData = data.value_or(QByteArray());
        m_cover = QImage::fromData(m_coverData);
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

        NowPlaying nowPlaying;
        nowPlaying.state = toState(status);
        if (properties) {
            nowPlaying.title = readText(properties.Get(), &MediaProperties::get_Title);
            nowPlaying.artist = readText(properties.Get(), &MediaProperties::get_Artist);
            nowPlaying.album = readText(properties.Get(), &MediaProperties::get_AlbumTitle);
            updateCover(properties.Get(), nowPlaying);
            nowPlaying.cover = m_cover;
        }
        updateTimeline(session, playback.Get(), nowPlaying);
        const bool hasDuration = nowPlaying.durationSeconds > 0;
        nowPlaying.canSkipPrevious = isEnabled(controls.Get(), &Controls::get_IsPreviousEnabled);
        nowPlaying.canSkipNext = isEnabled(controls.Get(), &Controls::get_IsNextEnabled);
        nowPlaying.canShuffle = isEnabled(controls.Get(), &Controls::get_IsShuffleEnabled);
        nowPlaying.canRepeat = isEnabled(controls.Get(), &Controls::get_IsRepeatEnabled);
        nowPlaying.canSeek = hasDuration
                          && isEnabled(controls.Get(), &Controls::get_IsPlaybackPositionEnabled);
        nowPlaying.isShuffled =
            readOptional<boolean>(playback.Get(), &PlaybackInfo::get_IsShuffleActive, false);
        nowPlaying.repeat = toRepeat(
            readOptional(playback.Get(), &PlaybackInfo::get_AutoRepeatMode, RepeatMode::None)
        );

        // Trình phát vừa mở, chưa có bài nào
        const bool isIdle = nowPlaying.state == NowPlaying::State::Paused
                         && nowPlaying.title.isEmpty();
        return isIdle ? NowPlaying() : nowPlaying;
    }

    bool needsReport(const NowPlaying &now) const
    {
        if (!m_last || !now.isSameExceptPosition(*m_last)) return true;
        if (now.durationSeconds == 0) return false;

        const bool isPlaying = now.state == NowPlaying::State::Playing;
        if (isPlaying && m_sinceReport.durationElapsed() >= ReportInterval) return true;

        const qint64 expected = m_last->positionMs + (isPlaying ? m_sinceReport.elapsed() : 0);
        const qint64 end = qint64(now.durationSeconds) * 1000;
        return qAbs(now.positionMs - qMin(expected, end)) > MaxDriftMs;
    }

    void update()
    {
        const ComPtr<Session> session = currentSession();
        const std::optional<NowPlaying> now = session ? read(session.Get()) : NowPlaying();
        if (!now || !needsReport(*now)) return;

        m_last = now;
        m_sinceReport.start();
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
    QElapsedTimer m_sinceReport;
    std::optional<SeekResult> m_seek;   /* Lần tua mà trình phát chưa báo vị trí mới */
    QStringList m_coverSong;            /* Bài của ảnh bìa đang giữ */
    QByteArray m_coverData;             /* File ảnh gốc, để biết ảnh có đổi không */
    QImage m_cover;
    QElapsedTimer m_sinceCoverRead;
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

void MediaMonitor::run(Command command, quint32 value)
{
    QMetaObject::invokeMethod(
        m_worker,
        [worker = m_worker, command, value] { worker->run(command, value); }
    );
}
