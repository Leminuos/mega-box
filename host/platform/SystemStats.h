#pragma once

#include <QString>
#include <QtGlobal>

#include <optional>

/**
 * Đọc số liệu của PC từ hệ điều hành.
 */
namespace SystemStats {

/**
 * Thời gian của mọi nhân CPU cộng lại, tính từ lúc PC khởi động. Chỉ dùng để so hai lần đọc.
 */
struct CpuTimes {
    quint64 idle = 0;    /* Thời gian rảnh */
    quint64 total = 0;   /* Tổng thời gian, gồm cả lúc rảnh */
};

struct CpuInfo {
    QString name;    /* Tên rút gọn, ví dụ "Core i5-11400H". Rỗng khi không đọc được */
    int cores = 0;   /* Số nhân vật lý. 0 khi không đọc được */
};

struct MemoryUsage {
    quint64 usedBytes = 0;    /* RAM đang dùng, byte */
    quint64 totalBytes = 0;   /* RAM hệ điều hành dùng được, byte */
};

struct GpuUsage {
    int load = 0;                     /* Tải, 0 đến 100 */
    std::optional<int> temperature;   /* Nhiệt độ, °C. Trống khi không đọc được */
};

/**
 * Số byte đã qua một card mạng. Chỉ dùng để so hai lần đọc của cùng một card.
 */
struct NetworkCounters {
    quint64 adapterId = 0;       /* Mã của card, giữ nguyên khi Windows đang chạy */
    quint64 receivedBytes = 0;
    quint64 sentBytes = 0;
};

/**
 * Đọc thời gian chạy của CPU.
 *
 * @return Thời gian cộng dồn, trống khi không đọc được
 */
std::optional<CpuTimes> readCpuTimes();

/**
 * Đọc tên và số nhân của CPU.
 *
 * @return Thông tin CPU, trường không đọc được thì để rỗng hoặc 0
 */
CpuInfo readCpuInfo();

/**
 * Đọc xung nhịp trung bình của các nhân CPU.
 *
 * @return Xung nhịp, MHz. Trống khi không đọc được
 */
std::optional<int> readCpuClock();

/**
 * Đọc dung lượng RAM.
 *
 * @return Dung lượng hiện tại, trống khi không đọc được
 */
std::optional<MemoryUsage> readMemoryUsage();

/**
 * Đọc tải và nhiệt độ của card NVIDIA đầu tiên.
 *
 * @return Số liệu hiện tại, trống khi không có card hoặc driver NVIDIA
 */
std::optional<GpuUsage> readGpuUsage();

/**
 * Đọc số byte đã qua card mạng đang ra internet. Có VPN thì vẫn đọc card thật bên dưới.
 *
 * @return Số byte cộng dồn, trống khi không có mạng
 */
std::optional<NetworkCounters> readNetworkCounters();

} // namespace SystemStats
