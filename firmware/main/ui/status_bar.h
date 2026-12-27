#pragma once

#define STATUS_BAR_HEIGHT   20   /**< Chiều cao thanh trạng thái, pixel */

/**
 * @brief Hiện thanh trạng thái, phần trăm pin là "--%" tới khi có số thật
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
