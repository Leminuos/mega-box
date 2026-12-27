#include "ui/dock.h"

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

#include "core/settings.h"
#include "ui/icons/icons.h"
#include "ui/quick_panel.h"
#include "ui/screens.h"
#include "ui/status_bar.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define DOCK_MARGIN         8     /**< Khoảng cách tới mép màn hình, pixel */
#define DOCK_HEIGHT         52    /**< Chiều cao dock, pixel */
#define DOCK_PADDING        6     /**< Khoảng cách từ mép dock tới nút, pixel */
#define DOCK_RADIUS         18    /**< Bán kính góc dock, pixel */
#define KEY_SIZE            40    /**< Cạnh nút, pixel */
#define KEY_GAP             2     /**< Khoảng cách giữa hai nút, pixel */
#define KEY_RADIUS          12    /**< Bán kính góc nút, pixel */
#define KEY_EXT_CLICK       2     /**< Nới vùng chạm mỗi phía để đủ 44 pixel */
#define DIVIDER_HEIGHT      24    /**< Chiều cao vạch ngăn, pixel */

#define SHOWN_Y             (-DOCK_MARGIN)       /**< Vị trí dock khi mở, so với đáy màn hình */
#define HIDDEN_Y            (DOCK_HEIGHT + 12)   /**< Vị trí dock khi ẩn, dư 12 pixel để giấu cả bóng đổ */
#define SLIDE_MS            200   /**< Thời gian trượt */

#define EDGE_HEIGHT         40    /**< Chiều cao vùng bắt đầu vuốt ở mép dưới */
#define SWIPE_MIN           15    /**< Vuốt lên ít nhất chừng này mới mở dock */

#define AUTO_HIDE_MS        4000  /**< Không chạm trong thời gian này thì dock tự ẩn */
#define IDLE_CHECK_MS       250   /**< Chu kỳ kiểm tra tự ẩn khi dock đang mở */

#define HINT_WIDTH          180   /**< Chiều ngang gợi ý vuốt lên, pixel */
#define HINT_HEIGHT         40    /**< Chiều cao gợi ý vuốt lên, pixel */
#define HINT_Y              (-14) /**< Vị trí gợi ý so với đáy màn hình, nằm ngay trên vạch gợi ý */
#define HINT_BOB            4     /**< Mũi tên nhún lên xuống chừng này, pixel */
#define HINT_BOB_MS         500   /**< Thời gian một lần nhún lên hoặc xuống */

/**
 * @brief Một nút trên dock
 */
typedef struct {
    screen_id_t screen;           /**< Màn mở khi chạm */
    const lv_image_dsc_t *icon;   /**< Biểu tượng của nút */
} dock_key_t;

static const dock_key_t s_keys[] = {
    {SCREEN_HOME, &icon_home},
    {SCREEN_MONITOR, &icon_monitor},
    {SCREEN_MACRO, &icon_macro},
    {SCREEN_MEDIA, &icon_media},
    {SCREEN_FOCUS, &icon_focus},
    {SCREEN_ALL_MODES, &icon_more},
    {SCREEN_SETTINGS, &icon_settings},
};

#define KEY_COUNT       (sizeof(s_keys) / sizeof(s_keys[0]))   /**< Số nút trên dock */
#define MODE_KEY_COUNT  5   /**< Số nút chế độ, đứng trước vạch ngăn */

static lv_obj_t *s_hint;   // NULL khi không hiện
static lv_obj_t *s_scrim;
static lv_obj_t *s_bar;
static lv_obj_t *s_key_objs[KEY_COUNT];
static lv_timer_t *s_idle_timer;
static bool s_is_open;

static lv_indev_t *s_touch;
static lv_timer_t *s_swipe_timer;
static lv_point_t s_swipe_start;

static int32_t key_x(size_t index)
{
    return DOCK_PADDING + (int32_t)index * (KEY_SIZE + KEY_GAP);
}

static void set_bar_y(void *bar, int32_t y)
{
    lv_obj_set_y(bar, y);
}

static void slide_bar(int32_t target_y, lv_anim_completed_cb_t on_completed)
{
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, s_bar);
    lv_anim_set_exec_cb(&anim, set_bar_y);
    lv_anim_set_values(&anim, lv_obj_get_y_aligned(s_bar), target_y);
    lv_anim_set_duration(&anim, SLIDE_MS);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_out);
    lv_anim_set_completed_cb(&anim, on_completed);
    lv_anim_start(&anim);
}

static void on_slide_out_done(lv_anim_t *anim)
{
    lv_obj_add_flag(s_scrim, LV_OBJ_FLAG_HIDDEN);
}

// Người dùng đã biết cách mở dock thì không nhắc lại, kể cả sau khi tắt box
static void finish_hint(void)
{
    if (s_hint == NULL) return;
    lv_obj_delete(s_hint);
    s_hint = NULL;

    settings_t settings = *settings_get();
    settings.dock_hint_done = true;
    settings_save(&settings);
}

static void dock_open(void)
{
    finish_hint();
    s_is_open = true;
    for (size_t i = 0; i < KEY_COUNT; i++) {
        lv_obj_set_state(s_key_objs[i], LV_STATE_CHECKED, s_keys[i].screen == screens_get_mode(screens_get_current()));
    }
    lv_obj_remove_flag(s_scrim, LV_OBJ_FLAG_HIDDEN);
    slide_bar(SHOWN_Y, NULL);
    lv_timer_resume(s_idle_timer);
}

static void dock_close(void)
{
    if (!s_is_open) return;
    s_is_open = false;
    lv_timer_pause(s_idle_timer);
    slide_bar(HIDDEN_Y, on_slide_out_done);
}

static void check_idle(lv_timer_t *timer)
{
    if (lv_display_get_inactive_time(NULL) >= AUTO_HIDE_MS) {
        dock_close();
    }
}

// Nghe mọi lần chạm thay vì đặt một lớp che ở mép dưới, để nút của màn nằm ở đó vẫn bấm được
static void on_press(lv_event_t *e)
{
    if (quick_panel_is_open()) {
        return;   // Lúc này vuốt lên là để đóng bảng nhanh
    }
    lv_indev_get_point(s_touch, &s_swipe_start);
    if (!s_is_open && s_swipe_start.y >= lv_display_get_vertical_resolution(NULL) - EDGE_HEIGHT) {
        lv_timer_resume(s_swipe_timer);
    }
}

// Chỉ chạy từ lúc chạm vào mép dưới tới lúc nhấc tay, vì LVGL không báo di chuyển cho thiết bị cảm ứng
static void track_swipe(lv_timer_t *timer)
{
    const bool pressed = lv_indev_get_state(s_touch) == LV_INDEV_STATE_PRESSED;
    lv_point_t point;
    lv_indev_get_point(s_touch, &point);

    const int32_t up = s_swipe_start.y - point.y;
    const bool swiped = up >= SWIPE_MIN && up > LV_ABS(point.x - s_swipe_start.x);
    if (swiped) {
        if (pressed) {
            lv_indev_wait_release(s_touch);   // Hủy lần chạm này để không bấm nhầm nút bên dưới
        }
        dock_open();
    }
    if (swiped || !pressed) {
        lv_timer_pause(timer);
    }
}

static void on_key_clicked(lv_event_t *e)
{
    const dock_key_t *key = lv_event_get_user_data(e);

    dock_close();
    if (key->screen != screens_get_current()) {
        screens_show(key->screen, 0);
    }
}

static void on_scrim_clicked(lv_event_t *e)
{
    dock_close();
}

static void set_floating_style(lv_obj_t *obj)
{
    lv_obj_set_style_outline_width(obj, 1, 0);
    lv_obj_set_style_outline_color(obj, THEME_COLOR_OUTLINE, 0);
    lv_obj_set_style_shadow_width(obj, 12, 0);
    lv_obj_set_style_shadow_offset_y(obj, 4, 0);
    lv_obj_set_style_shadow_color(obj, THEME_COLOR_TEXT, 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_COVER * 22 / 100, 0);
}

static void create_handle(void)
{
    lv_obj_t *handle = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(handle);
    lv_obj_remove_flag(handle, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(handle, 40, 4);
    lv_obj_align(handle, LV_ALIGN_BOTTOM_MID, 0, -5);
    lv_obj_set_style_radius(handle, 2, 0);
    lv_obj_set_style_bg_color(handle, THEME_COLOR_HANDLE, 0);
    lv_obj_set_style_bg_opa(handle, LV_OPA_COVER, 0);
}

static void set_arrow_y(void *arrow, int32_t y)
{
    lv_obj_set_style_translate_y(arrow, y, 0);
}

// Gợi ý không nhận chạm nên nút của màn nằm bên dưới vẫn bấm được
static void create_hint(void)
{
    s_hint = box_create(lv_layer_top(), HINT_WIDTH, HINT_HEIGHT, 14, THEME_COLOR_SURFACE);
    lv_obj_align(s_hint, LV_ALIGN_BOTTOM_MID, 0, HINT_Y);
    set_floating_style(s_hint);

    lv_obj_t *badge = box_create(s_hint, 26, 26, 9, THEME_COLOR_ACCENT_SOFT);
    lv_obj_align(badge, LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_t *arrow = icon_create(badge, &icon_swipe_up, THEME_COLOR_ACCENT);
    lv_obj_center(arrow);
    lv_obj_align(text_create(s_hint, "Vuốt lên để mở menu", THEME_COLOR_TEXT), LV_ALIGN_LEFT_MID, 42, 0);

    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, arrow);
    lv_anim_set_exec_cb(&anim, set_arrow_y);
    lv_anim_set_values(&anim, HINT_BOB / 2, -HINT_BOB / 2);
    lv_anim_set_duration(&anim, HINT_BOB_MS);
    lv_anim_set_reverse_duration(&anim, HINT_BOB_MS);
    lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
    lv_anim_start(&anim);
}

static lv_obj_t *create_scrim(void)
{
    // Chừa thanh trạng thái, chỉ làm tối phần nội dung
    lv_obj_t *scrim = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(scrim);
    lv_obj_remove_flag(scrim, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(scrim, LV_PCT(100), lv_display_get_vertical_resolution(NULL) - STATUS_BAR_HEIGHT);
    lv_obj_set_y(scrim, STATUS_BAR_HEIGHT);
    lv_obj_set_style_bg_color(scrim, THEME_COLOR_TEXT, 0);
    lv_obj_set_style_bg_opa(scrim, LV_OPA_COVER * 45 / 100, 0);
    lv_obj_add_flag(scrim, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(scrim, on_scrim_clicked, LV_EVENT_CLICKED, NULL);
    return scrim;
}

static lv_obj_t *create_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_remove_style_all(bar);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(bar, lv_display_get_horizontal_resolution(NULL) - 2 * DOCK_MARGIN, DOCK_HEIGHT);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, HIDDEN_Y);
    lv_obj_set_style_radius(bar, DOCK_RADIUS, 0);
    lv_obj_set_style_bg_color(bar, THEME_COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    set_floating_style(bar);
    return bar;
}

static lv_obj_t *create_key(lv_obj_t *bar, size_t index)
{
    lv_obj_t *key = lv_image_create(bar);
    lv_image_set_src(key, s_keys[index].icon);
    lv_image_set_inner_align(key, LV_IMAGE_ALIGN_CENTER);
    lv_obj_set_size(key, KEY_SIZE, KEY_SIZE);
    lv_obj_set_pos(key, key_x(index), DOCK_PADDING);
    lv_obj_set_style_radius(key, KEY_RADIUS, 0);
    lv_obj_set_style_image_recolor(key, index < MODE_KEY_COUNT ? THEME_COLOR_TEXT : THEME_COLOR_TEXT_DIM, 0);
    lv_obj_set_style_image_recolor_opa(key, LV_OPA_COVER, 0);

    lv_obj_set_style_bg_color(key, THEME_COLOR_PRESSED, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(key, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(key, THEME_COLOR_ACCENT_SOFT, LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(key, LV_OPA_COVER, LV_STATE_CHECKED);
    lv_obj_set_style_image_recolor(key, THEME_COLOR_ACCENT, LV_STATE_CHECKED);

    // Ảnh của LVGL mặc định không nhận chạm
    lv_obj_add_flag(key, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(key, KEY_EXT_CLICK);
    lv_obj_add_event_cb(key, on_key_clicked, LV_EVENT_CLICKED, (void *)&s_keys[index]);
    return key;
}

static void create_divider(lv_obj_t *bar)
{
    lv_obj_t *divider = lv_obj_create(bar);
    lv_obj_remove_style_all(divider);
    lv_obj_remove_flag(divider, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(divider, 1, DIVIDER_HEIGHT);
    lv_obj_set_pos(divider, key_x(MODE_KEY_COUNT) - 1, (DOCK_HEIGHT - DIVIDER_HEIGHT) / 2);
    lv_obj_set_style_bg_color(divider, THEME_COLOR_OUTLINE, 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);
}

void dock_create(void)
{
    // Tạo trước để nằm dưới dock
    create_handle();
    if (!settings_get()->dock_hint_done) {
        create_hint();
    }
    s_scrim = create_scrim();
    s_bar = create_bar(s_scrim);

    create_divider(s_bar);
    for (size_t i = 0; i < KEY_COUNT; i++) {
        s_key_objs[i] = create_key(s_bar, i);
    }

    s_touch = lv_indev_get_next(NULL);
    s_swipe_timer = lv_timer_create(track_swipe, LV_DEF_REFR_PERIOD, NULL);
    lv_timer_pause(s_swipe_timer);
    lv_indev_add_event_cb(s_touch, on_press, LV_EVENT_PRESSED, NULL);

    s_idle_timer = lv_timer_create(check_idle, IDLE_CHECK_MS, NULL);
    lv_timer_pause(s_idle_timer);
}

bool dock_has_mode(screen_id_t screen)
{
    for (size_t i = 0; i < MODE_KEY_COUNT; i++) {
        if (s_keys[i].screen == screen) {
            return true;
        }
    }
    return false;
}
