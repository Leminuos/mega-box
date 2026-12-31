#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#define MACRO_SLOT_COUNT     6    /**< Số ô trên một trang, từ trái sang phải rồi xuống dòng */
#define MACRO_PAGE_MAX       8    /**< Số trang nhiều nhất */
#define MACRO_KEY_MAX        (MACRO_PAGE_MAX * MACRO_SLOT_COUNT)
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
 * @brief Bộ phím gồm một hoặc nhiều trang
 */
typedef struct {
    uint8_t page_count;                /**< Số trang, 1 đến MACRO_PAGE_MAX */
    macro_key_t keys[MACRO_KEY_MAX];   /**< Hết các ô của trang này mới tới trang sau */
} macro_layout_t;

/**
 * @brief Đọc bộ phím đã lưu. Chưa lưu lần nào thì có một trang trống.
 *
 * @note Gọi một lần, sau settings_init().
 *
 * @return
 *      - ESP_OK: đọc xong
 *      - Mã lỗi khác: từ NVS, khi đó có một trang trống
 */
esp_err_t macro_keys_init(void);

/**
 * @brief Đổi bộ phím đang dùng. Gọi được từ mọi task.
 *
 * @param[in] layout      Bộ phím mới
 * @param[in] needs_save  true: bộ phím này sẽ được ghi vào NVS ở lần gọi macro_keys_save() tới
 */
void macro_keys_set(const macro_layout_t *layout, bool needs_save);

/**
 * @brief Lấy số trang của bộ phím đang dùng. Gọi được từ mọi task.
 *
 * @return Số trang, 1 đến MACRO_PAGE_MAX
 */
uint8_t macro_keys_get_page_count(void);

/**
 * @brief Lấy một phím của bộ phím đang dùng. Gọi được từ mọi task.
 *
 * @param[in]  index    Vị trí phím trong macro_layout_t, nhỏ hơn MACRO_KEY_MAX
 * @param[out] out_key  Nơi nhận
 */
void macro_keys_get(size_t index, macro_key_t *out_key);

/**
 * @brief Cho biết bộ phím đang dùng hoặc bộ phím lưu trên box có dùng một biểu tượng không.
 * Gọi được từ mọi task.
 *
 * @param[in] icon_id  Mã biểu tượng
 *
 * @return true nếu có phím dùng
 */
bool macro_keys_use_icon(uint32_t icon_id);

/**
 * @brief Ghi vào NVS bộ phím cần lưu gần nhất. Nội dung không đổi thì không ghi lại.
 *
 * Hàm blocking trong lúc ghi flash.
 *
 * @return
 *      - ESP_OK: đã lưu
 *      - ESP_ERR_NO_MEM: không đủ bộ nhớ
 *      - Mã lỗi khác: từ NVS, khi đó bộ phím vẫn dùng được tới khi tắt box
 */
esp_err_t macro_keys_save(void);

/**
 * @brief Lấy số đếm tăng lên mỗi khi đổi bộ phím. Gọi được từ mọi task.
 *
 * @return Số đếm, khác lần trước thì cần đọc lại bộ phím
 */
uint32_t macro_keys_get_revision(void);
