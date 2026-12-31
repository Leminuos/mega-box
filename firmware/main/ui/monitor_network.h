#pragma once

#include "lvgl.h"

/**
 * @brief Tạo trang Mạng của màn Theo dõi PC, có biểu đồ tải xuống và tải lên trong 60 giây.
 *
 * @param[in] page  Trang chứa nội dung, rộng bằng màn hình
 */
void monitor_network_create(lv_obj_t *page);

/**
 * @brief Hiện số liệu mới nhất. Chỉ gọi khi trang còn tồn tại.
 */
void monitor_network_refresh(void);
