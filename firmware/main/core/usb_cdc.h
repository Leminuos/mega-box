#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

/**
 * @brief Callback nhận dữ liệu từ PC.
 *
 * @param[in] data  Dữ liệu nhận được
 * @param[in] len   Số byte trong data
 */
typedef void (*usb_cdc_rx_cb_t)(const uint8_t *data, size_t len);

/**
 * @brief Khởi động cổng COM trên Type-C.
 *
 * @param[in] on_rx  Callback nhận dữ liệu
 *
 * @return
 *      - ESP_OK: khởi động thành công
 *      - ESP_ERR_INVALID_ARG: on_rx là NULL
 *      - ESP_ERR_NO_MEM: không đủ bộ nhớ tạo task nhận
 *      - Mã lỗi khác: từ TinyUSB
 */
esp_err_t usb_cdc_init(usb_cdc_rx_cb_t on_rx);

/**
 * @brief Gửi dữ liệu lên PC.
 *
 * @warning Không gọi trong ISR hoặc trong callback của TinyUSB.
 *
 * @param[in] data  Dữ liệu cần gửi
 * @param[in] len   Số byte cần gửi
 *
 * @return
 *      - ESP_OK: đã đưa hết vào bộ đệm gửi, PC có thể chưa đọc
 *      - ESP_ERR_TIMEOUT: PC ngừng đọc hoặc chưa mở cổng, phần còn lại bị bỏ
 */
esp_err_t usb_cdc_write(const uint8_t *data, size_t len);
