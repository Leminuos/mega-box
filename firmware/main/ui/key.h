#pragma once

#include <stdbool.h>

#include "lvgl.h"

/**
 * @brief Tạo nút nổi, lún xuống khi nhấn.
 *
 * @param[in] parent   Đối tượng chứa nút
 * @param[in] primary  true: nền màu nhấn, false: nền trắng
 * @param[in] width    Chiều ngang, pixel
 * @param[in] height   Chiều dọc, pixel
 *
 * @return Nút vừa tạo, bắt sự kiện LV_EVENT_CLICKED để xử lý khi chạm
 */
lv_obj_t *key_create(lv_obj_t *parent, bool primary, int32_t width, int32_t height);
