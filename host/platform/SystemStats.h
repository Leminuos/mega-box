#pragma once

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

struct MemoryUsage {
    quint64 usedBytes = 0;    /* RAM đang dùng, byte */
    quint64 totalBytes = 0;   /* RAM hệ điều hành dùng được, byte */
};

/**
 * Đọc thời gian chạy của CPU.
 *
 * @return Thời gian cộng dồn, trống khi không đọc được
 */
std::optional<CpuTimes> readCpuTimes();

/**
 * Đọc dung lượng RAM.
 *
 * @return Dung lượng hiện tại, trống khi không đọc được
 */
std::optional<MemoryUsage> readMemoryUsage();

} // namespace SystemStats
