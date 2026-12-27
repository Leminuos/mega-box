#include "ui/screens/screen_list.h"

#include <stdbool.h>
#include <stdint.h>

#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/weather_card.h"

#define SCREEN_MARGIN        8    /**< Khoảng cách từ mép màn hình tới các thẻ, pixel */
#define WEATHER_CARD_Y       24   /**< Mép trên của khối thời tiết, pixel */
#define BOTTOM_CARD_Y        130  /**< Mép trên của thẻ nhạc và thẻ thông báo, pixel */
#define BOTTOM_CARD_WIDTH    148  /**< Chiều ngang mỗi thẻ, pixel */
#define BOTTOM_CARD_HEIGHT   86   /**< Chiều cao mỗi thẻ, pixel */
#define BOTTOM_CARD_GAP      8    /**< Khoảng cách giữa hai thẻ, pixel */
#define BOTTOM_CARD_PADDING  10   /**< Khoảng cách từ mép thẻ tới nội dung bên trong, pixel */
#define TEXT_LINE_HEIGHT     19   /**< Chiều cao một dòng chữ manrope_12_bold, pixel */
#define SONG_PROGRESS_WIDTH  76   /**< Chiều dài thanh tiến độ bài hát, pixel */

// Dữ liệu giả tới khi app gửi thời tiết thật
static const weather_t s_weathers[] = {
    {WEATHER_SUNNY, 32, 33, 26},
    {WEATHER_CLOUDY, 29, 31, 25},
    {WEATHER_RAIN, 26, 29, 24},
    {WEATHER_STORM, 25, 28, 24},
    {WEATHER_NIGHT, 27, 32, 25},
};

static size_t s_weather_index;
static bool s_playing = true;

static lv_obj_t *create_box(lv_obj_t *parent, int32_t width, int32_t height, int32_t radius, lv_color_t color)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(box, width, height);
    lv_obj_set_style_radius(box, radius, 0);
    lv_obj_set_style_bg_color(box, color, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    return box;
}

static lv_obj_t *create_icon(lv_obj_t *parent, const lv_image_dsc_t *source, lv_color_t color)
{
    lv_obj_t *icon = lv_image_create(parent);
    lv_image_set_src(icon, source);
    lv_obj_set_style_image_recolor(icon, color, 0);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
    lv_obj_center(icon);
    return icon;
}

static lv_obj_t *create_text(lv_obj_t *parent, const char *text, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &manrope_12_bold, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

// Chữ dài hơn width thì cắt bớt và thêm dấu ba chấm
static lv_obj_t *create_short_text(lv_obj_t *parent, const char *text, lv_color_t color, int32_t width)
{
    lv_obj_t *label = create_text(parent, text, color);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(label, width, TEXT_LINE_HEIGHT);
    return label;
}

static void on_card_clicked(lv_event_t *e)
{
    screens_show((screen_id_t)(uintptr_t)lv_event_get_user_data(e), 0);
}

static lv_obj_t *create_card(lv_obj_t *screen, int32_t x, screen_id_t target)
{
    lv_obj_t *card = key_create(screen, false, BOTTOM_CARD_WIDTH, BOTTOM_CARD_HEIGHT);
    lv_obj_set_pos(card, x, BOTTOM_CARD_Y);
    lv_obj_add_event_cb(card, on_card_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)target);
    return card;
}

static void on_play_clicked(lv_event_t *e)
{
    s_playing = !s_playing;
    lv_image_set_src(lv_event_get_user_data(e), s_playing ? &icon_pause : &icon_play);
}

static void create_play_key(lv_obj_t *card)
{
    lv_obj_t *key = key_create(card, true, 40, 40);
    lv_obj_set_pos(key, BOTTOM_CARD_WIDTH - 48, BOTTOM_CARD_HEIGHT - 47);

    lv_obj_t *icon = create_icon(key, s_playing ? &icon_pause : &icon_play, lv_color_white());
    lv_obj_add_event_cb(key, on_play_clicked, LV_EVENT_CLICKED, icon);
}

static void create_media_card(lv_obj_t *screen)
{
    lv_obj_t *card = create_card(screen, SCREEN_MARGIN, SCREEN_MEDIA);

    lv_obj_t *badge = create_box(card, 26, 26, 8, THEME_COLOR_ACCENT);
    lv_obj_set_pos(badge, BOTTOM_CARD_PADDING, 7);
    create_icon(badge, &icon_note, lv_color_white());

    const int32_t text_x = BOTTOM_CARD_PADDING + 26 + 8;
    const int32_t text_width = BOTTOM_CARD_WIDTH - BOTTOM_CARD_PADDING - text_x;
    lv_obj_set_pos(create_short_text(card, "Midnight Drive", THEME_COLOR_TEXT, text_width), text_x, 2);
    lv_obj_set_pos(create_short_text(card, "Lena Hart", THEME_COLOR_TEXT_DIM, text_width), text_x, 16);

    lv_obj_t *track = create_box(card, SONG_PROGRESS_WIDTH, 4, 2, THEME_COLOR_TRACK);
    lv_obj_set_pos(track, BOTTOM_CARD_PADDING, 53);
    create_box(track, SONG_PROGRESS_WIDTH * 38 / 100, 4, 2, THEME_COLOR_ACCENT);
    lv_obj_set_pos(create_text(card, "1:24 / 3:40", THEME_COLOR_TEXT_DIM), BOTTOM_CARD_PADDING, 58);

    create_play_key(card);
}

static void create_notification(lv_obj_t *card, int32_t y, lv_color_t color, const char *app, const char *message)
{
    lv_obj_t *dot = create_box(card, 6, 6, LV_RADIUS_CIRCLE, color);
    lv_obj_set_pos(dot, BOTTOM_CARD_PADDING, y + 9);

    lv_obj_t *name = create_text(card, app, THEME_COLOR_TEXT);
    lv_obj_set_pos(name, BOTTOM_CARD_PADDING + 11, y);
    lv_obj_update_layout(name);   // Cần bề rộng của tên để biết còn bao nhiêu chỗ cho nội dung

    const int32_t message_x = BOTTOM_CARD_PADDING + 11 + lv_obj_get_width(name) + 5;
    const int32_t message_width = BOTTOM_CARD_WIDTH - BOTTOM_CARD_PADDING - message_x;
    lv_obj_set_pos(create_short_text(card, message, THEME_COLOR_TEXT_DIM, message_width), message_x, y);
}

static void create_notification_card(lv_obj_t *screen)
{
    lv_obj_t *card = create_card(screen, SCREEN_MARGIN + BOTTOM_CARD_WIDTH + BOTTOM_CARD_GAP, SCREEN_NOTIFICATIONS);

    lv_obj_t *badge = create_box(card, 24, 24, 8, THEME_COLOR_ACCENT_SOFT);
    lv_obj_set_pos(badge, BOTTOM_CARD_PADDING, 8);
    create_icon(badge, &icon_bell, THEME_COLOR_ACCENT);

    lv_obj_set_pos(create_text(card, "3 mới", THEME_COLOR_TEXT), BOTTOM_CARD_PADDING + 24 + 6, 8);
    lv_obj_align(create_text(card, "2 phút", THEME_COLOR_TEXT_DIM), LV_ALIGN_TOP_RIGHT, -BOTTOM_CARD_PADDING, 8);

    create_notification(card, 35, lv_color_hex(0x5B47A8), "Minh", "Tối nay 8h họp nhé");
    create_notification(card, 58, lv_color_hex(0x2463A6), "Mail", "Hóa đơn tháng 12");
}

// Tạm thời để xem đủ các trạng thái, bỏ khi có thời tiết thật
static void on_weather_clicked(lv_event_t *e)
{
    s_weather_index = (s_weather_index + 1) % (sizeof(s_weathers) / sizeof(s_weathers[0]));
    weather_card_set(lv_event_get_target_obj(e), &s_weathers[s_weather_index]);
}

lv_obj_t *screen_home_create(void)
{
    lv_obj_t *screen = screen_create_base();

    lv_obj_t *weather = weather_card_create(screen);
    lv_obj_set_pos(weather, SCREEN_MARGIN, WEATHER_CARD_Y);
    weather_card_set(weather, &s_weathers[s_weather_index]);
    lv_obj_add_event_cb(weather, on_weather_clicked, LV_EVENT_CLICKED, NULL);

    create_media_card(screen);
    create_notification_card(screen);
    return screen;
}
