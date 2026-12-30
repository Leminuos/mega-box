#pragma once

#include <stdint.h>

/**
 * @brief Số liệu PC đang có
 */
typedef struct {
    int32_t cpu_percent;    /**< Tải CPU, 0 đến 100. -1: không có */
    int32_t ram_used_mb;    /**< RAM đang dùng, MB. -1: không có */
    int32_t ram_total_mb;   /**< Dung lượng RAM, MB. Luôn lớn hơn 0 khi ram_used_mb khác -1 */
} pc_stats_t;

/**
 * @brief Lưu phần ít thay đổi. Chưa gọi hàm này thì chưa có số liệu nào.
 *
 * @param[in] interval_s    Chu kỳ app gửi số liệu, giây
 * @param[in] ram_total_mb  Dung lượng RAM, MB. 0: không biết
 */
void pc_stats_set_info(uint8_t interval_s, uint32_t ram_total_mb);

/**
 * @brief Lưu số liệu vừa nhận. Gọi được từ mọi task.
 *
 * @param[in] cpu_percent  Tải CPU, trên 100 là không đọc được
 * @param[in] ram_used_mb  RAM đang dùng, MB. UINT32_MAX: không đọc được
 */
void pc_stats_update(uint8_t cpu_percent, uint32_t ram_used_mb);

/**
 * @brief Bỏ số liệu đang có, dùng khi mất kết nối. Phần ít thay đổi vẫn được giữ.
 */
void pc_stats_clear(void);

/**
 * @brief Lấy số liệu hiện tại. Gọi được từ mọi task.
 *
 * @param[out] out_stats  Số liệu, mọi trường là -1 nếu quá 3 chu kỳ chưa nhận được số mới
 */
void pc_stats_get(pc_stats_t *out_stats);
