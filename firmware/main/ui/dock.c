#include "ui/dock.h"

#include <stdint.h>

#include "lvgl.h"

#include "ui/icons/icons.h"
#include "ui/screens.h"
#include "ui/status_bar.h"
#include "ui/theme.h"

#define DOCK_MARGIN         8     /**< Khoảng cách tới mép màn hình, pixel */
#define DOCK_HEIGHT         52    /**< Chiều cao dock, pixel */
#define DOCK_PADDING        6     /**< Khoảng cách từ mép dock tới nút, pixel */
#define DOCK_RADIUS         18    /**< Bán kính góc dock, pixel */
#define KEY_SIZE            40    /**< Cạnh nút, pixel */
#define KEY_GAP             2     /**< Khoảng cách giữa hai nút, pixel */
#define KEY_RADIUS          12    /**< Bán kính góc nút, pixel */
#define KEY_EXT_CLICK       2     /**< Nới vùng chạm mỗi phía để đủ 44 pixel */
#define DIVIDER_HEIGHT      24    /**< Chiều cao vạch ngăn, pixel */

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

static lv_obj_t *s_scrim;
static lv_obj_t *s_key_objs[KEY_COUNT];

static int32_t key_x(size_t index)
{
    return DOCK_PADDING + (int32_t)index * (KEY_SIZE + KEY_GAP);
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
    lv_obj_add_event_cb(scrim, on_scrim_clicked, LV_EVENT_CLICKED, NULL);
    return scrim;
}

static lv_obj_t *create_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_remove_style_all(bar);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(bar, lv_display_get_horizontal_resolution(NULL) - 2 * DOCK_MARGIN, DOCK_HEIGHT);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -DOCK_MARGIN);
    lv_obj_set_style_radius(bar, DOCK_RADIUS, 0);
    lv_obj_set_style_bg_color(bar, THEME_COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_outline_width(bar, 1, 0);
    lv_obj_set_style_outline_color(bar, THEME_COLOR_OUTLINE, 0);
    lv_obj_set_style_shadow_width(bar, 12, 0);
    lv_obj_set_style_shadow_offset_y(bar, 4, 0);
    lv_obj_set_style_shadow_color(bar, THEME_COLOR_TEXT, 0);
    lv_obj_set_style_shadow_opa(bar, LV_OPA_COVER * 22 / 100, 0);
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
    s_scrim = create_scrim();
    lv_obj_t *bar = create_bar(s_scrim);

    create_divider(bar);
    for (size_t i = 0; i < KEY_COUNT; i++) {
        s_key_objs[i] = create_key(bar, i);
    }
    dock_close();
}

void dock_open(void)
{
    for (size_t i = 0; i < KEY_COUNT; i++) {
        lv_obj_set_state(s_key_objs[i], LV_STATE_CHECKED, s_keys[i].screen == screens_get_current());
    }
    lv_obj_remove_flag(s_scrim, LV_OBJ_FLAG_HIDDEN);
}

void dock_close(void)
{
    lv_obj_add_flag(s_scrim, LV_OBJ_FLAG_HIDDEN);
}
