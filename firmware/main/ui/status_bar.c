#include "ui/status_bar.h"

#include "lvgl.h"

#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/theme.h"

#define BATTERY_FILL_MAX    12   /**< Bề rộng phần ruột khi pin đầy, pixel */

static lv_obj_t *s_title;
static lv_obj_t *s_battery_fill;
static lv_obj_t *s_battery_label;

static lv_obj_t *create_box(lv_obj_t *parent, int32_t width, int32_t height)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(box, width, height);
    return box;
}

static lv_obj_t *create_filled_box(lv_obj_t *parent, int32_t width, int32_t height, int32_t radius, lv_color_t color)
{
    lv_obj_t *box = create_box(parent, width, height);
    lv_obj_set_style_radius(box, radius, 0);
    lv_obj_set_style_bg_color(box, color, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    return box;
}

static lv_obj_t *create_row(lv_obj_t *parent, lv_align_t align, int32_t gap)
{
    lv_obj_t *row = create_box(parent, LV_SIZE_CONTENT, LV_PCT(100));
    lv_obj_align(row, align, 0, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, gap, 0);
    return row;
}

static lv_obj_t *create_icon(lv_obj_t *parent, const lv_image_dsc_t *source)
{
    lv_obj_t *icon = lv_image_create(parent);
    lv_image_set_src(icon, source);
    lv_obj_set_style_image_recolor(icon, THEME_COLOR_TEXT_DIM, 0);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
    return icon;
}

static void create_bell(lv_obj_t *parent)
{
    lv_obj_t *bell = create_icon(parent, &icon_bell);
    lv_obj_add_flag(bell, LV_OBJ_FLAG_OVERFLOW_VISIBLE);   // Viền chấm báo lấn ra ngoài chuông 1 pixel

    // Viền cùng màu nền để tách chấm khỏi nét chuông
    lv_obj_t *dot = create_filled_box(bell, 5, 5, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT);
    lv_obj_set_pos(dot, 8, 0);
    lv_obj_set_style_outline_width(dot, 1, 0);
    lv_obj_set_style_outline_color(dot, THEME_COLOR_BG, 0);
}

static void create_battery(lv_obj_t *parent)
{
    lv_obj_t *battery = create_box(parent, 18, 10);

    lv_obj_t *body = create_box(battery, 16, 10);
    lv_obj_set_style_radius(body, 2, 0);
    lv_obj_set_style_border_width(body, 1, 0);
    lv_obj_set_style_border_color(body, THEME_COLOR_TEXT_DIM, 0);
    lv_obj_set_style_pad_all(body, 1, 0);
    s_battery_fill = create_filled_box(body, 0, LV_PCT(100), 0, THEME_COLOR_TEXT_DIM);

    lv_obj_t *tip = create_filled_box(battery, 1, 4, 0, THEME_COLOR_TEXT_DIM);
    lv_obj_align(tip, LV_ALIGN_RIGHT_MID, 0, 0);

    s_battery_label = lv_label_create(parent);
    lv_label_set_text(s_battery_label, "--%");
}

void status_bar_create(void)
{
    lv_obj_t *bar = create_filled_box(lv_layer_top(), LV_PCT(100), STATUS_BAR_HEIGHT, 0, THEME_COLOR_BG);
    lv_obj_set_style_pad_hor(bar, 8, 0);
    lv_obj_set_style_text_font(bar, &manrope_12_bold, 0);
    lv_obj_set_style_text_color(bar, THEME_COLOR_TEXT_DIM, 0);

    lv_obj_t *left = create_row(bar, LV_ALIGN_LEFT_MID, 6);
    lv_label_set_text(lv_label_create(left), "14:32");
    create_bell(left);

    s_title = lv_label_create(bar);
    lv_label_set_text(s_title, "");
    lv_obj_set_style_text_color(s_title, THEME_COLOR_TEXT, 0);
    lv_obj_align(s_title, LV_ALIGN_CENTER, 0, -1);

    lv_obj_t *right = create_row(bar, LV_ALIGN_RIGHT_MID, 5);
    create_icon(right, &icon_wifi);
    create_battery(right);
}

void status_bar_set_title(const char *title)
{
    lv_label_set_text(s_title, title);
}

void status_bar_set_battery(int percent)
{
    // Làm tròn lên để pin yếu vẫn còn thấy một vạch
    lv_obj_set_width(s_battery_fill, (BATTERY_FILL_MAX * percent + 99) / 100);
    lv_label_set_text_fmt(s_battery_label, "%d%%", percent);
}
