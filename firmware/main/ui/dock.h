#pragma once

#include <stdbool.h>

#include "ui/screens.h"

#define DOCK_EDGE_HEIGHT   40   /**< Chiều cao vùng bắt đầu vuốt lên ở mép dưới, pixel */

/**
 * @brief Tạo dock nổi ở trạng thái ẩn và vạch gợi ý ở mép dưới
 *
 * Vuốt lên từ mép dưới thì mở dock. Chạm một nút thì mở màn tương ứng rồi đóng dock,
 * chạm ra ngoài hoặc để yên vài giây thì chỉ đóng.
 *
 * @note Gọi một lần, sau ui_init(). Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 */
void dock_create(void);

/**
 * @brief Kiểm tra một chế độ có nút trên dock không, không tính ⋮ và Cài đặt.
 *
 * @param[in] screen  Màn của chế độ
 *
 * @return true nếu chế độ có trên dock
 */
bool dock_has_mode(screen_id_t screen);
