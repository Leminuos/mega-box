#include "ui/status_bar.h"

#include "lvgl.h"

#include "core/notifications.h"
#include "ui/clock_text.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/theme.h"

#define BATTERY_FILL_MAX    12   /**< Bề rộng phần ruột khi pin đầy, pixel */
#define BELL_PERIOD_MS      200  /**< Chu kỳ xem còn thông báo chưa đọc không */

static lv_style_t s_content_style;   // Màu chung của chữ và biểu tượng, đổi theo kết nối
static lv_obj_t *s_bar;
static lv_obj_t *s_title;
static lv_obj_t *s_pc_off_icon;
static lv_obj_t *s_bell_dot;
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

static lv_obj_t *create_content_box(lv_obj_t *parent, int32_t width, int32_t height)
{
    lv_obj_t *box = create_box(parent, width, height);
    lv_obj_add_style(box, &s_content_style, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    return box;
}

static lv_obj_t *create_label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_add_style(label, &s_content_style, 0);
    return label;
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
    lv_obj_add_style(icon, &s_content_style, 0);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
    return icon;
}

static void update_bell(lv_timer_t *timer)
{
    static uint32_t shown_revision;
    const uint32_t revision = notifications_get_revision();
    if (revision == shown_revision) return;

    shown_revision = revision;
    const bool has_unread = notifications_count_after(notifications_get_read_time()) > 0;
    lv_obj_set_flag(s_bell_dot, LV_OBJ_FLAG_HIDDEN, !has_unread);
}

static void create_bell(lv_obj_t *parent)
{
    lv_obj_t *bell = create_icon(parent, &icon_bell);
    lv_obj_add_flag(bell, LV_OBJ_FLAG_OVERFLOW_VISIBLE);   // Viền chấm báo lấn ra ngoài chuông 1 pixel

    // Viền cùng màu nền để tách chấm khỏi nét chuông
    s_bell_dot = create_filled_box(bell, 5, 5, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT);
    lv_obj_set_pos(s_bell_dot, 8, 0);
    lv_obj_set_style_outline_width(s_bell_dot, 1, 0);
    lv_obj_set_style_outline_color(s_bell_dot, THEME_COLOR_BG, 0);
    lv_obj_add_flag(s_bell_dot, LV_OBJ_FLAG_HIDDEN);
    lv_timer_create(update_bell, BELL_PERIOD_MS, NULL);
}

static void create_battery(lv_obj_t *parent)
{
    lv_obj_t *battery = create_box(parent, 18, 10);

    lv_obj_t *body = create_box(battery, 16, 10);
    lv_obj_set_style_radius(body, 2, 0);
    lv_obj_set_style_border_width(body, 1, 0);
    lv_obj_add_style(body, &s_content_style, 0);
    lv_obj_set_style_pad_all(body, 1, 0);
    s_battery_fill = create_content_box(body, 0, LV_PCT(100));

    lv_obj_t *tip = create_content_box(battery, 1, 4);
    lv_obj_align(tip, LV_ALIGN_RIGHT_MID, 0, 0);

    s_battery_label = create_label(parent, "--%");
}

void status_bar_create(void)
{
    lv_style_init(&s_content_style);

    s_bar = create_filled_box(lv_layer_top(), LV_PCT(100), STATUS_BAR_HEIGHT, 0, THEME_COLOR_BG);
    lv_obj_set_style_pad_hor(s_bar, 8, 0);
    lv_obj_set_style_text_font(s_bar, &manrope_12_bold, 0);

    lv_obj_t *left = create_row(s_bar, LV_ALIGN_LEFT_MID, 6);
    clock_text_bind_time(create_label(left, ""));
    create_bell(left);

    s_title = lv_label_create(s_bar);
    lv_label_set_text(s_title, "");
    lv_obj_align(s_title, LV_ALIGN_CENTER, 0, -1);

    lv_obj_t *right = create_row(s_bar, LV_ALIGN_RIGHT_MID, 5);
    s_pc_off_icon = create_icon(right, &icon_pc_off);
    create_icon(right, &icon_wifi);
    create_battery(right);

    status_bar_set_connected(false);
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

void status_bar_set_connected(bool is_connected)
{
    const lv_color_t content_color = is_connected ? THEME_COLOR_TEXT_DIM : THEME_COLOR_BAD;
    lv_style_set_text_color(&s_content_style, content_color);
    lv_style_set_image_recolor(&s_content_style, content_color);
    lv_style_set_border_color(&s_content_style, content_color);
    lv_style_set_bg_color(&s_content_style, content_color);
    lv_obj_report_style_change(&s_content_style);

    lv_obj_set_style_bg_color(s_bar, is_connected ? THEME_COLOR_BG : THEME_COLOR_BAD_SOFT, 0);
    lv_obj_set_style_text_color(s_title, is_connected ? THEME_COLOR_TEXT : THEME_COLOR_BAD, 0);
    lv_obj_set_flag(s_pc_off_icon, LV_OBJ_FLAG_HIDDEN, is_connected);
}
