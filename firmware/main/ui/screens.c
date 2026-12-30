#include "ui/screens.h"

#include "esp_log.h"
#include "lvgl.h"

#include "ui/fonts/fonts.h"
#include "ui/quick_panel.h"
#include "ui/screens/screen_list.h"
#include "ui/status_bar.h"
#include "ui/swipe_hint.h"
#include "ui/theme.h"

static const char *TAG = "screens";

/**
 * @brief Thông tin một màn
 */
typedef struct {
    const char *name;             /**< Tên hiện trên thanh trạng thái */
    lv_obj_t *(*create)(void);    /**< Hàm tạo màn */
} screen_info_t;

static const screen_info_t s_screens[SCREEN_COUNT] = {
    [SCREEN_HOME] = {"Trang chính", screen_home_create},
    [SCREEN_MONITOR] = {"Theo dõi PC", screen_monitor_create},
    [SCREEN_MACRO] = {"Macro", screen_macro_create},
    [SCREEN_MEDIA] = {"Media", screen_media_create},
    [SCREEN_FOCUS] = {"Tập trung", screen_focus_create},
    [SCREEN_ALL_MODES] = {"Tất cả chế độ", screen_all_modes_create},
    [SCREEN_SETTINGS] = {"Cài đặt", screen_settings_create},
    [SCREEN_NOTIFICATIONS] = {"Thông báo", screen_notifications_create},
    [SCREEN_AUDIO] = {"Âm thanh", screen_audio_create},
    [SCREEN_POWER] = {"Nguồn", screen_power_create},
    [SCREEN_WAITING] = {"Không thấy PC", screen_waiting_create},
    [SCREEN_SETTINGS_DISPLAY] = {"Cài đặt", screen_settings_display_create},
    [SCREEN_SETTINGS_SOUND] = {"Cài đặt", screen_settings_sound_create},
    [SCREEN_SETTINGS_DOCK] = {"Cài đặt", screen_settings_dock_create},
    [SCREEN_SETTINGS_CONNECTION] = {"Cài đặt", screen_settings_connection_create},
    [SCREEN_SETTINGS_DEVICE] = {"Cài đặt", screen_settings_device_create},
};

static screen_id_t s_current = SCREEN_HOME;
static screen_id_t s_last_mode = SCREEN_HOME;
static screens_changed_cb_t s_on_changed;

lv_obj_t *screen_create_base(void)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, THEME_COLOR_BG, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    return screen;
}

lv_obj_t *screen_create_blank(const char *name)
{
    lv_obj_t *screen = screen_create_base();

    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, name);
    lv_obj_set_style_text_font(label, &manrope_12_bold, 0);
    lv_obj_set_style_text_color(label, THEME_COLOR_TEXT_FAINT, 0);
    lv_obj_center(label);
    return screen;
}

void screens_set_on_changed(screens_changed_cb_t on_changed)
{
    s_on_changed = on_changed;
}

void screens_show(screen_id_t id, uint32_t fade_ms)
{
    const bool was_waiting = s_current == SCREEN_WAITING;
    s_current = id;
    if (id != SCREEN_ALL_MODES && id != SCREEN_WAITING) {
        s_last_mode = screens_get_mode(id);
    }

    if (was_waiting) swipe_hint_show();

    // Có thể tự đổi màn khi PC kết nối, lúc đó bảng nhanh đang mở thì giữ tên của bảng
    if (!quick_panel_is_open()) screens_show_title();
    lv_screen_load_anim(s_screens[id].create(), LV_SCREEN_LOAD_ANIM_FADE_IN, fade_ms, 0, true);
    ESP_LOGI(TAG, "Show %s", s_screens[id].name);
    if (s_on_changed != NULL) s_on_changed();
}

void screens_show_title(void)
{
    status_bar_set_title(s_current == SCREEN_HOME ? "" : s_screens[s_current].name);
}

screen_id_t screens_get_current(void)
{
    return s_current;
}

screen_id_t screens_get_last_mode(void)
{
    return s_last_mode;
}

const char *screens_get_name(screen_id_t id)
{
    return s_screens[id].name;
}

screen_id_t screens_get_mode(screen_id_t id)
{
    return id >= SCREEN_SETTINGS_DISPLAY && id <= SCREEN_SETTINGS_DEVICE ? SCREEN_SETTINGS : id;
}
