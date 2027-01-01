#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

/**
 * @file
 * @brief Khung chung của các màn trong Cài đặt.
 */

#define SETTINGS_ROW_WIDTH      304   /**< Chiều ngang một dòng, pixel */
#define SETTINGS_ROW_HEIGHT     40    /**< Chiều cao một dòng, pixel */
#define SETTINGS_ROW_PADDING    10    /**< Khoảng cách từ mép dòng tới nội dung, pixel */
#define SETTINGS_OPTION_GAP     4     /**< Khoảng cách giữa hai nút lựa chọn, pixel */
#define SETTINGS_PAGE_LIST_Y    64    /**< Mép trên của danh sách trong một nhóm, dưới tiêu đề, pixel */

/**
 * @brief Tạo màn của một nhóm: tiêu đề và nút quay lại danh sách nhóm.
 *
 * @param[in] title  Tên nhóm
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *settings_page_create(const char *title);

/**
 * @brief Tạo thẻ trắng có viền.
 *
 * @param[in] screen  Màn chứa thẻ
 * @param[in] x       Mép trái, tính từ lề trái của nội dung, pixel
 * @param[in] y       Mép trên, tính từ đỉnh màn hình, pixel
 * @param[in] width   Chiều ngang, pixel
 * @param[in] height  Chiều cao, pixel
 *
 * @return Thẻ vừa tạo
 */
lv_obj_t *settings_card_create(lv_obj_t *screen, int32_t x, int32_t y, int32_t width, int32_t height);

/**
 * @brief Tạo khung trắng chứa các dòng.
 *
 * @param[in] screen     Màn chứa khung
 * @param[in] y          Mép trên của khung, pixel
 * @param[in] row_count  Số dòng
 *
 * @return Khung vừa tạo
 */
lv_obj_t *settings_list_create(lv_obj_t *screen, int32_t y, int32_t row_count);

/**
 * @brief Tạo một dòng có biểu tượng và tên bên trái, phần bên phải để trống.
 *
 * @param[in] list   Khung từ settings_list_create()
 * @param[in] index  Thứ tự dòng, từ 0
 * @param[in] icon   Biểu tượng 15 pixel
 * @param[in] name   Tên dòng
 *
 * @return Dòng vừa tạo, chưa nhận chạm
 */
lv_obj_t *settings_row_create(lv_obj_t *list, int32_t index, const lv_image_dsc_t *icon, const char *name);

/**
 * @brief Tạo thanh trượt 0 đến 100 ở bên phải một dòng, kèm số phần trăm tự đổi theo.
 *
 * @param[in] row      Dòng từ settings_row_create()
 * @param[in] percent  Giá trị ban đầu
 *
 * @return Thanh trượt, bắt sự kiện như slider_create()
 */
lv_obj_t *settings_slider_create(lv_obj_t *row, int32_t percent);

/**
 * @brief Tạo một nút lựa chọn nhỏ ở bên phải một dòng.
 *
 * @param[in] row             Dòng từ settings_row_create()
 * @param[in] right_position  Thứ tự tính từ mép phải, từ 0
 * @param[in] width           Chiều ngang, giống nhau ở mọi nút trong dòng, pixel
 * @param[in] label           Chữ trên nút
 *
 * @return Nút vừa tạo, chưa được chọn
 */
lv_obj_t *settings_option_create(lv_obj_t *row, int32_t right_position, int32_t width, const char *label);

/**
 * @brief Đổi nút giữa đang chọn và không chọn.
 *
 * @param[in] option    Nút từ settings_option_create()
 * @param[in] selected  true nếu đang chọn
 */
void settings_option_set_selected(lv_obj_t *option, bool selected);
