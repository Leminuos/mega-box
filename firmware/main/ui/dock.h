#pragma once

/**
 * @brief Tạo dock nổi ở trạng thái ẩn và vạch gợi ý ở mép dưới
 *
 * Vuốt lên từ mép dưới thì mở dock. Chạm một nút thì mở màn tương ứng rồi đóng dock,
 * chạm ra ngoài hoặc để yên vài giây thì chỉ đóng.
 *
 * @note Gọi một lần, sau ui_init(). Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 */
void dock_create(void);
