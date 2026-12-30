#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Callback báo vừa có kết nối hoặc vừa mất kết nối, chạy trong task gọi link_handle_*().
 */
typedef void (*link_changed_cb_t)(void);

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
 * @brief Chuyển sang mất kết nối nếu đã lâu không nhận được frame hợp lệ. Gọi đều đặn.
 */
void link_check_timeout(void);
