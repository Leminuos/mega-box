#pragma once

#include "lvgl.h"

/**
 * @brief Tạo trang GPU của màn Theo dõi PC, có biểu đồ 60 giây.
 *
 * @param[in] page  Trang chứa nội dung, rộng bằng màn hình
 */
void monitor_gpu_create(lv_obj_t *page);

/**
 * @brief Hiện số liệu mới nhất. Chỉ gọi khi trang còn tồn tại.
 */
void monitor_gpu_refresh(void);
