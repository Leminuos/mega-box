#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Âm lượng tổng của PC
 */
typedef struct {
    bool is_known;     /**< false khi chưa kết nối hoặc PC không có loa, khi đó bỏ qua các trường khác */
    uint8_t percent;   /**< Âm lượng, 0 đến 100 */
    bool is_muted;     /**< PC đang tắt tiếng */
} pc_volume_t;

/**
 * @brief Lưu âm lượng PC vừa nhận. Gọi được từ mọi task.
 *
 * @param[in] volume  Âm lượng PC
 */
void pc_volume_set(const pc_volume_t *volume);

/**
 * @brief Bỏ âm lượng đang có, dùng khi mất kết nối. Gọi được từ mọi task.
 */
void pc_volume_clear(void);

/**
 * @brief Lấy âm lượng PC. Gọi được từ mọi task.
 *
 * @return Bản nhận gần nhất, is_known là false khi chưa nhận được
 */
pc_volume_t pc_volume_get(void);
