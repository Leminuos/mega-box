#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "core/media.h"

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

/**
 * @brief Gửi lệnh điều khiển nhạc cho app. Gửi được thì không báo gì, bài đang phát sẽ tự cập nhật.
 *
 * @param[in] command  Lệnh cần gửi
 * @param[in] value    Giá trị đi kèm, bằng 0 nếu lệnh không dùng
 */
void remote_control_media(media_command_t command, uint32_t value);

/**
 * @brief Đổi âm lượng tổng của PC. Gọi liên tiếp thì chỉ giá trị mới nhất được gửi.
 *
 * @param[in] percent  Âm lượng, 0 đến 100
 * @param[in] muted    true: tắt tiếng
 */
void remote_set_pc_volume(uint8_t percent, bool muted);

/**
 * @brief Xóa mọi thông báo. Đang kết nối thì nhờ app xóa trên PC, app xóa xong danh sách trên box mới trống.
 */
void remote_clear_notifications(void);
