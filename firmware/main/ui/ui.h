#pragma once

#include "esp_err.h"

/**
 * @brief Khởi động LVGL với màn hình và cảm ứng của board.
 *
 * LVGL chạy ở task riêng. Gọi hàm lv_*() từ task khác thì phải giữ khóa bằng
 * lvgl_port_lock() và lvgl_port_unlock().
 *
 * @note Chỉ gọi một lần, sau board_init().
 *
 * @return
 *      - ESP_OK: khởi động thành công
 *      - ESP_FAIL: không thêm được màn hình hoặc cảm ứng, thường do thiếu RAM
 *      - Mã lỗi khác: từ esp_lvgl_port
 */
esp_err_t ui_init(void);
