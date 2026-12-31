#pragma once

#include <stdint.h>

/**
 * @brief Đăng ký nhận lệnh từ app: hỏi trạng thái, đổi cài đặt, đổi màn, khởi động lại, xem
 *        trước màn hình.
 *
 * @note Gọi một lần, trước khi mở kênh nối PC. Lệnh đến trước remote_start() được giữ lại.
 */
void remote_init(void);

/**
 * @brief Bắt đầu trả lời app và báo mỗi khi box đổi màn hoặc đổi cài đặt.
 *
 * @note Gọi một lần, sau khi đã mở màn đầu tiên và không giữ lvgl_port_lock().
 */
void remote_start(void);

/**
 * @brief Báo thông tin box vừa đổi để gửi lại cho app. Gọi được từ mọi task.
 */
void remote_info_changed(void);

/**
 * @brief Báo app người dùng vừa chạm một phím macro, rồi hiện kết quả trên màn hình.
 *
 * @param[in] key_id  Mã phím
 */
void remote_press_macro(uint16_t key_id);
