#pragma once

#include <QImage>
#include <QObject>
#include <QThread>

/**
 * Bài mà trình phát trên PC đang mở.
 */
struct NowPlaying
{
    enum class State : quint8 {
        None,      /* Không có bài */
        Playing,   /* Đang phát */
        Paused,    /* Tạm dừng */
    };

    enum class Repeat : quint8 {
        Off,    /* Không lặp */
        List,   /* Lặp danh sách */
        Song,   /* Lặp một bài */
    };

    State state = State::None;
    QString title;                  /* Rỗng khi trình phát không cho biết */
    QString artist;                 /* Rỗng khi trình phát không cho biết */
    QString album;                  /* Rỗng khi trình phát không cho biết */
    bool canSkipPrevious = false;   /* Lùi bài được */
    bool canSkipNext = false;       /* Chuyển bài được */
    bool isShuffled = false;        /* Đang trộn bài */
    bool canShuffle = false;        /* Đổi trộn bài được */
    Repeat repeat = Repeat::Off;    /* Kiểu lặp */
    bool canRepeat = false;         /* Đổi kiểu lặp được */
    bool canSeek = false;           /* Tua được */
    qint64 positionMs = 0;          /* Vị trí đang phát lúc đọc */
    int durationSeconds = 0;        /* Độ dài bài, 0 khi không biết */
    QImage cover;                   /* Ảnh bìa, trống khi không có */

    /**
     * So sánh mọi thứ trừ vị trí đang phát, vì vị trí luôn thay đổi.
     */
    bool isSameExceptPosition(const NowPlaying &other) const;
};

/**
 * Theo dõi và điều khiển trình phát mà Windows đang chọn. Chạy trên luồng riêng vì có thể phải chờ
 * trình phát trả lời.
 */
class MediaMonitor : public QObject
{
    Q_OBJECT

public:
    /**
     * Lệnh gửi cho trình phát.
     */
    enum class Command {
        Play,           /* Phát */
        Pause,          /* Tạm dừng */
        SkipNext,       /* Bài tiếp theo */
        SkipPrevious,   /* Bài trước */
        Seek,           /* Tua, giá trị là vị trí mới tính bằng giây */
        SetShuffle,     /* Trộn bài, giá trị 0: tắt, 1: bật */
        SetRepeat,      /* Đổi kiểu lặp, giá trị là NowPlaying::Repeat */
    };

    explicit MediaMonitor(QObject *parent = nullptr);
    ~MediaMonitor() override;

    /**
     * Bắt đầu theo dõi. Phát changed() ngay sau lần đọc đầu, kể cả khi không có bài.
     */
    void start();

    /**
     * Ngừng theo dõi.
     */
    void stop();

    /**
     * Gửi lệnh cho trình phát, không chờ kết quả. Xong thì phát changed() dù bài có đổi hay không.
     *
     * @param command  Lệnh cần gửi
     * @param value    Giá trị đi kèm, lệnh không dùng thì bỏ qua
     */
    void run(Command command, quint32 value = 0);

signals:
    /**
     * Báo bài đang phát vừa đổi hoặc vừa tua. Trong lúc phát còn báo lại mỗi 10 giây.
     *
     * @param nowPlaying  Bài đang phát
     */
    void changed(const NowPlaying &nowPlaying);

private:
    class Worker;

    QThread m_thread;
    Worker *m_worker;
};
