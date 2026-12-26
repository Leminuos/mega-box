#include "ui/ui.h"

#include "esp_check.h"
#include "esp_lvgl_port.h"

#include "boards/board.h"

#define LVGL_BUFFER_LINES   40     /**< Số dòng LVGL vẽ mỗi lần */

static const char *TAG = "ui";

esp_err_t ui_init(void)
{
    const board_display_t *display = board_get_display();
    const lvgl_port_cfg_t port_config = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_RETURN_ON_ERROR(lvgl_port_init(&port_config), TAG, "LVGL init failed");

    const lvgl_port_display_cfg_t disp_config = {
        .io_handle = display->io,
        .panel_handle = display->panel,
        .buffer_size = display->width * LVGL_BUFFER_LINES,
        .double_buffer = true,
        .hres = display->width,
        .vres = display->height,
        .rotation = {
            .swap_xy = display->swap_xy,
            .mirror_x = display->mirror_x,
            .mirror_y = display->mirror_y,
        },
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = {
            .buff_dma = true,
            .swap_bytes = true,   // Màn hình nhận byte cao trước
        },
    };
    lv_display_t *disp = lvgl_port_add_disp(&disp_config);
    ESP_RETURN_ON_FALSE(disp, ESP_FAIL, TAG, "Cannot add display to LVGL");

    const lvgl_port_touch_cfg_t touch_config = {
        .disp = disp,
        .handle = board_get_touch(),
    };
    ESP_RETURN_ON_FALSE(lvgl_port_add_touch(&touch_config), ESP_FAIL, TAG, "Cannot add touch to LVGL");
    return ESP_OK;
}
