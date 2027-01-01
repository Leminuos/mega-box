#pragma once

#include <stdint.h>

#include "esp_err.h"

#include "core/settings.h"

/**
 * @file
 * @brief Loa của box. Mọi âm được phát trên một task riêng nên các hàm sound_play_*() không phải chờ.
 */

/**
 * @brief Tạo task phát âm. Trước đó các hàm sound_play_*() không phát gì.
 *
 * @note Gọi một lần, sau board_init().
 *
 * @return
 *      - ESP_OK: thành công
 *      - ESP_ERR_NO_MEM: thiếu RAM
 */
esp_err_t sound_init(void);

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
 * @brief Phát âm thanh khởi động (assets/sounds/startup.wav). Gọi được từ mọi task.
 */
void sound_play_startup(void);

/**
 * @brief Phát tiếng chạm ngắn (assets/sounds/touch.wav), bỏ qua nếu đang phát âm khác. Gọi được từ mọi task.
 */
void sound_play_touch(void);

/**
 * @brief Phát âm báo theo cài đặt, bỏ qua nếu đang phát âm khác hoặc box đang im lặng. Gọi được từ mọi task.
 */
void sound_play_notification(void);

/**
 * @brief Phát thử một âm báo, kể cả khi box đang im lặng. Âm đang phát bị ngắt. Gọi được từ mọi task.
 *
 * @param[in] chime  Âm cần nghe, CHIME_NONE để chỉ ngắt âm đang phát
 */
void sound_preview_chime(chime_t chime);
