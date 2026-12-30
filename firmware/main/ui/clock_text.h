#pragma once

#include "lvgl.h"

/**
 * @brief Bắt đầu cập nhật giờ và ngày cho các nhãn.
 */
void clock_text_start(void);

/**
 * @brief Cho nhãn luôn hiện giờ hiện tại, dạng "14:32". Chưa có giờ thì hiện "--:--".
 *
 * @param[in] label  Nhãn cần hiện, xóa nhãn thì tự ngừng cập nhật
 */
void clock_text_bind_time(lv_obj_t *label);

/**
 * @brief Cho nhãn luôn hiện ngày hiện tại, dạng "THỨ HAI · 21 THG 12". Chưa có giờ thì để trống.
 *
 * @param[in] label  Nhãn cần hiện, xóa nhãn thì tự ngừng cập nhật
 */
void clock_text_bind_date(lv_obj_t *label);
