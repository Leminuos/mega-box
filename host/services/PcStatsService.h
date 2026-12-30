#pragma once

#include <QObject>
#include <QTimer>

#include <optional>

#include "../platform/SystemStats.h"

/**
 * Số liệu PC tại một thời điểm. Trường trống là chưa có hoặc không đọc được.
 */
struct PcStats {
    std::optional<int> cpuLoad;                       /* Tải CPU, 0 đến 100 */
    std::optional<SystemStats::MemoryUsage> memory;   /* Dung lượng RAM */
};

/**
 * Đọc số liệu PC theo chu kỳ, không phụ thuộc vào kết nối với box.
 */
class PcStatsService : public QObject
{
    Q_OBJECT

public:
    explicit PcStatsService(QObject *parent = nullptr);

    /**
     * Bắt đầu đọc. Tải CPU có từ lần đọc thứ hai, vì phải so hai lần đọc.
     */
    void start();

signals:
    /**
     * Báo vừa đọc xong số liệu.
     *
     * @param stats  Số liệu mới
     */
    void statsChanged(const PcStats &stats);

private:
    void readStats();
    std::optional<int> readCpuLoad();
    void logReadErrors(const PcStats &stats);

    QTimer m_timer;
    std::optional<SystemStats::CpuTimes> m_lastCpuTimes;
    bool m_hasReadError = false;
};
