#pragma once

#include <QObject>
#include <QTimer>

#include <optional>

#include "../device/Device.h"
#include "../platform/SystemVolume.h"

/**
 * Gửi âm lượng PC sang box và đổi âm lượng PC khi người dùng kéo thanh trượt trên box.
 */
class AudioService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ, tự theo dõi âm lượng trong lúc box đang kết nối.
     *
     * @param device  Box nhận âm lượng, phải tồn tại lâu hơn dịch vụ
     */
    explicit AudioService(Device *device, QObject *parent = nullptr);

private:
    void updateConnection(Device::State state);
    void checkVolume();
    void setVolume(quint8 channelId, int percent, bool isMuted);
    void sendVolume();

    Device *m_device;
    QTimer m_checkTimer;
    std::optional<SystemVolume::Volume> m_volume;   /* Bản gửi gần nhất, trống khi PC không có loa */
};
