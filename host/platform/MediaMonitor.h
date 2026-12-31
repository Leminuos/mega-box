#pragma once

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

    State state = State::None;
    QString title;                  /* Rỗng khi trình phát không cho biết */
    QString artist;                 /* Rỗng khi trình phát không cho biết */
    QString album;                  /* Rỗng khi trình phát không cho biết */
    bool canSkipPrevious = false;   /* Lùi bài được */
    bool canSkipNext = false;       /* Chuyển bài được */

    bool operator==(const NowPlaying &other) const;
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
     */
    void run(Command command);

signals:
    /**
     * Báo bài đang phát vừa đổi.
     *
     * @param nowPlaying  Bài đang phát
     */
    void changed(const NowPlaying &nowPlaying);

private:
    class Worker;

    QThread m_thread;
    Worker *m_worker;
};
