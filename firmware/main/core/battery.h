#pragma once

#include "esp_err.h"

/**
 * @brief Đọc phần trăm pin
 *
 * @note Gọi định kỳ từ một task duy nhất, sau board_init(). Không gọi trong ISR.
 *
 * @param[out] out_percent  Phần trăm pin, 0 đến 100
 *
 * @return
 *      - ESP_OK: đọc thành công
 *      - Mã lỗi khác: từ driver ADC
 */
esp_err_t battery_read_percent(int *out_percent);
