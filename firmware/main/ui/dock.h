#pragma once

/**
 * @brief Tạo dock nổi ở trạng thái ẩn, nằm trên mọi màn.
 *
 * Chạm một nút thì mở màn tương ứng rồi đóng dock, chạm ra ngoài thì chỉ đóng.
 *
 * @note Gọi một lần. Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 */
void dock_create(void);

/**
 * @brief Mở dock, nút của màn đang mở được tô sáng.
 *
 * @note Gọi sau dock_create(). Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 */
void dock_open(void);

/**
 * @brief Đóng dock.
 *
 * @note Gọi sau dock_create(). Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 */
void dock_close(void);
