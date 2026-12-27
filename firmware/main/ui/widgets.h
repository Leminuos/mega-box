#pragma once

#include <stdbool.h>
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
 * @brief Thêm viền và bóng đổ cho thẻ nổi trên màn, ví dụ dock.
 *
 * @param[in] obj  Đối tượng cần thêm
 */
void floating_style_add(lv_obj_t *obj);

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

/**
 * @brief Tạo thanh trượt ngang.
 *
 * @param[in] parent  Đối tượng chứa thanh trượt
 * @param[in] width   Chiều dài, pixel
 * @param[in] min     Giá trị ở đầu trái
 * @param[in] max     Giá trị ở đầu phải
 *
 * @return Thanh trượt, bắt LV_EVENT_VALUE_CHANGED khi kéo và LV_EVENT_RELEASED khi thả tay
 */
lv_obj_t *slider_create(lv_obj_t *parent, int32_t width, int32_t min, int32_t max);

/**
 * @brief Tạo công tắc bật/tắt.
 *
 * @param[in] parent  Đối tượng chứa công tắc
 * @param[in] on      Trạng thái ban đầu
 *
 * @return Công tắc, bắt LV_EVENT_VALUE_CHANGED rồi xem LV_STATE_CHECKED
 */
lv_obj_t *switch_create(lv_obj_t *parent, bool on);
