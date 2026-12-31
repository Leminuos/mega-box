#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

#include <optional>

#include "../device/Device.h"
#include "../platform/PingMonitor.h"
#include "../platform/SystemStats.h"
#include "PcStatsSettings.h"

struct NetworkSpeed {
    quint64 down = 0;   /* Tốc độ tải xuống, byte mỗi giây */
    quint64 up = 0;     /* Tốc độ tải lên, byte mỗi giây */
};

/**
 * Số liệu PC tại một thời điểm. Trường trống là chưa có, không đọc được hoặc đang tắt.
 */
struct PcStats {
    std::optional<int> cpuLoad;                       /* Tải CPU, 0 đến 100 */
    std::optional<int> cpuClock;                      /* Xung nhịp CPU, MHz */
    std::optional<SystemStats::MemoryUsage> memory;   /* Dung lượng RAM */
    std::optional<SystemStats::GpuUsage> gpu;         /* Số liệu GPU */
    std::optional<NetworkSpeed> network;              /* Tốc độ mạng */
    std::optional<int> ping;                          /* Độ trễ mạng, ms */
    std::optional<int> packetLoss;                    /* Tỉ lệ mất gói, 0 đến 100 */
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
     * Bắt đầu đọc. Tải CPU và tốc độ mạng có từ lần đọc thứ hai, vì phải so hai lần đọc.
     */
    void start();

    /**
     * Tạm dừng hoặc tiếp tục gửi số liệu sang box. App vẫn đọc số liệu như cũ.
     *
     * @param isPaused  true để tạm dừng
     */
    void setPaused(bool isPaused);

    /**
     * Lấy lựa chọn đang dùng.
     *
     * @return Lựa chọn đã lưu hoặc vừa đổi
     */
    const PcStatsSettings &settings() const;

    /**
     * Đổi lựa chọn, lưu lại và báo ngay cho box khi đang kết nối.
     *
     * @param settings  Toàn bộ lựa chọn mới
     */
    void setSettings(const PcStatsSettings &settings);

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
    quint8 enabledMetrics() const;
    std::optional<int> readCpuLoad();
    std::optional<NetworkSpeed> readNetworkSpeed();
    void logReadErrors(const PcStats &stats);
    void updateConnection(Device::State state);
    void updatePing();
    QByteArray createInfo(quint32 uptime) const;
    void sendInfo();
    void sendDisks();
    void sendStats(const PcStats &stats);

    Device *m_device;
    PcStatsSettings m_settings;
    QTimer m_timer;
    std::optional<SystemStats::CpuTimes> m_lastCpuTimes;
    std::optional<SystemStats::NetworkAdapter> m_lastNetworkAdapter;
    PingMonitor m_ping;
    QByteArray m_sentInfo;                            /* PC_INFO đã gửi, bỏ thời gian chạy */
    QElapsedTimer m_sinceDisksSent;
    QElapsedTimer m_sinceNetworkRead;
    bool m_hasReadError = false;
    bool m_isPaused = false;
};
