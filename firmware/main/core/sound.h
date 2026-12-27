#pragma once

#include <stdint.h>

#include "esp_err.h"

/**
 * @brief Đặt âm lượng loa.
 *
 * @param[in] percent  Âm lượng, 0 (tắt tiếng) đến 100
 *
 * @return
 *      - ESP_OK: thành công
 *      - ESP_FAIL: loa báo lỗi
 */
esp_err_t sound_set_volume(uint8_t percent);

/**
 * @brief Đặt âm lượng loa theo cài đặt, bằng 0 nếu box đang tắt tiếng.
 *
 * @note Gọi sau settings_init().
 *
 * @return Như sound_set_volume()
 */
esp_err_t sound_apply_settings(void);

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

/**
 * @brief Phát tiếng chạm ngắn (assets/sounds/touch.wav).
 *
 * @return Như sound_play_startup()
 */
esp_err_t sound_play_touch(void);
