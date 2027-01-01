#include "ui/screens/screen_list.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "core/notifications.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/notification_age.h"
#include "ui/remote.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define SCREEN_MARGIN      8     /**< Khoảng cách từ mép màn hình tới danh sách, pixel */
#define HEADER_X           12    /**< Mép trái của dòng tiêu đề, pixel */
#define HEADER_Y           26    /**< Mép trên của dòng tiêu đề, pixel */
#define CLEAR_KEY_WIDTH    88    /**< Chiều ngang nút Xóa tất cả, pixel */
#define CLEAR_KEY_HEIGHT   40    /**< Chiều cao nút Xóa tất cả, pixel */

#define LIST_Y             74    /**< Mép trên của danh sách, pixel */
#define LIST_WIDTH         304   /**< Chiều ngang danh sách, pixel */
#define LIST_HEIGHT        150   /**< Chiều cao danh sách, vừa 3 dòng, pixel */
#define ROW_HEIGHT         50    /**< Chiều cao một thông báo, pixel */
#define ROW_PADDING        12    /**< Khoảng cách từ mép danh sách tới nội dung, pixel */
#define BADGE_SIZE         30    /**< Cạnh ô màu chứa chữ cái đầu của app, pixel */
#define NEW_DOT_SIZE       5     /**< Đường kính chấm báo chưa đọc, pixel */
#define TEXT_X             (ROW_PADDING + BADGE_SIZE + 10)
#define TEXT_WIDTH         (LIST_WIDTH - TEXT_X - ROW_PADDING)
#define TIME_WIDTH         60    /**< Chỗ dành cho thời gian ở cuối dòng, pixel */
#define TEXT_LINE_HEIGHT   19    /**< Chiều cao một dòng chữ manrope_12_bold, pixel */
#define TITLE_Y            7
#define BODY_Y             23

#define EMPTY_BADGE_SIZE   48    /**< Cạnh ô chứa chuông khi không có thông báo, pixel */
#define EMPTY_BADGE_Y      72    /**< Mép trên của ô chứa chuông, pixel */

#define REFRESH_MS         100   /**< Chu kỳ xem danh sách có đổi không */

static uint32_t s_read_time_s;      // Mốc đã đọc lúc mở màn, để vẫn thấy chấm cam trong lúc xem
static uint32_t s_shown_revision;
static uint32_t s_shown_minute;
static lv_obj_t *s_content;
static lv_obj_t *s_count_label;
static lv_obj_t *s_list;
static lv_obj_t *s_empty;

static lv_obj_t *create_layer(lv_obj_t *screen)
{
    return box_create(screen, LV_PCT(100), LV_PCT(100), 0, THEME_COLOR_BG);
}

static void create_empty(lv_obj_t *screen)
{
    s_empty = create_layer(screen);

    lv_obj_t *badge = box_create(s_empty, EMPTY_BADGE_SIZE, EMPTY_BADGE_SIZE, 14, THEME_COLOR_ACCENT_SOFT);
    lv_obj_align(badge, LV_ALIGN_TOP_MID, 0, EMPTY_BADGE_Y);
    lv_obj_center(icon_create(badge, &icon_notifications, THEME_COLOR_ACCENT));

    lv_obj_t *title = text_create(s_empty, "Không có thông báo", THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(title, &manrope_16_extrabold, 0);
    lv_obj_align_to(title, badge, LV_ALIGN_OUT_BOTTOM_MID, 0, 8);

    lv_obj_t *hint = text_create(s_empty, "Thông báo mới từ PC sẽ hiện ở đây", THEME_COLOR_TEXT_DIM);
    lv_obj_align_to(hint, title, LV_ALIGN_OUT_BOTTOM_MID, 0, 2);
}

static void on_clear_clicked(lv_event_t *e)
{
    remote_clear_notifications();
}

static void create_header(lv_obj_t *parent)
{
    lv_obj_t *key = key_create(parent, false, CLEAR_KEY_WIDTH, CLEAR_KEY_HEIGHT);
    lv_obj_align(key, LV_ALIGN_TOP_RIGHT, -SCREEN_MARGIN, HEADER_Y);
    lv_obj_center(text_create(key, "Xóa tất cả", THEME_COLOR_TEXT));
    lv_obj_add_event_cb(key, on_clear_clicked, LV_EVENT_CLICKED, NULL);

    s_count_label = text_create(parent, "", THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(s_count_label, &manrope_16_extrabold, 0);
    lv_obj_set_pos(s_count_label, HEADER_X, HEADER_Y + 9);
}

static lv_obj_t *create_list(lv_obj_t *parent)
{
    lv_obj_t *list = box_create(parent, LIST_WIDTH, LIST_HEIGHT, 14, THEME_COLOR_SURFACE);
    lv_obj_set_pos(list, SCREEN_MARGIN, LIST_Y);
    lv_obj_set_style_outline_width(list, 1, 0);
    lv_obj_set_style_outline_color(list, THEME_COLOR_OUTLINE, 0);

    lv_obj_add_flag(list, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);   // Phải nhận chạm thì mới cuộn được
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_style_width(list, 3, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(list, 2, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_right(list, 3, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_ver(list, 8, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(list, THEME_COLOR_KEY_EDGE, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_SCROLLBAR);
    return list;
}

static void create_badge(lv_obj_t *list, int32_t y, const notification_t *notification)
{
    const lv_color_t color = lv_color_hex(notification->color);
    lv_obj_t *badge = box_create(list, BADGE_SIZE, BADGE_SIZE, 9, color);
    lv_obj_set_pos(badge, ROW_PADDING, y + (ROW_HEIGHT - BADGE_SIZE) / 2);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER * 16 / 100, 0);

    const char *app = notification->app[0] != '\0' ? notification->app : "?";
    int letter_size = 1;
    while ((app[letter_size] & 0xC0) == 0x80) {
        letter_size++;   // Một chữ có dấu chiếm nhiều byte trong UTF-8
    }
    lv_obj_t *letter = text_create(badge, "", color);
    lv_label_set_text_fmt(letter, "%.*s", letter_size, app);
    lv_obj_set_style_text_font(letter, &manrope_16_extrabold, 0);
    lv_obj_center(letter);
}

static void create_line(lv_obj_t *list, int32_t y, int32_t width, const char *text, lv_color_t color)
{
    lv_obj_t *label = text_create(list, text, color);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(label, width, TEXT_LINE_HEIGHT);
    lv_obj_set_pos(label, TEXT_X, y);
}

static void create_time(lv_obj_t *list, int32_t y, uint32_t utc_s)
{
    char age[NOTIFICATION_AGE_SIZE];
    notification_age_format(utc_s, age);
    lv_obj_align(text_create(list, age, THEME_COLOR_TEXT_DIM), LV_ALIGN_TOP_RIGHT, -ROW_PADDING, y);
}

static void create_row(lv_obj_t *list, size_t index, const notification_t *notification)
{
    const int32_t y = (int32_t)index * ROW_HEIGHT;

    if (index > 0) {
        lv_obj_t *divider = box_create(list, LIST_WIDTH - 2 * ROW_PADDING, 1, 0, THEME_COLOR_DIVIDER);
        lv_obj_set_pos(divider, ROW_PADDING, y);
    }
    if (notification->utc_s > s_read_time_s) {
        lv_obj_t *dot = box_create(list, NEW_DOT_SIZE, NEW_DOT_SIZE, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT);
        lv_obj_set_pos(dot, (ROW_PADDING - NEW_DOT_SIZE) / 2, y + (ROW_HEIGHT - NEW_DOT_SIZE) / 2);
    }

    const char *title = notification->title[0] != '\0' ? notification->title : notification->app;
    create_badge(list, y, notification);
    create_line(list, y + TITLE_Y, TEXT_WIDTH - TIME_WIDTH, title, THEME_COLOR_TEXT);
    create_line(list, y + BODY_Y, TEXT_WIDTH, notification->body, THEME_COLOR_TEXT_DIM);
    create_time(list, y + TITLE_Y, notification->utc_s);
}

static void show_count(size_t count)
{
    const size_t new_count = notifications_count_after(s_read_time_s);
    if (new_count > 0) {
        lv_label_set_text_fmt(s_count_label, "%u mới", (unsigned)new_count);
    } else {
        lv_label_set_text_fmt(s_count_label, "%u thông báo", (unsigned)count);
    }
}

static void show_notifications(void)
{
    static notification_t notification;   // Quá lớn để nằm trên stack
    notifications_mark_read();
    s_shown_revision = notifications_get_revision();
    s_shown_minute = notification_age_get_minute();

    const int32_t scroll_y = lv_obj_get_scroll_y(s_list);
    lv_obj_clean(s_list);
    size_t count = 0;
    while (notifications_get(count, &notification)) {
        create_row(s_list, count, &notification);
        count++;
    }
    lv_obj_update_layout(s_list);
    lv_obj_scroll_to_y(s_list, scroll_y, LV_ANIM_OFF);

    show_count(count);
    lv_obj_set_flag(s_content, LV_OBJ_FLAG_HIDDEN, count == 0);
    lv_obj_set_flag(s_empty, LV_OBJ_FLAG_HIDDEN, count > 0);
}

static void on_refresh(lv_timer_t *timer)
{
    const bool is_changed = notifications_get_revision() != s_shown_revision;
    if (is_changed || notification_age_get_minute() != s_shown_minute) {
        show_notifications();
    }
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_notifications_create(void)
{
    lv_obj_t *screen = screen_create_base();
    create_empty(screen);
    s_content = create_layer(screen);
    create_header(s_content);
    s_list = create_list(s_content);

    s_read_time_s = notifications_get_read_time();
    show_notifications();

    lv_timer_t *timer = lv_timer_create(on_refresh, REFRESH_MS, NULL);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, timer);
    return screen;
}
