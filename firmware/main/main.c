#include "esp_err.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "boards/board.h"
#include "core/sys_info.h"
#include "core/usb_cdc.h"
#include "ui/ui.h"

#define FPS_PERIOD_MS       2000   /**< Chu kỳ tính và hiện FPS */

static const char *TAG = "main";

static uint32_t s_frame_count;

static void echo(const uint8_t *data, size_t len)
{
    usb_cdc_write(data, len);
}

// Vẽ lại cả màn hình liên tục để đo FPS
static void on_frame_done(lv_event_t *e)
{
    s_frame_count++;
    lv_obj_invalidate(lv_screen_active());
}

static void update_fps(lv_timer_t *timer)
{
    lv_obj_t *label = lv_timer_get_user_data(timer);
    const unsigned fps_x10 = s_frame_count * 10000 / FPS_PERIOD_MS;   // Đơn vị 0.1 FPS

    s_frame_count = 0;
    lv_label_set_text_fmt(label, "%u.%u FPS", fps_x10 / 10, fps_x10 % 10);
    ESP_LOGI(TAG, "FPS: %u.%u", fps_x10 / 10, fps_x10 % 10);
}

static void show_title(void)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0xF3F0E8), 0);

    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "Mega Box");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xC2410C), 0);
    lv_obj_center(title);

    lv_obj_t *fps = lv_label_create(screen);
    lv_label_set_text(fps, "-- FPS");
    lv_obj_align(fps, LV_ALIGN_TOP_RIGHT, -8, 8);

    lv_display_add_event_cb(lv_display_get_default(), on_frame_done, LV_EVENT_REFR_READY, NULL);
    lv_timer_create(update_fps, FPS_PERIOD_MS, fps);
}

void app_main(void)
{
    ESP_LOGI(TAG, "Mega Box firmware started");
    sys_info_log();
    ESP_ERROR_CHECK(usb_cdc_init(echo));
    ESP_ERROR_CHECK(board_init());
    ESP_ERROR_CHECK(ui_init());

    lvgl_port_lock(0);
    show_title();
    lvgl_port_unlock();

    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_ERROR_CHECK(board_display_set_backlight(true));
}
