#pragma once

#include "protocol/frame.h"

#define TRANSFER_BEGIN_SIZE      9   /**< Số byte payload của MSG_TRANSFER_BEGIN */
#define TRANSFER_DATA_MIN_SIZE   5   /**< Khi MSG_TRANSFER_DATA chỉ mang 1 byte dữ liệu */
#define TRANSFER_CANCEL_SIZE     4   /**< Số byte payload của MSG_TRANSFER_CANCEL */

/**
 * @brief Bắt đầu nhận một khối dữ liệu lớn. Các hàm trong file này chỉ gọi từ task nhận dữ liệu của PC.
 *
 * @param[in] frame  MSG_TRANSFER_BEGIN đã kiểm tra độ dài
 */
void transfer_handle_begin(const frame_t *frame);

/**
 * @brief Nhận một phần của khối. Nhận đủ và đúng CRC thì lưu, blocking trong lúc ghi flash.
 *
 * @param[in] frame  MSG_TRANSFER_DATA đã kiểm tra độ dài
 */
void transfer_handle_data(const frame_t *frame);

/**
 * @brief Bỏ khối đang nhận theo yêu cầu của app.
 *
 * @param[in] frame  MSG_TRANSFER_CANCEL đã kiểm tra độ dài
 */
void transfer_handle_cancel(const frame_t *frame);

/**
 * @brief Bỏ phần đã nhận, không báo cho app. Gọi khi mất kết nối.
 */
void transfer_reset(void);

/**
 * @brief Bỏ khối đang nhận nếu đã quá lâu không có thêm dữ liệu. Gọi đều đặn.
 */
void transfer_check_timeout(void);
