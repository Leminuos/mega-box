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

/**
 * @brief Đổi màu nút, dùng cho nhóm nút chọn một.
 *
 * @param[in] key      Nút từ key_create()
 * @param[in] primary  true: nền màu nhấn, false: nền trắng
 */
void key_set_primary(lv_obj_t *key, bool primary);

/**
 * @brief Cho phép hoặc khóa nút. Nút bị khóa thì mờ đi và không nhận chạm.
 *
 * @param[in] key      Nút từ key_create()
 * @param[in] enabled  true: nhận chạm
 */
void key_set_enabled(lv_obj_t *key, bool enabled);
