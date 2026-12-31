#pragma once

#include "../../services/PcStatsService.h"
#include "Page.h"

class CheckBox;
class ComboBox;
class QHBoxLayout;
class QVBoxLayout;
class SegmentedControl;
class Switch;
class TextLabel;

/**
 * Trang Theo dõi PC: số liệu hiện tại của PC và lựa chọn những gì hiện trên box.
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

    /**
     * Đổi các lựa chọn đang hiện.
     *
     * @param settings  Lựa chọn đang dùng
     */
    void setSettings(const PcStatsSettings &settings);

    /**
     * Đổi danh sách để chọn. Gọi sau setSettings() để giữ đúng mục đang chọn.
     *
     * @param disks     Tên các ổ đĩa đang có
     * @param adapters  Các card mạng đang có
     */
    void setDevices(
        const QStringList &disks,
        const QList<SystemStats::NetworkAdapter> &adapters
    );

signals:
    /**
     * Báo trang vừa được mở, lúc cần đọc lại danh sách ổ đĩa và card mạng.
     */
    void opened();

    /**
     * Báo người dùng vừa đổi lựa chọn.
     *
     * @param settings  Toàn bộ lựa chọn mới
     */
    void settingsEdited(const PcStatsSettings &settings);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void addMetrics(QVBoxLayout *layout);
    void addDataOptions(QVBoxLayout *layout);
    void changeMetrics();
    void changeDisks();
    void changeAdapter(int index);
    void changeInterval(int index);
    void showDisks();
    void updateDiskLimit();
    void showAdapters();

    TextLabel *m_cpuValue;
    TextLabel *m_gpuValue;
    TextLabel *m_memoryValue;
    TextLabel *m_networkValue;
    Switch *m_cpuSwitch;
    Switch *m_gpuSwitch;
    Switch *m_memorySwitch;
    Switch *m_networkSwitch;
    QHBoxLayout *m_diskLayout;
    QList<CheckBox *> m_diskBoxes;
    ComboBox *m_adapterBox;
    SegmentedControl *m_intervalControl;
    PcStatsSettings m_settings;
    QStringList m_disks;
    QList<SystemStats::NetworkAdapter> m_adapters;
};
