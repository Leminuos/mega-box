#pragma once

#include <stdbool.h>

#define STATUS_BAR_HEIGHT   20   /**< Chiều cao thanh trạng thái, pixel */

/**
 * @brief Hiện thanh trạng thái ở dạng mất kết nối, phần trăm pin là "--%" tới khi có số thật.
 *
 * @note Gọi sau clock_text_start().
 */
void status_bar_create(void);

/**
 * @brief Đổi tên màn ở giữa thanh trạng thái.
 *
 * @param[in] title  Tên màn, chuỗi rỗng thì không hiện gì
 */
void status_bar_set_title(const char *title);

/**
 * @brief Cập nhật biểu tượng và phần trăm pin.
 *
 * @note Gọi sau status_bar_create(). Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 *
 * @param[in] percent  Phần trăm pin, 0 đến 100
 */
void status_bar_set_battery(int percent);

/**
 * @brief Đổi màu theo kết nối với PC. Mất kết nối thì thanh màu đỏ và có biểu tượng PC gạch chéo.
 *
 * @note Gọi sau status_bar_create(). Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 *
 * @param[in] is_connected  true nếu app trên PC đang kết nối
 */
void status_bar_set_connected(bool is_connected);
