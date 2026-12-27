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
#include "ui/splash.h"
#include "ui/status_bar.h"
#include "ui/theme.h"
#include "ui/ui.h"

#define SPLASH_MS           2500   /**< Thời gian hiện màn chào */
#define SPLASH_FADE_MS      300    /**< Thời gian chuyển từ màn chào sang màn chính */

#define BATTERY_PERIOD_MS   5000   /**< Chu kỳ đọc pin */

#define FPS_PERIOD_MS       2000   /**< Chu kỳ tính và hiện FPS */
#define DOT_SIZE            20     /**< Đường kính chấm, pixel */

static const char *TAG = "main";

static uint32_t s_frame_count;

static void echo(const uint8_t *data, size_t len)
{
    usb_cdc_write(data, len);
}

static void on_frame_done(lv_event_t *e)
{
    s_frame_count++;
}

static void update_fps(lv_timer_t *timer)
{
    lv_obj_t *label = lv_timer_get_user_data(timer);
    const unsigned fps_x10 = s_frame_count * 10000 / FPS_PERIOD_MS;   // Đơn vị 0.1 FPS

    s_frame_count = 0;
    lv_label_set_text_fmt(label, "%u.%u FPS", fps_x10 / 10, fps_x10 % 10);
}

static void on_touch(lv_event_t *e)
{
    lv_obj_t *dot = lv_event_get_user_data(e);
    lv_point_t point;

    lv_indev_get_point(lv_indev_active(), &point);
    lv_obj_set_pos(dot, point.x - DOT_SIZE / 2, point.y - DOT_SIZE / 2);
    lv_obj_remove_flag(dot, LV_OBJ_FLAG_HIDDEN);
}

static void show_test_screen(void)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, THEME_COLOR_BG, 0);

    lv_obj_t *fps = lv_label_create(screen);
    lv_label_set_text(fps, "-- FPS");
    lv_obj_align(fps, LV_ALIGN_TOP_RIGHT, -8, STATUS_BAR_HEIGHT + 8);

    lv_obj_t *dot = lv_obj_create(screen);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, DOT_SIZE, DOT_SIZE);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, THEME_COLOR_ACCENT, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_add_flag(dot, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(dot, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(screen, on_touch, LV_EVENT_PRESSED, dot);
    lv_obj_add_event_cb(screen, on_touch, LV_EVENT_PRESSING, dot);

    lv_display_add_event_cb(lv_display_get_default(), on_frame_done, LV_EVENT_REFR_READY, NULL);
    lv_timer_create(update_fps, FPS_PERIOD_MS, fps);

    lv_screen_load_anim(screen, LV_SCREEN_LOAD_ANIM_FADE_IN, SPLASH_FADE_MS, 0, true);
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
    show_test_screen();
    status_bar_create();
    lvgl_port_unlock();

    while (true) {
        update_battery();
        vTaskDelay(pdMS_TO_TICKS(BATTERY_PERIOD_MS));
    }
}
