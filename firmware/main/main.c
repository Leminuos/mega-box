#include "esp_err.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "boards/board.h"
#include "core/battery.h"
#include "core/sound.h"
#include "core/sys_info.h"
#include "core/usb_cdc.h"
#include "ui/dock.h"
#include "ui/fonts/fonts.h"
#include "ui/screens.h"
#include "ui/splash.h"
#include "ui/status_bar.h"
#include "ui/theme.h"
#include "ui/ui.h"

#define SPLASH_MS           2500   /**< Thời gian hiện màn chào */
#define SPLASH_FADE_MS      300    /**< Thời gian chuyển từ màn chào sang màn chính */

#define BATTERY_PERIOD_MS   5000   /**< Chu kỳ đọc pin */

static const char *TAG = "main";

static void echo(const uint8_t *data, size_t len)
{
    usb_cdc_write(data, len);
}

static void on_dock_button(lv_event_t *e)
{
    dock_open();
}

// Nút tạm để thử dock, bỏ khi mở được bằng cách vuốt
static void show_dock_button(void)
{
    lv_obj_t *button = lv_button_create(lv_layer_top());
    lv_obj_set_size(button, 96, 44);
    lv_obj_align(button, LV_ALIGN_BOTTOM_MID, 0, -12);
    lv_obj_set_style_bg_color(button, THEME_COLOR_ACCENT, 0);
    lv_obj_add_event_cb(button, on_dock_button, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, "Mở dock");
    lv_obj_set_style_text_font(label, &manrope_12_bold, 0);
    lv_obj_center(label);
}

static void update_battery(void)
{
    int percent;

    if (battery_read_percent(&percent) != ESP_OK) return;
    lvgl_port_lock(0);
    status_bar_set_battery(percent);
    lvgl_port_unlock();
}

void app_main(void)
{
    ESP_LOGI(TAG, "Mega Box firmware started");
    sys_info_log();
    ESP_ERROR_CHECK(usb_cdc_init(echo));
    ESP_ERROR_CHECK(board_init());
    ESP_ERROR_CHECK(ui_init());

    TickType_t splash_start = xTaskGetTickCount();
    lvgl_port_lock(0);
    splash_show(SPLASH_MS);
    lvgl_port_unlock();

    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_ERROR_CHECK(board_display_set_backlight(true));

    xTaskDelayUntil(&splash_start, pdMS_TO_TICKS(SPLASH_MS));
    ESP_ERROR_CHECK_WITHOUT_ABORT(sound_play_startup());

    lvgl_port_lock(0);
    status_bar_create();
    show_dock_button();
    dock_create();   // Tạo sau cùng để dock nằm trên nút tạm
    screens_show(SCREEN_HOME, SPLASH_FADE_MS);
    lvgl_port_unlock();

    while (true) {
        update_battery();
        vTaskDelay(pdMS_TO_TICKS(BATTERY_PERIOD_MS));
    }
}
