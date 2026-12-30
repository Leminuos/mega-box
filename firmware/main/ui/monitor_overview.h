#pragma once

#include <stdint.h>

#include "lvgl.h"

/**
 * @brief Callback khi chạm một ô.
 *
 * @param[in] index  Thứ tự ô: 0 CPU, 1 GPU, 2 RAM, 3 NET
 */
typedef void (*monitor_tile_cb_t)(uint32_t index);

/**
 * @brief Tạo trang tổng quan của màn Theo dõi PC, gồm bốn ô số liệu.
 *
 * @param[in] page        Trang chứa các ô, rộng bằng màn hình
 * @param[in] on_clicked  Callback khi chạm một ô
 */
void monitor_overview_create(lv_obj_t *page, monitor_tile_cb_t on_clicked);

/**
 * @brief Hiện số liệu mới nhất. Chỉ gọi khi trang còn tồn tại.
 */
void monitor_overview_refresh(void);
