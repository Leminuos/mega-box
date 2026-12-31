#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "protocol/frame.h"

#define SETTINGS_PAYLOAD_SIZE   7   /**< Số byte payload của MSG_SETTINGS và MSG_SET_SETTINGS */

/**
 * @brief Callback báo vừa có kết nối hoặc vừa mất kết nối, chạy trong task gọi link_handle_*().
 */
typedef void (*link_changed_cb_t)(void);

/**
 * @brief Các việc của app dành cho giao diện. Chạy trong task gọi link_handle_*(), phải trả về ngay.
 */
typedef struct {
    void (*on_get_state)(void);                      /**< App hỏi trạng thái box */
    void (*on_set_settings)(const uint8_t *payload); /**< App đổi cài đặt, payload chỉ dùng được trong lúc gọi */
    void (*on_show_screen)(uint8_t code);            /**< App yêu cầu mở màn, code là mã màn của giao thức */
    void (*on_reboot)(void);                         /**< App yêu cầu khởi động lại */
    void (*on_factory_reset)(void);                  /**< App yêu cầu xóa mọi cài đặt rồi khởi động lại */
    void (*on_set_preview)(bool is_on);              /**< App bật hoặc tắt xem trước màn hình */
    void (*on_macro_keys_changed)(bool needs_save);  /**< App vừa đổi bộ phím macro, có thể yêu cầu lưu */
    void (*on_macro_result)(uint16_t key_id, bool is_done);   /**< App đã chạy phím macro xong, hoặc không chạy được */
    void (*on_media_changed)(void);                  /**< App vừa gửi bài đang phát */
    void (*on_request_done)(bool is_confirmed);      /**< App đã nhận yêu cầu gần nhất, hoặc không trả lời */
} link_commands_t;

/**
 * @brief Khởi tạo. Gọi một lần, trước khi mở kênh nối PC.
 */
void link_init(void);

/**
 * @brief Đăng ký nơi nhận lệnh của app.
 *
 * @note Gọi trước khi mở kênh nối PC.
 *
 * @param[in] commands  Đủ mọi callback, phải tồn tại mãi
 */
void link_set_commands(const link_commands_t *commands);

/**
 * @brief Gửi một message tới app. Gọi được từ mọi task, chờ tới khi dữ liệu vào hết hàng đợi USB.
 *
 * @param[in] type     Loại message
 * @param[in] payload  Dữ liệu của message, xem docs/protocol.md
 * @param[in] len      Số byte trong payload, tối đa FRAME_MAX_PAYLOAD
 *
 * @return true nếu đã gửi, false nếu chưa kết nối hoặc PC không đọc
 */
bool link_send(msg_type_t type, const uint8_t *payload, size_t len);

/**
 * @brief Gửi một message và chờ app xác nhận, kết quả báo qua on_request_done.
 *
 * Chỉ theo dõi yêu cầu gần nhất: gửi yêu cầu mới thì không báo kết quả của yêu cầu trước nữa.
 *
 * @param[in] type     Loại message
 * @param[in] payload  Dữ liệu của message, xem docs/protocol.md
 * @param[in] len      Số byte trong payload, tối đa FRAME_MAX_PAYLOAD
 *
 * @return true nếu đã gửi, false nếu không gửi được, khi đó on_request_done không được gọi
 */
bool link_send_request(msg_type_t type, const uint8_t *payload, size_t len);

/**
 * @brief Đăng ký callback khi trạng thái kết nối thay đổi.
 *
 * @note Trạng thái có thể đã đổi trước khi đăng ký, nên đọc link_is_connected() một lần sau khi gọi.
 *
 * @param[in] on_changed  Callback, NULL thì ngừng báo
 */
void link_set_on_changed(link_changed_cb_t on_changed);

/**
 * @brief Cho biết app có đang kết nối không. Gọi được từ mọi task.
 *
 * @return true nếu đang kết nối
 */
bool link_is_connected(void);

/**
 * @brief Bắt đầu lại từ đầu khi PC mở hoặc đóng cổng.
 */
void link_handle_port_changed(void);

/**
 * @brief Xử lý dữ liệu vừa nhận từ PC.
 *
 * @param[in] data  Dữ liệu nhận được, có thể là một phần của frame hoặc nhiều frame
 * @param[in] len   Số byte trong data
 */
void link_handle_rx(const uint8_t *data, size_t len);

/**
 * @brief Kiểm tra đã quá lâu không nhận được frame hợp lệ hoặc xác nhận của app chưa. Gọi đều đặn.
 */
void link_check_timeout(void);
