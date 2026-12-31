#pragma once

#include <stdint.h>

#include "lvgl.h"

/**
 * @brief Tạo thẻ biểu đồ đường của 60 số đo gần nhất, chưa có đường nào. Thang đo ban đầu là 0 đến 100.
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
 * @brief Đổi khoảng thời gian ghi dưới biểu đồ.
 *
 * @param[in] card        Thẻ từ history_chart_create()
 * @param[in] interval_s  Khoảng cách giữa hai số đo, giây. 0: không biết, coi như 1
 */
void history_chart_set_interval(lv_obj_t *card, uint8_t interval_s);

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
