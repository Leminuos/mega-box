#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#define MEDIA_COVER_SIZE    116   /**< Cạnh ảnh bìa, pixel */
#define MEDIA_COVER_BYTES   (MEDIA_COVER_SIZE * MEDIA_COVER_SIZE * 2)   /**< Mỗi pixel 2 byte RGB565, byte thấp trước */

/**
 * @brief Chuẩn bị chỗ chứa ảnh bìa. Chỉ giữ ảnh nhận gần nhất.
 *
 * @note Gọi một lần, trước khi mở kênh nối PC.
 *
 * @return
 *      - ESP_OK: dùng được
 *      - ESP_ERR_NO_MEM: không đủ PSRAM, khi đó coi như không có ảnh nào
 */
esp_err_t media_cover_init(void);

/**
 * @brief Cho biết có đang giữ một ảnh bìa không. Gọi được từ mọi task.
 *
 * @param[in] id  Mã ảnh bìa
 *
 * @return true nếu đang giữ
 */
bool media_cover_has(uint32_t id);

/**
 * @brief Chép một ảnh bìa. Gọi được từ mọi task.
 *
 * @param[in]  id          Mã ảnh bìa
 * @param[out] out_pixels  Nơi nhận, cần MEDIA_COVER_BYTES byte
 *
 * @return true nếu chép được, false nếu không giữ ảnh này
 */
bool media_cover_read(uint32_t id, uint8_t *out_pixels);

/**
 * @brief Giữ một ảnh bìa, thay cho ảnh trước. Gọi được từ mọi task.
 *
 * @param[in] id      Mã ảnh bìa
 * @param[in] pixels  MEDIA_COVER_BYTES byte
 *
 * @return
 *      - ESP_OK: đã giữ
 *      - ESP_ERR_INVALID_STATE: media_cover_init() bị lỗi
 */
esp_err_t media_cover_save(uint32_t id, const uint8_t *pixels);
