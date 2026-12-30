#pragma once

#include <stdint.h>

#include "lvgl.h"

/**
 * @brief Tạo thẻ biểu đồ đường 60 giây, thang đo 0 đến 100.
 *
 * @param[in] parent  Đối tượng chứa thẻ
 * @param[in] color   Màu của đường
 *
 * @return Thẻ vừa tạo, 304x106 pixel
 */
lv_obj_t *history_chart_create(lv_obj_t *parent, lv_color_t color);

/**
 * @brief Vẽ lại biểu đồ.
 *
 * @param[in] card    Thẻ từ history_chart_create()
 * @param[in] values  PC_STATS_HISTORY số, cũ nhất đứng đầu, lấy từ pc_stats_get_history()
 */
void history_chart_set(lv_obj_t *card, const int32_t *values);
