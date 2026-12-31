#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

/**
 * @brief Tạo dãy chấm chỉ trang, chấm đầu là trang đang xem.
 *
 * @param[in] parent       Đối tượng chứa
 * @param[in] page_count   Số trang
 * @param[in] is_vertical  true: xếp từ trên xuống, false: xếp từ trái sang phải
 *
 * @return Dãy chấm vừa tạo
 */
lv_obj_t *page_dots_create(lv_obj_t *parent, uint32_t page_count, bool is_vertical);

/**
 * @brief Đổi trang đang xem.
 *
 * @param[in] dots  Đối tượng từ page_dots_create()
 * @param[in] page  Trang đang xem, tính từ 0
 */
void page_dots_set_current(lv_obj_t *dots, uint32_t page);
