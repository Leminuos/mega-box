#pragma once

#include <stdint.h>

#define PC_STATS_UNKNOWN    INT32_MIN   /**< Không có số liệu */

/**
 * @brief Số liệu PC, trường không có số liệu thì bằng PC_STATS_UNKNOWN
 */
typedef struct {
    int32_t cpu_percent;    /**< Tải CPU, 0 đến 100 */
    int32_t cpu_temp;       /**< Nhiệt độ CPU, °C */
    int32_t gpu_percent;    /**< Tải GPU, 0 đến 100 */
    int32_t gpu_temp;       /**< Nhiệt độ GPU, °C */
    int32_t ram_used_mb;    /**< RAM đang dùng, MB */
    int32_t ram_total_mb;   /**< Dung lượng RAM, MB. Luôn lớn hơn 0 khi có ram_used_mb */
    int32_t net_down;       /**< Tốc độ tải xuống, byte mỗi giây */
    int32_t net_up;         /**< Tốc độ tải lên, byte mỗi giây */
    int32_t net_down_peak;  /**< Tốc độ tải xuống cao nhất trong 60 số liệu gần nhất, byte mỗi giây */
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
 * @param[in] stats  Số liệu mới, bỏ qua ram_total_mb và net_down_peak
 */
void pc_stats_update(const pc_stats_t *stats);

/**
 * @brief Bỏ số liệu đang có, dùng khi mất kết nối. Phần ít thay đổi vẫn được giữ.
 */
void pc_stats_clear(void);

/**
 * @brief Lấy số liệu hiện tại. Gọi được từ mọi task.
 *
 * @param[out] out_stats  Số liệu, mọi trường là PC_STATS_UNKNOWN nếu quá 3 chu kỳ chưa nhận được số mới
 */
void pc_stats_get(pc_stats_t *out_stats);
