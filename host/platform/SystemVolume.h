#pragma once

#include <optional>

/**
 * Âm lượng tổng của PC, là âm lượng của loa mà Windows đang chọn.
 * Chỉ gọi từ luồng giao diện.
 */
namespace SystemVolume {

struct Volume {
    int percent = 0;        /* 0 đến 100 */
    bool isMuted = false;   /* Đang tắt tiếng, percent vẫn giữ nguyên */

    bool operator==(const Volume &other) const
    {
        return percent == other.percent && isMuted == other.isMuted;
    }
};

/**
 * Đọc âm lượng hiện tại.
 *
 * @return Trống khi PC không có loa nào
 */
std::optional<Volume> read();

/**
 * Đổi âm lượng.
 *
 * @param volume  Âm lượng mới
 * @return true nếu Windows đã nhận
 */
bool set(const Volume &volume);

} // namespace SystemVolume
