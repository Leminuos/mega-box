#pragma once

#include <QList>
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

struct DiskUsage {
    QString name;             /* Chữ cái của ổ, ví dụ "C" */
    quint64 usedBytes = 0;    /* Dung lượng đã dùng, byte */
    quint64 totalBytes = 0;   /* Tổng dung lượng, byte */
};

struct GpuInfo {
    QString name;               /* Tên rút gọn, ví dụ "RTX 4080". Rỗng khi không có card */
    quint64 vramBytes = 0;      /* Dung lượng VRAM, byte */
};

struct GpuUsage {
    int load = 0;                     /* Tải, 0 đến 100 */
    std::optional<int> temperature;   /* Nhiệt độ, °C. Trống khi không đọc được */
    std::optional<int> powerWatts;    /* Công suất, W. Trống khi card không báo */
    quint64 usedVramBytes = 0;        /* VRAM đang dùng, byte */
};

/**
 * Một card mạng. Số byte chỉ dùng để so hai lần đọc của cùng một card.
 */
struct NetworkAdapter {
    QString id;                  /* Mã của card, giữ nguyên sau khi khởi động lại Windows */
    QString name;                /* Tên trong Windows, ví dụ "Wi-Fi" */
    quint32 linkMbps = 0;        /* Tốc độ kết nối, Mbps. 0 khi không biết */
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
 * Đọc dung lượng các ổ đĩa cố định, không gồm USB, ổ mạng và đĩa quang.
 *
 * @return Các ổ theo thứ tự chữ cái, bỏ qua ổ không đọc được
 */
QList<DiskUsage> readDisks();

/**
 * Đọc thời gian PC đã chạy.
 *
 * @return Thời gian từ lúc Windows khởi động, giây
 */
quint32 readUptime();

/**
 * Đọc tên và dung lượng VRAM của card NVIDIA đầu tiên.
 *
 * @return Thông tin card, trường không đọc được thì để rỗng hoặc 0
 */
GpuInfo readGpuInfo();

/**
 * Đọc số liệu hiện tại của card NVIDIA đầu tiên.
 *
 * @return Số liệu hiện tại, trống khi không có card hoặc driver NVIDIA
 */
std::optional<GpuUsage> readGpuUsage();

/**
 * Đọc một card mạng.
 *
 * @param id  Mã của card. Rỗng thì đọc card đang ra internet, có VPN vẫn lấy card thật bên dưới
 * @return Card cần đọc, trống khi card đó không có mạng
 */
std::optional<NetworkAdapter> readNetworkAdapter(const QString &id);

/**
 * Liệt kê các card mạng thật, không gồm VPN và máy ảo.
 *
 * @return Các card theo tên, card chưa có mạng thì linkMbps là 0
 */
QList<NetworkAdapter> readNetworkAdapters();

} // namespace SystemStats
