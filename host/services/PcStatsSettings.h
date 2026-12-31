#pragma once

#include <QString>
#include <QStringList>

#include <optional>

/**
 * Lựa chọn của người dùng cho phần Theo dõi PC, lưu trên PC.
 */
struct PcStatsSettings {
    static constexpr int MaxDisks = 3;   /* Số ổ đĩa nhiều nhất box hiện được */

    bool isCpuOn = true;
    bool isGpuOn = true;
    bool isMemoryOn = true;
    bool isNetworkOn = true;
    std::optional<QStringList> disks;    /* Tên các ổ được chọn. Trống thì lấy những ổ đầu tiên */
    QString adapterId;                   /* Mã card mạng. Rỗng thì tự lấy card đang ra internet */
    int intervalSeconds = 1;             /* Chu kỳ đọc và gửi: 1, 2 hoặc 5 giây */

    /**
     * Đọc lựa chọn đã lưu.
     *
     * @return Lựa chọn đã lưu, mục chưa lưu hoặc không hợp lệ thì dùng giá trị mặc định
     */
    static PcStatsSettings load();

    /**
     * Lưu mọi lựa chọn.
     */
    void save() const;

    /**
     * Lọc ra các ổ đĩa sẽ hiện trên box.
     *
     * @param available  Tên các ổ đang có
     * @return Tối đa MaxDisks ổ, giữ thứ tự của available
     */
    QStringList selectDisks(const QStringList &available) const;
};
