#include "ui/screens/screen_list.h"

#include <stdint.h>

#include "core/settings.h"
#include "core/sound.h"
#include "ui/icons/icons.h"
#include "ui/settings_page.h"
#include "ui/widgets.h"

#define CHIME_KEY_WIDTH   54   /**< Chiều ngang nút chọn âm báo, pixel */

static const char *const s_chime_names[CHIME_COUNT] = {
    [CHIME_NONE] = "Tắt",
    [CHIME_TING] = "Ting",
    [CHIME_TAP] = "Tap tap",
};

static lv_obj_t *s_chime_keys[CHIME_COUNT];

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

static void update_chime_row(void)
{
    for (chime_t chime = CHIME_NONE; chime < CHIME_COUNT; chime++) {
        settings_option_set_selected(s_chime_keys[chime], chime == settings_get()->notification_chime);
    }
}

static void on_chime_clicked(lv_event_t *e)
{
    const chime_t chime = (chime_t)(intptr_t)lv_event_get_user_data(e);

    settings_t settings = *settings_get();
    settings.notification_chime = chime;
    settings_save(&settings);
    update_chime_row();
    sound_preview_chime(chime);
}

static void create_chime_row(lv_obj_t *list)
{
    lv_obj_t *row = settings_row_create(list, 2, &icon_chime, "Thông báo");

    for (chime_t chime = CHIME_NONE; chime < CHIME_COUNT; chime++) {
        lv_obj_t *key = settings_option_create(row, CHIME_COUNT - 1 - chime, CHIME_KEY_WIDTH, s_chime_names[chime]);
        lv_obj_add_event_cb(key, on_chime_clicked, LV_EVENT_CLICKED, (void *)(intptr_t)chime);
        s_chime_keys[chime] = key;
    }
    update_chime_row();
}

lv_obj_t *screen_settings_sound_create(void)
{
    lv_obj_t *screen = settings_page_create("Âm thanh");
    lv_obj_t *list = settings_list_create(screen, SETTINGS_PAGE_LIST_Y, 3);

    create_volume_row(list);
    create_touch_sound_row(list);
    create_chime_row(list);
    return screen;
}
