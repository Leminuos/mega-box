#include "ui/screens/screen_list.h"

#include <stddef.h>
#include <stdint.h>

#include "boards/board.h"
#include "core/settings.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/settings_page.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define SLIDER_WIDTH        120   /**< Chiều dài thanh độ sáng, pixel */
#define PERCENT_WIDTH       34    /**< Chỗ dành cho số phần trăm, pixel */
#define DIM_KEY_WIDTH       44    /**< Chiều ngang nút chọn thời gian, pixel */
#define DIM_KEY_HEIGHT      28    /**< Chiều cao nút chọn thời gian, pixel */
#define DIM_KEY_GAP         4     /**< Khoảng cách giữa hai nút chọn thời gian, pixel */
#define DIM_KEY_EXT_CLICK   6     /**< Nới vùng chạm mỗi phía để cao đủ 40 pixel */

/**
 * @brief Một lựa chọn thời gian chờ trước khi giảm sáng
 */
typedef struct {
    uint16_t seconds;    /**< Thời gian, giây */
    const char *label;   /**< Chữ trên nút */
} dim_option_t;

static const dim_option_t s_dim_options[] = {
    {15, "15 s"},
    {30, "30 s"},
    {60, "1 phút"},
    {300, "5 phút"},
};

#define DIM_OPTION_COUNT   (sizeof(s_dim_options) / sizeof(s_dim_options[0]))   /**< Số lựa chọn thời gian */

static lv_obj_t *s_percent;
static lv_obj_t *s_dim_row;
static lv_obj_t *s_dim_keys[DIM_OPTION_COUNT];

static void show_percent(int32_t percent)
{
    lv_label_set_text_fmt(s_percent, "%d%%", (int)percent);
    lv_obj_align(s_percent, LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING, 0);
}

// Đang kéo thì chỉ đổi độ sáng, thả tay mới lưu để không ghi flash liên tục
static void on_brightness_changed(lv_event_t *e)
{
    const int32_t percent = lv_slider_get_value(lv_event_get_target_obj(e));

    show_percent(percent);
    board_display_set_brightness(percent);
}

static void on_brightness_released(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.brightness = lv_slider_get_value(lv_event_get_target_obj(e));
    settings_save(&settings);
}

static void create_brightness_row(lv_obj_t *list)
{
    lv_obj_t *row = settings_row_create(list, 0, &icon_sun, "Độ sáng");
    s_percent = text_create(row, "", THEME_COLOR_TEXT_DIM);
    show_percent(settings_get()->brightness);

    lv_obj_t *slider = slider_create(row, SLIDER_WIDTH, 0, 100);
    lv_slider_set_value(slider, settings_get()->brightness, LV_ANIM_OFF);
    lv_obj_align(slider, LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING - PERCENT_WIDTH - 8, 0);
    lv_obj_add_event_cb(slider, on_brightness_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(slider, on_brightness_released, LV_EVENT_RELEASED, NULL);
}

static void update_dim_row(void)
{
    const settings_t *settings = settings_get();

    lv_obj_set_style_opa(s_dim_row, settings->auto_dim ? LV_OPA_COVER : LV_OPA_40, 0);
    for (size_t i = 0; i < DIM_OPTION_COUNT; i++) {
        const bool selected = s_dim_options[i].seconds == settings->dim_after_s;
        key_set_primary(s_dim_keys[i], selected);
        lv_obj_set_style_text_color(lv_obj_get_child(s_dim_keys[i], 0),
                                    selected ? lv_color_white() : THEME_COLOR_TEXT_DIM, 0);
        lv_obj_set_state(s_dim_keys[i], LV_STATE_DISABLED, !settings->auto_dim);
    }
}

static void on_auto_dim_changed(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.auto_dim = lv_obj_has_state(lv_event_get_target_obj(e), LV_STATE_CHECKED);
    settings_save(&settings);
    update_dim_row();
}

static void create_auto_dim_row(lv_obj_t *list)
{
    lv_obj_t *row = settings_row_create(list, 1, &icon_moon, "Tự giảm sáng khi không dùng");
    lv_obj_t *toggle = switch_create(row, settings_get()->auto_dim);
    lv_obj_align(toggle, LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING, 0);
    lv_obj_add_event_cb(toggle, on_auto_dim_changed, LV_EVENT_VALUE_CHANGED, NULL);
}

static void on_dim_key_clicked(lv_event_t *e)
{
    const dim_option_t *option = lv_event_get_user_data(e);

    settings_t settings = *settings_get();
    settings.dim_after_s = option->seconds;
    settings_save(&settings);
    update_dim_row();
}

static void create_dim_after_row(lv_obj_t *list)
{
    s_dim_row = settings_row_create(list, 2, &icon_timer, "Tối sau");

    for (size_t i = 0; i < DIM_OPTION_COUNT; i++) {
        lv_obj_t *key = key_create(s_dim_row, false, DIM_KEY_WIDTH, DIM_KEY_HEIGHT);
        const int32_t keys_to_right = DIM_OPTION_COUNT - 1 - i;
        lv_obj_align(key, LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING - keys_to_right * (DIM_KEY_WIDTH + DIM_KEY_GAP), 0);
        lv_obj_set_style_radius(key, 9, 0);
        lv_obj_set_ext_click_area(key, DIM_KEY_EXT_CLICK);
        lv_obj_center(text_create(key, s_dim_options[i].label, THEME_COLOR_TEXT_DIM));
        lv_obj_add_event_cb(key, on_dim_key_clicked, LV_EVENT_CLICKED, (void *)&s_dim_options[i]);
        s_dim_keys[i] = key;
    }
    update_dim_row();
}

lv_obj_t *screen_settings_display_create(void)
{
    lv_obj_t *screen = settings_page_create("Hiển thị");
    lv_obj_t *list = settings_list_create(screen, SETTINGS_PAGE_LIST_Y, 3);

    create_brightness_row(list);
    create_auto_dim_row(list);
    create_dim_after_row(list);

    lv_obj_t *hint = text_create(screen, "Chạm vào màn hình để sáng lại.", THEME_COLOR_TEXT_DIM);
    lv_obj_set_pos(hint, 12, 189);
    return screen;
}
