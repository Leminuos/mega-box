#include "ui/screens/screen_list.h"

#include "core/settings.h"
#include "core/sound.h"
#include "ui/icons/icons.h"
#include "ui/settings_page.h"
#include "ui/widgets.h"

static void on_volume_changed(lv_event_t *e)
{
    sound_set_volume(lv_slider_get_value(lv_event_get_target_obj(e)));
}

static void on_volume_released(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.speaker_volume = lv_slider_get_value(lv_event_get_target_obj(e));
    settings.muted = false;
    settings_save(&settings);
    sound_play_touch();   // Cho nghe thử âm lượng vừa chọn, kể cả khi đang tắt tiếng chạm
}

static void create_volume_row(lv_obj_t *list)
{
    lv_obj_t *row = settings_row_create(list, 0, &icon_speaker, "Loa");
    lv_obj_t *slider = settings_slider_create(row, settings_get()->speaker_volume);
    lv_obj_add_event_cb(slider, on_volume_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(slider, on_volume_released, LV_EVENT_RELEASED, NULL);
}

static void on_touch_sound_changed(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.touch_sound = lv_obj_has_state(lv_event_get_target_obj(e), LV_STATE_CHECKED);
    settings_save(&settings);
}

static void create_touch_sound_row(lv_obj_t *list)
{
    lv_obj_t *row = settings_row_create(list, 1, &icon_touch, "Tiếng chạm");
    lv_obj_t *toggle = switch_create(row, settings_get()->touch_sound);
    lv_obj_align(toggle, LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING, 0);
    lv_obj_add_event_cb(toggle, on_touch_sound_changed, LV_EVENT_VALUE_CHANGED, NULL);
}

lv_obj_t *screen_settings_sound_create(void)
{
    lv_obj_t *screen = settings_page_create("Âm thanh");
    lv_obj_t *list = settings_list_create(screen, SETTINGS_PAGE_LIST_Y, 2);

    create_volume_row(list);
    create_touch_sound_row(list);
    return screen;
}
