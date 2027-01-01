#include "esp_err.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "boards/board.h"
#include "core/battery.h"
#include "core/macro_icons.h"
#include "core/macro_keys.h"
#include "core/media_cover.h"
#include "core/notifications.h"
#include "core/settings.h"
#include "core/sound.h"
#include "core/sys_info.h"
#include "core/usb_cdc.h"
#include "protocol/link.h"
#include "ui/auto_dim.h"
#include "ui/clock_text.h"
#include "ui/dock.h"
#include "ui/quick_panel.h"
#include "ui/remote.h"
#include "ui/screens.h"
#include "ui/splash.h"
#include "ui/status_bar.h"
#include "ui/swipe_hint.h"
#include "ui/touch_sound.h"
#include "ui/ui.h"

#define SPLASH_MS           2500   /**< Thời gian hiện màn chào */
#define SPLASH_FADE_MS      300    /**< Thời gian chuyển từ màn chào hoặc màn Chờ PC sang màn tiếp theo */

#define BATTERY_PERIOD_MS   5000   /**< Chu kỳ đọc pin */

static const char *TAG = "main";

static const usb_cdc_callbacks_t s_usb_callbacks = {
    .on_port_changed = link_handle_port_changed,
    .on_rx = link_handle_rx,
    .on_tick = link_check_timeout,
};

static void leave_waiting_screen(void *arg)
{
    if (screens_get_current() == SCREEN_WAITING) {
        screens_show(SCREEN_HOME, SPLASH_FADE_MS);
    }
}

static void update_connection(void)
{
    lvgl_port_lock(0);
    const bool is_connected = link_is_connected();
    status_bar_set_connected(is_connected);
    if (is_connected) {
        lv_async_call(leave_waiting_screen, NULL);   // Dựng màn trong task LVGL, stack của task gọi hàm này nhỏ
    }
    lvgl_port_unlock();
}

static void update_battery(void)
{
    const int last_percent = battery_get_percent();
    int percent;

    if (battery_read_percent(&percent) != ESP_OK) return;
    lvgl_port_lock(0);
    status_bar_set_battery(percent);
    lvgl_port_unlock();
    if (percent != last_percent) {
        remote_info_changed();
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Mega Box firmware started");
    sys_info_log();
    ESP_ERROR_CHECK_WITHOUT_ABORT(settings_init());   // Lỗi thì vẫn chạy được với cài đặt mặc định
    ESP_ERROR_CHECK_WITHOUT_ABORT(macro_keys_init());
    ESP_ERROR_CHECK_WITHOUT_ABORT(macro_icons_init());
    ESP_ERROR_CHECK_WITHOUT_ABORT(media_cover_init());
    ESP_ERROR_CHECK_WITHOUT_ABORT(notifications_init());
    link_init();
    remote_init();
    ESP_ERROR_CHECK(usb_cdc_init(&s_usb_callbacks));
    ESP_ERROR_CHECK(board_init());
    ESP_ERROR_CHECK(sound_apply_settings());
    ESP_ERROR_CHECK_WITHOUT_ABORT(sound_init());
    ESP_ERROR_CHECK(ui_init());

    TickType_t splash_start = xTaskGetTickCount();
    lvgl_port_lock(0);
    splash_show(SPLASH_MS);
    lvgl_port_unlock();

    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_ERROR_CHECK(board_display_set_brightness(settings_get()->brightness));

    xTaskDelayUntil(&splash_start, pdMS_TO_TICKS(SPLASH_MS));
    if (settings_get()->startup_sound) {
        sound_play_startup();
    }

    lvgl_port_lock(0);
    auto_dim_start();
    touch_sound_start();
    clock_text_start();
    dock_create();
    quick_panel_create();
    status_bar_create();
    screens_show(link_is_connected() ? SCREEN_HOME : SCREEN_WAITING, SPLASH_FADE_MS);
    swipe_hint_show();
    lvgl_port_unlock();

    // App có thể đã kết nối trong lúc khởi động, khi chưa có thanh trạng thái để cập nhật
    link_set_on_changed(update_connection);
    update_connection();
    remote_start();

    while (true) {
        update_battery();
        vTaskDelay(pdMS_TO_TICKS(BATTERY_PERIOD_MS));
    }
}
