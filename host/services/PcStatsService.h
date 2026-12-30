#pragma once

#include <QObject>
#include <QTimer>

#include <optional>

#include "../device/Device.h"
#include "../platform/SystemStats.h"

/**
 * Số liệu PC tại một thời điểm. Trường trống là chưa có hoặc không đọc được.
 */
struct PcStats {
    std::optional<int> cpuLoad;                       /* Tải CPU, 0 đến 100 */
    std::optional<SystemStats::MemoryUsage> memory;   /* Dung lượng RAM */
};

/**
 * Đọc số liệu PC theo chu kỳ và gửi sang box khi đang kết nối.
 */
class PcStatsService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ, chưa đọc gì tới khi gọi start().
     *
     * @param device  Box nhận số liệu, phải tồn tại lâu hơn dịch vụ
     */
    explicit PcStatsService(Device *device, QObject *parent = nullptr);

    /**
     * Bắt đầu đọc. Tải CPU có từ lần đọc thứ hai, vì phải so hai lần đọc.
     */
    void start();

    /**
     * Tạm dừng hoặc tiếp tục gửi số liệu sang box. App vẫn đọc số liệu như cũ.
     *
     * @param isPaused  true để tạm dừng
     */
    void setPaused(bool isPaused);

signals:
    /**
     * Báo vừa đọc xong số liệu.
     *
     * @param stats  Số liệu mới
     */
    void statsChanged(const PcStats &stats);

    /**
     * Báo vừa tạm dừng hoặc tiếp tục gửi.
     *
     * @param isPaused  true khi đang tạm dừng
     */
    void pausedChanged(bool isPaused);

private:
    void readStats();
    std::optional<int> readCpuLoad();
    void logReadErrors(const PcStats &stats);
    void updateConnection(Device::State state);
    void sendInfo();
    void sendStats(const PcStats &stats);

    Device *m_device;
    QTimer m_timer;
    std::optional<SystemStats::CpuTimes> m_lastCpuTimes;
    bool m_hasReadError = false;
    bool m_isPaused = false;
};
