#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_codec_dev.h"
#include "esp_err.h"
#include "esp_lcd_touch.h"
#include "esp_lcd_types.h"

#define BOARD_SPEAKER_SAMPLE_RATE_HZ 24000   /**< Tần số lấy mẫu của loa */
#define BOARD_SPEAKER_BLOCK_SAMPLES  240     /**< Số mẫu trong một khối DMA của loa, bằng 10 ms */

/**
 * @brief Màn hình của board
 */
typedef struct {
    esp_lcd_panel_handle_t panel;   /**< Dùng với các hàm esp_lcd_panel_*() */
    esp_lcd_panel_io_handle_t io;   /**< Đường truyền SPI của màn hình */
    uint16_t width;                 /**< Chiều ngang, pixel */
    uint16_t height;                /**< Chiều dọc, pixel */
    bool swap_xy;                   /**< Đang đổi trục X và Y */
    bool mirror_x;                  /**< Đang lật ngang */
    bool mirror_y;                  /**< Đang lật dọc */
} board_display_t;

/**
 * @brief Khởi động phần cứng của board. Backlight vẫn tắt.
 *
 * @note Chỉ gọi một lần lúc khởi động, trước mọi hàm board_*() khác.
 *
 * @return
 *      - ESP_OK: khởi động thành công
 *      - Mã lỗi khác: từ driver
 */
esp_err_t board_init(void);

/**
 * @brief Lấy màn hình của board.
 *
 * @return Handle và kích thước màn hình, chỉ dùng được sau khi board_init() thành công
 */
const board_display_t *board_get_display(void);

/**
 * @brief Lấy cảm ứng của board, tọa độ đã khớp với chiều màn hình.
 *
 * @return Handle cảm ứng, chỉ dùng được sau khi board_init() thành công
 */
esp_lcd_touch_handle_t board_get_touch(void);

/**
 * @brief Lấy loa của board
 *
 * Phát bằng esp_codec_dev_write() với PCM 16 bit, 1 kênh, BOARD_SPEAKER_SAMPLE_RATE_HZ. Sau board_init()
 * âm lượng là 0.
 *
 * @return Handle loa, chỉ dùng được sau khi board_init() thành công
 */
esp_codec_dev_handle_t board_get_speaker(void);

/**
 * @brief Đo điện áp pin, lấy trung bình nhiều mẫu.
 *
 * @param[out] out_mv  Điện áp pin, mV
 *
 * @return
 *      - ESP_OK: đo thành công
 *      - Mã lỗi khác: từ driver ADC
 */
esp_err_t board_read_battery_mv(int *out_mv);

/**
 * @brief Đặt độ sáng backlight.
 *
 * @note Gọi sau board_init().
 *
 * @param[in] percent  Độ sáng, 0 (mờ nhất, không tắt) đến 100
 *
 * @return
 *      - ESP_OK: thành công
 *      - Mã lỗi khác: từ driver LEDC
 */
esp_err_t board_display_set_brightness(uint8_t percent);

/**
 * @brief Tắt hẳn backlight, gọi board_display_set_brightness() để bật lại.
 *
 * @note Gọi sau board_init().
 *
 * @return
 *      - ESP_OK: thành công
 *      - Mã lỗi khác: từ driver LEDC
 */
esp_err_t board_display_off(void);
