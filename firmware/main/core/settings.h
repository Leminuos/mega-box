#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/**
 * @brief Các âm báo. Giá trị là mã âm trong docs/protocol.md.
 */
typedef enum {
    CHIME_NONE,    /**< Không phát */
    CHIME_TING,    /**< Ting */
    CHIME_TAP,     /**< Tap tap */
    CHIME_COUNT,   /**< Số lựa chọn, không phải một âm */
} chime_t;

/**
 * @brief Cài đặt của box
 */
typedef struct {
    uint8_t brightness;     /**< Độ sáng màn hình, 0 đến 100 */
    bool auto_dim;          /**< Tự giảm sáng khi không chạm */
    uint16_t dim_after_s;   /**< Thời gian không chạm trước khi giảm sáng, giây */
    uint8_t speaker_volume; /**< Âm lượng loa, 0 (tắt tiếng) đến 100 */
    bool startup_sound;     /**< Phát âm thanh khởi động */
    bool touch_sound;       /**< Phát tiếng khi bấm nút */
    bool muted;             /**< Tắt mọi âm thanh của box, giữ nguyên speaker_volume */
    bool silent;            /**< Im lặng: không phát âm báo khi có thông báo */
    chime_t notification_chime;   /**< Âm báo khi có thông báo */
    bool dock_hint_done;    /**< Đã từng mở dock, không cần hiện gợi ý vuốt lên nữa */
    bool panel_hint_done;   /**< Đã từng mở bảng nhanh, không cần hiện gợi ý vuốt xuống nữa */
} settings_t;

/**
 * @brief Callback báo cài đặt vừa đổi, chạy trong task gọi settings_save().
 */
typedef void (*settings_saved_cb_t)(void);

/**
 * @brief Khởi động NVS và đọc cài đặt đã lưu, mục chưa có thì dùng mặc định.
 *
 * @note Chỉ gọi một lần lúc khởi động, trước các hàm settings_*() khác.
 *
 * @return
 *      - ESP_OK: đọc xong
 *      - Mã lỗi khác: từ NVS, khi đó các cài đặt giữ giá trị mặc định
 */
esp_err_t settings_init(void);

/**
 * @brief Lấy cài đặt hiện tại.
 *
 * @return Con trỏ luôn hợp lệ, nội dung đổi theo settings_save()
 */
const settings_t *settings_get(void);

/**
 * @brief Đăng ký callback mỗi khi settings_save() ghi xong.
 *
 * @param[in] on_saved  Callback, NULL thì ngừng báo
 */
void settings_set_on_saved(settings_saved_cb_t on_saved);

/**
 * @brief Đổi cài đặt và lưu vào NVS.
 *
 * Hàm blocking trong lúc ghi flash. Mục không đổi thì không ghi lại.
 *
 * @note Không thread-safe, chỉ gọi khi đang giữ lvgl_port_lock() hoặc từ task LVGL.
 *
 * @param[in] settings  Toàn bộ cài đặt mới
 *
 * @return
 *      - ESP_OK: đã lưu
 *      - Mã lỗi khác: từ NVS, khi đó cài đặt mới vẫn có hiệu lực tới khi tắt box
 */
esp_err_t settings_save(const settings_t *settings);

/**
 * @brief Xóa mọi dữ liệu box đã lưu, lần khởi động sau dùng lại mặc định.
 *
 * @warning Phải khởi động lại box ngay sau đó, settings_save() không còn ghi được.
 *
 * @return
 *      - ESP_OK: đã xóa
 *      - Mã lỗi khác: từ NVS
 */
esp_err_t settings_erase(void);
