#pragma once

#include <stdint.h>

#include "core/pc_stats.h"
#include "lvgl.h"

/**
 * @brief Callback khi chạm một ô.
 *
 * @param[in] part  Thông số của ô
 */
typedef void (*monitor_tile_cb_t)(pc_part_t part);

/**
 * @brief Tạo trang tổng quan của màn Theo dõi PC, mỗi thông số đang bật có một ô.
 *
 * @param[in] page        Trang chứa các ô, rộng bằng màn hình
 * @param[in] parts       Thông số đang bật, xem pc_info_t
 * @param[in] on_clicked  Callback khi chạm một ô
 */
void monitor_overview_create(lv_obj_t *page, uint8_t parts, monitor_tile_cb_t on_clicked);

/**
 * @brief Hiện số liệu mới nhất. Chỉ gọi khi trang còn tồn tại.
 */
void monitor_overview_refresh(void);
