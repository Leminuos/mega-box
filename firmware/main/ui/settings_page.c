#include "ui/settings_page.h"

#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/screens.h"
#include "ui/screens/screen_list.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define SCREEN_MARGIN     8    /**< Khoảng cách từ mép màn hình tới nội dung, pixel */
#define HEADER_Y          22   /**< Mép trên của nút quay lại, pixel */
#define BACK_KEY_WIDTH    40   /**< Chiều ngang nút quay lại, pixel */
#define BACK_KEY_HEIGHT   38   /**< Chiều cao nút quay lại, pixel */
#define BACK_KEY_EXT_CLICK  22   /**< Nới vùng chạm mỗi phía, đủ phủ kín góc màn hình vì chạm ở mép hay bị lệch */
#define SLIDER_WIDTH      120  /**< Chiều dài thanh trượt, pixel */
#define PERCENT_WIDTH     34   /**< Chỗ dành cho số phần trăm, pixel */
#define OPTION_HEIGHT     28   /**< Chiều cao nút lựa chọn, pixel */
#define OPTION_EXT_CLICK  6    /**< Nới vùng chạm mỗi phía để cao đủ 40 pixel */
#define BADGE_SIZE        26   /**< Cạnh ô màu chứa biểu tượng, pixel */

static void on_back_clicked(lv_event_t *e)
{
    screens_show(SCREEN_SETTINGS, 0);
}

lv_obj_t *settings_page_create(const char *title)
{
    lv_obj_t *screen = screen_create_base();

    lv_obj_t *back = key_create(screen, false, BACK_KEY_WIDTH, BACK_KEY_HEIGHT);
    lv_obj_set_pos(back, SCREEN_MARGIN, HEADER_Y);
    lv_obj_set_ext_click_area(back, BACK_KEY_EXT_CLICK);
    lv_obj_center(icon_create(back, &icon_back, THEME_COLOR_TEXT));
    lv_obj_add_event_cb(back, on_back_clicked, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label = text_create(screen, title, THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(label, &manrope_16_extrabold, 0);
    lv_obj_align_to(label, back, LV_ALIGN_OUT_RIGHT_MID, 8, 0);
    return screen;
}

lv_obj_t *settings_card_create(lv_obj_t *screen, int32_t x, int32_t y, int32_t width, int32_t height)
{
    lv_obj_t *card = box_create(screen, width, height, 14, THEME_COLOR_SURFACE);
    lv_obj_set_pos(card, SCREEN_MARGIN + x, y);
    lv_obj_set_style_outline_width(card, 1, 0);
    lv_obj_set_style_outline_color(card, THEME_COLOR_OUTLINE, 0);
    return card;
}

lv_obj_t *settings_list_create(lv_obj_t *screen, int32_t y, int32_t row_count)
{
    return settings_card_create(screen, 0, y, SETTINGS_ROW_WIDTH, row_count * SETTINGS_ROW_HEIGHT);
}

lv_obj_t *settings_row_create(lv_obj_t *list, int32_t index, const lv_image_dsc_t *icon, const char *name)
{
    lv_obj_t *row = box_create(list, SETTINGS_ROW_WIDTH, SETTINGS_ROW_HEIGHT, 14, THEME_COLOR_SURFACE);
    lv_obj_set_y(row, index * SETTINGS_ROW_HEIGHT);
    if (index > 0) {
        box_create(row, SETTINGS_ROW_WIDTH, 1, 0, THEME_COLOR_DIVIDER);
    }

    lv_obj_t *badge = box_create(row, BADGE_SIZE, BADGE_SIZE, 8, THEME_COLOR_ACCENT_SOFT);
    lv_obj_align(badge, LV_ALIGN_LEFT_MID, SETTINGS_ROW_PADDING, 0);
    lv_obj_center(icon_create(badge, icon, THEME_COLOR_ACCENT));

    lv_obj_align(text_create(row, name, THEME_COLOR_TEXT), LV_ALIGN_LEFT_MID, SETTINGS_ROW_PADDING + BADGE_SIZE + 8, 0);
    return row;
}

static void show_percent(lv_obj_t *label, int32_t percent)
{
    lv_label_set_text_fmt(label, "%d%%", (int)percent);
    lv_obj_align(label, LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING, 0);
}

static void on_slider_changed(lv_event_t *e)
{
    show_percent(lv_event_get_user_data(e), lv_slider_get_value(lv_event_get_target_obj(e)));
}

lv_obj_t *settings_slider_create(lv_obj_t *row, int32_t percent)
{
    lv_obj_t *label = text_create(row, "", THEME_COLOR_TEXT_DIM);
    show_percent(label, percent);

    lv_obj_t *slider = slider_create(row, SLIDER_WIDTH, 0, 100);
    lv_slider_set_value(slider, percent, LV_ANIM_OFF);
    lv_obj_align(slider, LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING - PERCENT_WIDTH - 8, 0);
    lv_obj_add_event_cb(slider, on_slider_changed, LV_EVENT_VALUE_CHANGED, label);
    return slider;
}

lv_obj_t *settings_option_create(lv_obj_t *row, int32_t right_position, int32_t width, const char *label)
{
    lv_obj_t *option = key_create(row, false, width, OPTION_HEIGHT);
    const int32_t right = SETTINGS_ROW_PADDING + right_position * (width + SETTINGS_OPTION_GAP);
    lv_obj_align(option, LV_ALIGN_RIGHT_MID, -right, 0);
    lv_obj_set_style_radius(option, 9, 0);
    lv_obj_set_ext_click_area(option, OPTION_EXT_CLICK);
    lv_obj_center(text_create(option, label, THEME_COLOR_TEXT_DIM));
    return option;
}

void settings_option_set_selected(lv_obj_t *option, bool selected)
{
    key_set_primary(option, selected);
    lv_obj_set_style_text_color(lv_obj_get_child(option, 0), selected ? lv_color_white() : THEME_COLOR_TEXT_DIM, 0);
}
