#include <stdlib.h>

#include "esp_check.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "boards/board.h"
#include "core/sys_info.h"
#include "core/usb_cdc.h"

#define FILL_LINES 20   /**< Số dòng gửi mỗi lần */

static const char *TAG = "main";

static void echo(const uint8_t *data, size_t len)
{
    usb_cdc_write(data, len);
}

static esp_err_t display_fill(const board_display_t *display, uint16_t color)
{
    const size_t pixels = (size_t)display->width * FILL_LINES;
    uint16_t *lines = heap_caps_malloc(pixels * sizeof(uint16_t), MALLOC_CAP_DMA);
    ESP_RETURN_ON_FALSE(lines, ESP_ERR_NO_MEM, TAG, "Not enough RAM to fill screen");

    // Màn hình nhận byte cao trước, ESP32-S3 lưu byte thấp trước
    const uint16_t swapped = __builtin_bswap16(color);
    for (size_t i = 0; i < pixels; i++) lines[i] = swapped;

    esp_err_t err = ESP_OK;
    for (int y = 0; y < display->height && err == ESP_OK; y += FILL_LINES) {
        int y_end = y + FILL_LINES;
        if (y_end > display->height) {
            y_end = display->height;
        }
        err = esp_lcd_panel_draw_bitmap(display->panel, 0, y, display->width, y_end, lines);
    }

    esp_err_t wait_err = esp_lcd_panel_io_tx_param(display->io, -1, NULL, 0);
    if (wait_err == ESP_OK) free(lines);

    return err != ESP_OK ? err : wait_err;
}

void app_main(void)
{
    ESP_LOGI(TAG, "Mega Box firmware started");
    sys_info_log();
    ESP_ERROR_CHECK(usb_cdc_init(echo));

    const uint16_t colors[] = {
        0xF800, // Đỏ
        0x07E0, // Xanh lá
        0x001F  // Xanh dương
    };

    ESP_ERROR_CHECK(board_init());
    const board_display_t *display = board_get_display();

    ESP_ERROR_CHECK(display_fill(display, colors[0]));
    ESP_ERROR_CHECK(board_display_set_backlight(true));

    for (size_t i = 0;; i = (i + 1) % 3) {
        ESP_ERROR_CHECK(display_fill(display, colors[i]));
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
