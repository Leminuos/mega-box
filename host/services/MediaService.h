#pragma once

#include <QObject>

#include "../device/Device.h"
#include "../platform/MediaMonitor.h"

/**
 * Gửi bài đang phát trên PC sang box và chuyển lệnh điều khiển nhạc của box cho trình phát.
 */
class MediaService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ, tự theo dõi trình phát trong lúc box đang kết nối.
     *
     * @param device  Box nhận bài đang phát, phải tồn tại lâu hơn dịch vụ
     */
    explicit MediaService(Device *device, QObject *parent = nullptr);

private:
    void updateConnection(Device::State state);
    void sendNowPlaying(const NowPlaying &nowPlaying);
    void runCommand(quint8 command);

    Device *m_device;
    MediaMonitor m_monitor;
};
