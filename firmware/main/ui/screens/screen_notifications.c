#include "ui/screens/screen_list.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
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

/**
 * @brief Một thông báo
 */
typedef struct {
    uint32_t color;         /**< Màu đại diện của app, dạng 0x00RRGGBB */
    const char *app;        /**< Tên app */
    const char *title;      /**< Tiêu đề hoặc người gửi */
    const char *body;       /**< Nội dung */
    uint16_t minutes_ago;   /**< Đã nhận cách đây bao lâu, phút */
    bool is_new;            /**< Chưa đọc */
} notification_t;

// Dữ liệu giả tới khi app gửi thông báo thật
static const notification_t s_notifications[] = {
    {0x5B47A8, "Zalo", "Minh", "Tối nay 8h họp nhé, nhớ mang laptop", 2, true},
    {0x2463A6, "Mail", "Hóa đơn điện", "Hóa đơn tháng 12 đã sẵn sàng", 15, true},
    {0x5B47A8, "Discord", "Nhóm thiết kế", "Lan: Mình vừa gửi bản mới của màn Trang chính", 28, true},
    {0xC2410C, "GitHub", "Build thành công", "Nhánh master, hết 3 phút 12 giây", 42, true},
    {0x237032, "Lịch", "Họp nhóm", "Bắt đầu lúc 15:00, phòng 302", 60, false},
    {0x0F766E, "Windows", "Đã cài bản cập nhật", "Khởi động lại máy để hoàn tất", 185, false},
};

#define NOTIFICATION_COUNT   (sizeof(s_notifications) / sizeof(s_notifications[0]))   /**< Số thông báo giả */

static bool s_is_cleared;   // Giữ tới khi khởi động lại box
static lv_obj_t *s_content;

static void create_empty(lv_obj_t *screen)
{
    lv_obj_t *badge = box_create(screen, EMPTY_BADGE_SIZE, EMPTY_BADGE_SIZE, 14, THEME_COLOR_ACCENT_SOFT);
    lv_obj_align(badge, LV_ALIGN_TOP_MID, 0, EMPTY_BADGE_Y);
    lv_obj_center(icon_create(badge, &icon_notifications, THEME_COLOR_ACCENT));

    lv_obj_t *title = text_create(screen, "Không có thông báo", THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(title, &manrope_16_extrabold, 0);
    lv_obj_align_to(title, badge, LV_ALIGN_OUT_BOTTOM_MID, 0, 8);

    lv_obj_t *hint = text_create(screen, "Thông báo mới từ PC sẽ hiện ở đây", THEME_COLOR_TEXT_DIM);
    lv_obj_align_to(hint, title, LV_ALIGN_OUT_BOTTOM_MID, 0, 2);
}

static void on_clear_clicked(lv_event_t *e)
{
    s_is_cleared = true;
    lv_obj_add_flag(s_content, LV_OBJ_FLAG_HIDDEN);
    create_empty(lv_obj_get_parent(s_content));
}

static int count_new(void)
{
    int count = 0;
    for (size_t i = 0; i < NOTIFICATION_COUNT; i++) {
        if (s_notifications[i].is_new) count++;
    }
    return count;
}

static void create_header(lv_obj_t *parent)
{
    lv_obj_t *key = key_create(parent, false, CLEAR_KEY_WIDTH, CLEAR_KEY_HEIGHT);
    lv_obj_align(key, LV_ALIGN_TOP_RIGHT, -SCREEN_MARGIN, HEADER_Y);
    lv_obj_center(text_create(key, "Xóa tất cả", THEME_COLOR_TEXT));
    lv_obj_add_event_cb(key, on_clear_clicked, LV_EVENT_CLICKED, NULL);

    lv_obj_t *count = text_create(parent, "", THEME_COLOR_TEXT);
    lv_label_set_text_fmt(count, "%d mới", count_new());
    lv_obj_set_style_text_font(count, &manrope_16_extrabold, 0);
    lv_obj_update_layout(count);
    lv_obj_set_pos(count, HEADER_X, HEADER_Y + (CLEAR_KEY_HEIGHT - lv_obj_get_height(count)) / 2);

    lv_obj_t *day = text_create(parent, "Hôm nay", THEME_COLOR_TEXT_DIM);
    lv_obj_align_to(day, count, LV_ALIGN_OUT_RIGHT_MID, 8, 1);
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

    int letter_size = 1;
    while ((notification->app[letter_size] & 0xC0) == 0x80) {
        letter_size++;   // Một chữ có dấu chiếm nhiều byte trong UTF-8
    }
    lv_obj_t *letter = text_create(badge, "", color);
    lv_label_set_text_fmt(letter, "%.*s", letter_size, notification->app);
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

static void create_time(lv_obj_t *list, int32_t y, uint16_t minutes_ago)
{
    lv_obj_t *label = text_create(list, "", THEME_COLOR_TEXT_DIM);
    if (minutes_ago < 60) {
        lv_label_set_text_fmt(label, "%d phút", minutes_ago);
    } else {
        lv_label_set_text_fmt(label, "%d giờ", minutes_ago / 60);
    }
    lv_obj_align(label, LV_ALIGN_TOP_RIGHT, -ROW_PADDING, y);
}

static void create_row(lv_obj_t *list, size_t index)
{
    const notification_t *notification = &s_notifications[index];
    const int32_t y = (int32_t)index * ROW_HEIGHT;

    if (index > 0) {
        lv_obj_t *divider = box_create(list, LIST_WIDTH - 2 * ROW_PADDING, 1, 0, THEME_COLOR_DIVIDER);
        lv_obj_set_pos(divider, ROW_PADDING, y);
    }
    if (notification->is_new) {
        lv_obj_t *dot = box_create(list, NEW_DOT_SIZE, NEW_DOT_SIZE, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT);
        lv_obj_set_pos(dot, (ROW_PADDING - NEW_DOT_SIZE) / 2, y + (ROW_HEIGHT - NEW_DOT_SIZE) / 2);
    }

    create_badge(list, y, notification);
    create_line(list, y + TITLE_Y, TEXT_WIDTH - TIME_WIDTH, notification->title, THEME_COLOR_TEXT);
    create_line(list, y + BODY_Y, TEXT_WIDTH, notification->body, THEME_COLOR_TEXT_DIM);
    create_time(list, y + TITLE_Y, notification->minutes_ago);
}

static void create_content(lv_obj_t *screen)
{
    s_content = box_create(screen, LV_PCT(100), LV_PCT(100), 0, THEME_COLOR_BG);
    create_header(s_content);

    lv_obj_t *list = create_list(s_content);
    for (size_t i = 0; i < NOTIFICATION_COUNT; i++) {
        create_row(list, i);
    }
}

lv_obj_t *screen_notifications_create(void)
{
    lv_obj_t *screen = screen_create_base();
    if (s_is_cleared) {
        create_empty(screen);
    } else {
        create_content(screen);
    }
    return screen;
}
