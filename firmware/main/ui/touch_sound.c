#include "ui/touch_sound.h"

#include "lvgl.h"

#include "core/settings.h"
#include "core/sound.h"

static void on_click(lv_event_t *e)
{
    lv_obj_t *target = lv_event_get_param(e);
    // LVGL coi nền của màn và của bảng nhanh cũng bấm được
    const bool is_background = lv_obj_get_parent(target) == NULL || lv_obj_get_event_count(target) == 0;

    if (settings_get()->touch_sound && !is_background && !lv_obj_check_type(target, &lv_slider_class)) {
        sound_play_touch();
    }
}

void touch_sound_start(void)
{
    lv_indev_add_event_cb(lv_indev_get_next(NULL), on_click, LV_EVENT_CLICKED, NULL);
}
