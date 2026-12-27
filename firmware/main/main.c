#include "esp_err.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "boards/board.h"
#include "core/battery.h"
#include "core/settings.h"
#include "core/sound.h"
#include "core/sys_info.h"
#include "core/usb_cdc.h"
#include "ui/auto_dim.h"
#include "ui/dock.h"
#include "ui/quick_panel.h"
#include "ui/screens.h"
#include "ui/splash.h"
#include "ui/status_bar.h"
#include "ui/swipe_hint.h"
#include "ui/touch_sound.h"
#include "ui/ui.h"

#define SPLASH_MS           2500   /**< Thời gian hiện màn chào */
#define SPLASH_FADE_MS      300    /**< Thời gian chuyển từ màn chào sang màn chính */

#define BATTERY_PERIOD_MS   5000   /**< Chu kỳ đọc pin */

static const char *TAG = "main";

static void echo(const uint8_t *data, size_t len)
{
    usb_cdc_write(data, len);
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
    ESP_ERROR_CHECK_WITHOUT_ABORT(settings_init());   // Lỗi thì vẫn chạy được với cài đặt mặc định
    ESP_ERROR_CHECK(usb_cdc_init(echo));
    ESP_ERROR_CHECK(board_init());
    ESP_ERROR_CHECK(sound_apply_settings());
    ESP_ERROR_CHECK(ui_init());

    TickType_t splash_start = xTaskGetTickCount();
    lvgl_port_lock(0);
    splash_show(SPLASH_MS);
    lvgl_port_unlock();

    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_ERROR_CHECK(board_display_set_brightness(settings_get()->brightness));

    xTaskDelayUntil(&splash_start, pdMS_TO_TICKS(SPLASH_MS));
    ESP_ERROR_CHECK_WITHOUT_ABORT(sound_play_startup());

    lvgl_port_lock(0);
    auto_dim_start();
    touch_sound_start();
    dock_create();
    quick_panel_create();
    status_bar_create();
    swipe_hint_show();
    screens_show(SCREEN_HOME, SPLASH_FADE_MS);
    lvgl_port_unlock();

    while (true) {
        update_battery();
        vTaskDelay(pdMS_TO_TICKS(BATTERY_PERIOD_MS));
    }
}
