#pragma once

#include "esp_err.h"

/**
 * @brief Phát âm thanh khởi động (assets/sounds/startup.wav).
 *
 * @return
 *      - ESP_OK: đã phát
 *      - ESP_ERR_NOT_SUPPORTED: file không phải WAV PCM
 *      - ESP_ERR_INVALID_SIZE: file bị cắt hoặc không có dữ liệu âm thanh
 *      - ESP_FAIL: loa báo lỗi
 */
esp_err_t sound_play_startup(void);
