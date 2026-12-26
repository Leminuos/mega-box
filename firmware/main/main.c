#include <math.h>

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
#define DOT_SIZE            20     /**< Đường kính chấm, pixel */

#define BEEP_FREQ_HZ        1000
#define BEEP_AMPLITUDE      16000   /**< Biên độ, tối đa 32767 */
#define BEEP_SAMPLES        (BOARD_SPEAKER_SAMPLE_RATE_HZ * 150 / 1000)   /**< Dài 150 ms */
#define BEEP_FADE_SAMPLES   (BOARD_SPEAKER_SAMPLE_RATE_HZ * 10 / 1000)    /**< Tăng và giảm dần trong 10 ms */

static const char *TAG = "main";

static uint32_t s_frame_count;
static TaskHandle_t s_main_task;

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
    ESP_LOGI(TAG, "FPS: %u.%u", fps_x10 / 10, fps_x10 % 10);
}

static void on_touch(lv_event_t *e)
{
    lv_obj_t *dot = lv_event_get_user_data(e);
    lv_point_t point;

    lv_indev_get_point(lv_indev_active(), &point);
    lv_obj_set_pos(dot, point.x - DOT_SIZE / 2, point.y - DOT_SIZE / 2);
    lv_obj_remove_flag(dot, LV_OBJ_FLAG_HIDDEN);

    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        ESP_LOGI(TAG, "Touch: x=%d y=%d", (int)point.x, (int)point.y);
        xTaskNotifyGive(s_main_task);   // Phát bíp ở task khác để không chặn LVGL
    }
}

static void show_test_screen(void)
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

    lv_obj_t *dot = lv_obj_create(screen);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, DOT_SIZE, DOT_SIZE);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(0xC2410C), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_add_flag(dot, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(dot, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(screen, on_touch, LV_EVENT_PRESSED, dot);
    lv_obj_add_event_cb(screen, on_touch, LV_EVENT_PRESSING, dot);

    lv_display_add_event_cb(lv_display_get_default(), on_frame_done, LV_EVENT_REFR_READY, NULL);
    lv_timer_create(update_fps, FPS_PERIOD_MS, fps);
}

static void play_beep(void)
{
    static int16_t samples[BEEP_SAMPLES];

    for (int i = 0; i < BEEP_SAMPLES; i++) {
        // Âm lượng đi từ 0 lên rồi về 0, vì cắt sóng đột ngột sẽ nghe tiếng "tách"
        const int to_edge = i < BEEP_SAMPLES - 1 - i ? i : BEEP_SAMPLES - 1 - i;
        const float gain = to_edge < BEEP_FADE_SAMPLES ? (float)to_edge / BEEP_FADE_SAMPLES : 1.0f;
        const float phase = 2.0f * (float)M_PI * BEEP_FREQ_HZ * i / BOARD_SPEAKER_SAMPLE_RATE_HZ;
        samples[i] = (int16_t)(BEEP_AMPLITUDE * gain * sinf(phase));
    }
    if (esp_codec_dev_write(board_get_speaker(), samples, sizeof(samples)) != ESP_CODEC_DEV_OK) {
        ESP_LOGE(TAG, "Cannot play beep");
    }
}

void app_main(void)
{
    s_main_task = xTaskGetCurrentTaskHandle();
    ESP_LOGI(TAG, "Mega Box firmware started");
    sys_info_log();
    ESP_ERROR_CHECK(usb_cdc_init(echo));
    ESP_ERROR_CHECK(board_init());
    ESP_ERROR_CHECK(ui_init());

    lvgl_port_lock(0);
    show_test_screen();
    lvgl_port_unlock();

    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_ERROR_CHECK(board_display_set_backlight(true));

    play_beep();
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        play_beep();
    }
}
