#include "ui/auto_dim.h"

#include <stdbool.h>

#include "lvgl.h"

#include "boards/board.h"
#include "core/settings.h"

#define DIMMED_BRIGHTNESS   0     /**< Độ sáng khi không dùng, mức mờ nhất */
#define IDLE_CHECK_MS       500   /**< Chu kỳ kiểm tra thời gian không chạm */

static bool s_is_dimmed;

static void check_idle(lv_timer_t *timer)
{
    const settings_t *settings = settings_get();

    if (!s_is_dimmed && settings->auto_dim &&
        lv_display_get_inactive_time(NULL) >= settings->dim_after_s * 1000U) {
        s_is_dimmed = true;
        board_display_set_brightness(DIMMED_BRIGHTNESS);
    }
}

static void on_press(lv_event_t *e)
{
    if (!s_is_dimmed) {
        return;
    }
    auto_dim_wake();

    lv_indev_t *touch = lv_indev_active();
    lv_event_stop_processing(e);
    lv_indev_stop_processing(touch);
    lv_indev_wait_release(touch);
}

void auto_dim_wake(void)
{
    lv_display_trigger_activity(NULL);
    if (s_is_dimmed) {
        s_is_dimmed = false;
        board_display_set_brightness(settings_get()->brightness);
    }
}

void auto_dim_start(void)
{
    lv_indev_add_event_cb(lv_indev_get_next(NULL), on_press, LV_EVENT_PRESSED, NULL);
    lv_timer_create(check_idle, IDLE_CHECK_MS, NULL);
}
