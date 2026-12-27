#pragma once

#include <stdint.h>

#include "lvgl.h"

/**
 * @brief Tạo hộp, bo góc.
 *
 * @param[in] parent  Đối tượng chứa hộp
 * @param[in] width   Chiều ngang, pixel
 * @param[in] height  Chiều dọc, pixel
 * @param[in] radius  Bán kính góc, pixel
 * @param[in] color   Màu nền
 *
 * @return Hộp vừa tạo
 */
lv_obj_t *box_create(lv_obj_t *parent, int32_t width, int32_t height, int32_t radius, lv_color_t color);

/**
 * @brief Tạo biểu tượng.
 *
 * @param[in] parent  Đối tượng chứa biểu tượng
 * @param[in] source  Ảnh trong ui/icons
 * @param[in] color   Màu tô
 *
 * @return Biểu tượng vừa tạo
 */
lv_obj_t *icon_create(lv_obj_t *parent, const lv_image_dsc_t *source, lv_color_t color);

/**
 * @brief Tạo chữ bằng font manrope_12_bold.
 *
 * @param[in] parent  Đối tượng chứa chữ
 * @param[in] text    Nội dung
 * @param[in] color   Màu chữ
 *
 * @return Nhãn chữ vừa tạo
 */
lv_obj_t *text_create(lv_obj_t *parent, const char *text, lv_color_t color);
