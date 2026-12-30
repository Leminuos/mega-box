#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

#include "../device/Device.h"

/**
 * Giữ giờ trên box khớp với giờ PC: gửi khi kết nối, gửi lại định kỳ và khi giờ PC bị đổi.
 */
class TimeService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ và bắt đầu theo dõi kết nối.
     *
     * @param device  Box nhận giờ, phải tồn tại lâu hơn dịch vụ
     */
    explicit TimeService(Device *device, QObject *parent = nullptr);

private:
    void updateConnection(Device::State state);
    void checkClock();
    void sendTime();

    Device *m_device;
    QTimer m_checkTimer;
    QElapsedTimer m_sinceSent;
    qint64 m_sentUtcMs = 0;
    int m_sentOffsetMin = 0;
};
