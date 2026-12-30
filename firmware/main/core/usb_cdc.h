#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

/**
 * @brief Các callback của cổng COM, đều chạy trong cùng một task và được phép blocking
 */
typedef struct {
    void (*on_port_changed)(void);                    /**< Chương trình trên PC vừa mở hoặc đóng cổng */
    void (*on_rx)(const uint8_t *data, size_t len);   /**< Dữ liệu từ PC, len là số byte trong data */
    void (*on_tick)(void);                            /**< Gọi ít nhất mỗi 100 ms */
} usb_cdc_callbacks_t;

/**
 * @brief Khởi động cổng COM trên Type-C.
 *
 * @param[in] callbacks  Các callback, phải có đủ
 *
 * @return
 *      - ESP_OK: khởi động thành công
 *      - ESP_ERR_INVALID_ARG: thiếu callback
 *      - ESP_ERR_NO_MEM: không đủ bộ nhớ tạo task nhận
 *      - Mã lỗi khác: từ TinyUSB
 */
esp_err_t usb_cdc_init(const usb_cdc_callbacks_t *callbacks);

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

/**
 * @brief Gửi nốt dữ liệu đang chờ, ngắt USB để PC nhận lại box rồi khởi động lại. Không trả về.
 */
void usb_cdc_restart(void) __attribute__((noreturn));
