#pragma once

#include "lvgl.h"

/**
 * @brief Tạo trang Bộ nhớ của màn Theo dõi PC, gồm RAM, VRAM và các ổ đĩa.
 *
 * @param[in] page  Trang chứa nội dung, rộng bằng màn hình
 */
void monitor_memory_create(lv_obj_t *page);

/**
 * @brief Hiện số liệu mới nhất. Chỉ gọi khi trang còn tồn tại.
 */
void monitor_memory_refresh(void);
