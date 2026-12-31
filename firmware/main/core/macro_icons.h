#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#define MACRO_ICON_SIZE         24    /**< Cạnh của biểu tượng, pixel */
#define MACRO_ICON_BYTES        (MACRO_ICON_SIZE * MACRO_ICON_SIZE)   /**< Mỗi pixel 1 byte độ đậm */
#define MACRO_ICON_FIRST_SENT   256   /**< Mã nhỏ hơn là biểu tượng có sẵn, từ đây là biểu tượng app gửi */

/**
 * @brief Mở vùng flash chứa biểu tượng app gửi.
 *
 * @note Gọi một lần, sau settings_init().
 *
 * @return
 *      - ESP_OK: dùng được
 *      - Mã lỗi khác: từ NVS, khi đó coi như không có biểu tượng nào
 */
esp_err_t macro_icons_init(void);

/**
 * @brief Cho biết đã lưu một biểu tượng chưa. Gọi được từ mọi task.
 *
 * @param[in] id  Mã biểu tượng
 *
 * @return true nếu đã lưu
 */
bool macro_icons_has(uint32_t id);

/**
 * @brief Đọc một biểu tượng. Gọi được từ mọi task.
 *
 * @param[in]  id          Mã biểu tượng
 * @param[out] out_pixels  Nơi nhận, cần MACRO_ICON_BYTES byte
 *
 * @return true nếu đọc được, false nếu chưa có
 */
bool macro_icons_read(uint32_t id, uint8_t *out_pixels);

/**
 * @brief Lưu một biểu tượng. Hàm blocking trong lúc ghi flash.
 *
 * @param[in] id      Mã biểu tượng
 * @param[in] pixels  MACRO_ICON_BYTES byte
 *
 * @return
 *      - ESP_OK: đã lưu
 *      - Mã lỗi khác: từ NVS
 */
esp_err_t macro_icons_save(uint32_t id, const uint8_t *pixels);

/**
 * @brief Xóa các biểu tượng không còn dùng. Hàm blocking trong lúc ghi flash.
 *
 * @param[in] used_ids  Mã các biểu tượng cần giữ
 * @param[in] count     Số mã trong used_ids
 *
 * @return
 *      - ESP_OK: đã xóa xong
 *      - Mã lỗi khác: từ NVS
 */
esp_err_t macro_icons_remove_unused(const uint32_t *used_ids, size_t count);

/**
 * @brief Xóa mọi biểu tượng. Phải khởi động lại box sau khi gọi.
 *
 * @return
 *      - ESP_OK: đã xóa
 *      - Mã lỗi khác: từ NVS
 */
esp_err_t macro_icons_erase(void);

/**
 * @brief Lấy số đếm tăng lên mỗi khi lưu một biểu tượng. Gọi được từ mọi task.
 *
 * @return Số đếm, khác lần trước thì cần đọc lại biểu tượng
 */
uint32_t macro_icons_get_revision(void);
