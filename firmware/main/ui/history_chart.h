#pragma once

#include <stdint.h>

#include "lvgl.h"

/**
 * @brief Tạo thẻ biểu đồ đường 60 giây, chưa có đường nào. Thang đo ban đầu là 0 đến 100.
 *
 * @param[in] parent  Đối tượng chứa thẻ
 *
 * @return Thẻ vừa tạo, 304x106 pixel
 */
lv_obj_t *history_chart_create(lv_obj_t *parent);

/**
 * @brief Thêm một đường, vùng dưới đường được tô nhạt cùng màu.
 *
 * @param[in] card   Thẻ từ history_chart_create()
 * @param[in] color  Màu của đường
 *
 * @return Đường vừa thêm, dùng cho history_chart_set()
 */
lv_chart_series_t *history_chart_add_line(lv_obj_t *card, lv_color_t color);

/**
 * @brief Đổi thang đo.
 *
 * @param[in] card  Thẻ từ history_chart_create()
 * @param[in] max   Giá trị ở đỉnh biểu đồ, đáy luôn là 0. Nhỏ hơn 20 triệu để phép tính không tràn số
 */
void history_chart_set_max(lv_obj_t *card, int32_t max);

/**
 * @brief Vẽ lại một đường.
 *
 * @param[in] card    Thẻ từ history_chart_create()
 * @param[in] line    Đường từ history_chart_add_line()
 * @param[in] values  PC_STATS_HISTORY số, cũ nhất đứng đầu, lấy từ pc_stats_get_history()
 */
void history_chart_set(lv_obj_t *card, lv_chart_series_t *line, const int32_t *values);
