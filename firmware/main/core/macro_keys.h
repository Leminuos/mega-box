#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#define MACRO_SLOT_COUNT     6    /**< Số ô trên lưới, từ trái sang phải rồi xuống dòng */
#define MACRO_NAME_MAX_LEN   48   /**< Độ dài tối đa của tên phím, byte */

/**
 * @brief Một phím macro
 */
typedef struct {
    bool is_used;                        /**< false: ô không có phím */
    uint16_t id;                         /**< Mã phím báo cho app */
    uint32_t icon_id;                    /**< Mã biểu tượng, 0: không có */
    char name[MACRO_NAME_MAX_LEN + 1];   /**< Tên phím, có thể rỗng */
} macro_key_t;

/**
 * @brief Đọc bộ phím đã lưu. Chưa lưu lần nào thì mọi ô đều trống.
 *
 * @note Gọi một lần, sau settings_init().
 *
 * @return
 *      - ESP_OK: đọc xong
 *      - Mã lỗi khác: từ NVS, khi đó mọi ô đều trống
 */
esp_err_t macro_keys_init(void);

/**
 * @brief Đổi bộ phím, chưa lưu vào NVS. Gọi được từ mọi task.
 *
 * @param[in] keys  MACRO_SLOT_COUNT ô
 */
void macro_keys_set(const macro_key_t *keys);

/**
 * @brief Lấy bộ phím. Gọi được từ mọi task.
 *
 * @param[out] out_keys  Nơi nhận, đủ chỗ cho MACRO_SLOT_COUNT ô
 */
void macro_keys_get(macro_key_t *out_keys);

/**
 * @brief Lưu bộ phím đang dùng vào NVS. Bộ phím không đổi thì không ghi lại.
 *
 * Hàm blocking trong lúc ghi flash.
 *
 * @return
 *      - ESP_OK: đã lưu
 *      - Mã lỗi khác: từ NVS, khi đó bộ phím vẫn dùng được tới khi tắt box
 */
esp_err_t macro_keys_save(void);

/**
 * @brief Lấy số đếm tăng lên mỗi khi đổi bộ phím. Gọi được từ mọi task.
 *
 * @return Số đếm, khác lần trước thì cần đọc lại bộ phím
 */
uint32_t macro_keys_get_revision(void);
