#pragma once

#include "../../services/PcStatsService.h"
#include "Page.h"

class TextLabel;

/**
 * Trang Theo dõi PC: số liệu hiện tại của PC.
 */
class MonitorPage : public Page
{
    Q_OBJECT

public:
    explicit MonitorPage(QWidget *parent = nullptr);

    /**
     * Đổi số liệu đang hiện.
     *
     * @param stats  Số liệu mới, trường trống thì hiện dấu gạch
     */
    void setStats(const PcStats &stats);

private:
    TextLabel *m_cpuValue;
    TextLabel *m_gpuValue;
    TextLabel *m_memoryValue;
    TextLabel *m_networkValue;
};
