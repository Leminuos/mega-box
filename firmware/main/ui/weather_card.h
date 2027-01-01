#pragma once

#include "lvgl.h"

#include "core/weather.h"

/**
 * @brief Tạo khối giờ và thời tiết
 *
 * @param[in] parent  Đối tượng chứa khối
 *
 * @return Khối vừa tạo, gọi weather_card_set() để hiện nội dung
 */
lv_obj_t *weather_card_create(lv_obj_t *parent);

/**
 * @brief Vẽ lại khối theo thời tiết mới.
 *
 * @param[in] card     Khối từ weather_card_create()
 * @param[in] weather  Thời tiết cần hiện
 */
void weather_card_set(lv_obj_t *card, const weather_t *weather);
