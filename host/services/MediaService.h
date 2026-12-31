#pragma once

#include <QObject>

#include "../device/Device.h"
#include "../platform/MediaMonitor.h"

class TransferService;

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
     * @param device     Box nhận bài đang phát, phải tồn tại lâu hơn dịch vụ
     * @param transfers  Dùng để gửi ảnh bìa, phải tồn tại lâu hơn dịch vụ
     */
    MediaService(Device *device, TransferService *transfers, QObject *parent = nullptr);

private:
    void updateConnection(Device::State state);
    void sendNowPlaying(const NowPlaying &nowPlaying);
    void setCover(const QImage &cover);
    void sendCover(quint8 kind, quint32 coverId);
    void logSong(const NowPlaying &nowPlaying);
    void runCommand(quint8 command, quint32 value);

    Device *m_device;
    TransferService *m_transfers;
    MediaMonitor m_monitor;
    QImage m_cover;
    QByteArray m_coverPixels;   /* Ảnh bìa theo định dạng của box, rỗng khi không có */
    quint32 m_coverId = 0;
    NowPlaying m_logged;        /* Bài đã ghi vào log gần nhất */
};
