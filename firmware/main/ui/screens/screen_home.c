#include "ui/screens/screen_list.h"

#include <stdbool.h>
#include <stdint.h>

#include "core/media.h"
#include "core/notifications.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/notification_age.h"
#include "ui/remote.h"
#include "ui/screens.h"
#include "ui/song_time.h"
#include "ui/theme.h"
#include "ui/weather_card.h"
#include "ui/widgets.h"

#define SCREEN_MARGIN        8    /**< Khoảng cách từ mép màn hình tới các thẻ, pixel */
#define WEATHER_CARD_Y       24   /**< Mép trên của khối thời tiết, pixel */
#define BOTTOM_CARD_Y        130  /**< Mép trên của thẻ nhạc và thẻ thông báo, pixel */
#define BOTTOM_CARD_WIDTH    148  /**< Chiều ngang mỗi thẻ, pixel */
#define BOTTOM_CARD_HEIGHT   86   /**< Chiều cao mỗi thẻ, pixel */
#define BOTTOM_CARD_GAP      8    /**< Khoảng cách giữa hai thẻ, pixel */
#define BOTTOM_CARD_PADDING  10   /**< Khoảng cách từ mép thẻ tới nội dung bên trong, pixel */
#define TEXT_LINE_HEIGHT     19   /**< Chiều cao một dòng chữ manrope_12_bold, pixel */
#define SONG_PROGRESS_WIDTH  76   /**< Chiều dài thanh tiến độ bài hát, pixel */
#define SONG_PROGRESS_Y      52   /**< Mép trên của thanh tiến độ bài hát, pixel */
#define SONG_TIME_Y          58   /**< Mép trên của dòng thời gian, pixel */
#define S_PER_HOUR           3600
#define NOTIFICATION_ROWS    2    /**< Số thông báo hiện trên thẻ */
#define NOTIFICATION_Y       35   /**< Mép trên của thông báo đầu tiên trong thẻ, pixel */
#define NOTIFICATION_PITCH   23   /**< Khoảng cách giữa hai thông báo, pixel */
#define NOTIFICATION_NAME_MAX_WIDTH  70   /**< Tên dài hơn thì bị cắt để còn chỗ cho nội dung, pixel */
#define REFRESH_MS           100  /**< Chu kỳ xem bài đang phát và thông báo có đổi không */

// Dữ liệu giả tới khi app gửi thời tiết thật
static const weather_t s_weathers[] = {
    {WEATHER_SUNNY, 32, 33, 26},
    {WEATHER_CLOUDY, 29, 31, 25},
    {WEATHER_RAIN, 26, 29, 24},
    {WEATHER_STORM, 25, 28, 24},
    {WEATHER_NIGHT, 27, 32, 25},
};

static size_t s_weather_index;
static lv_obj_t *s_song_title;
static lv_obj_t *s_song_artist;
static lv_obj_t *s_song_track;      // Nền thanh tiến độ, ẩn khi không biết độ dài bài
static lv_obj_t *s_song_progress;
static lv_obj_t *s_song_time;
static lv_obj_t *s_play_key;
static lv_obj_t *s_play_icon;
static uint32_t s_shown_media;      // Số đếm của bài đang hiện
static uint32_t s_shown_position;   // Vị trí đang hiện, giây
static lv_obj_t *s_notifications;   // Nội dung thẻ thông báo
static uint32_t s_shown_notifications;   // Số đếm của danh sách thông báo đang hiện
static uint32_t s_shown_minute;

// Chữ dài hơn width thì cắt bớt và thêm dấu ba chấm
static lv_obj_t *create_short_text(lv_obj_t *parent, const char *text, lv_color_t color, int32_t width)
{
    lv_obj_t *label = text_create(parent, text, color);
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
    media_t media;
    media_get(&media);
    remote_control_media(media.state == MEDIA_PLAYING ? MEDIA_COMMAND_PAUSE : MEDIA_COMMAND_PLAY, 0);
}

static void create_play_key(lv_obj_t *card)
{
    s_play_key = key_create(card, true, 40, 40);
    lv_obj_set_pos(s_play_key, BOTTOM_CARD_WIDTH - 48, BOTTOM_CARD_HEIGHT - 47);
    lv_obj_add_event_cb(s_play_key, on_play_clicked, LV_EVENT_CLICKED, NULL);

    s_play_icon = icon_create(s_play_key, &icon_play, lv_color_white());
    lv_obj_center(s_play_icon);
}

static void create_media_card(lv_obj_t *screen)
{
    lv_obj_t *card = create_card(screen, SCREEN_MARGIN, SCREEN_MEDIA);

    lv_obj_t *badge = box_create(card, 26, 26, 8, THEME_COLOR_ACCENT);
    lv_obj_set_pos(badge, BOTTOM_CARD_PADDING, 7);
    lv_obj_center(icon_create(badge, &icon_note, lv_color_white()));

    const int32_t text_x = BOTTOM_CARD_PADDING + 26 + 8;
    const int32_t text_width = BOTTOM_CARD_WIDTH - BOTTOM_CARD_PADDING - text_x;
    s_song_title = create_short_text(card, "", THEME_COLOR_TEXT, text_width);
    lv_obj_set_pos(s_song_title, text_x, 2);
    s_song_artist = create_short_text(card, "", THEME_COLOR_TEXT_DIM, text_width);
    lv_obj_set_pos(s_song_artist, text_x, 16);

    s_song_track = box_create(card, SONG_PROGRESS_WIDTH, 4, 2, THEME_COLOR_TRACK);
    lv_obj_set_pos(s_song_track, BOTTOM_CARD_PADDING, SONG_PROGRESS_Y);
    s_song_progress = box_create(s_song_track, 0, 4, 2, THEME_COLOR_ACCENT);
    s_song_time = text_create(card, "", THEME_COLOR_TEXT_DIM);
    lv_obj_set_pos(s_song_time, BOTTOM_CARD_PADDING, SONG_TIME_Y);

    create_play_key(card);
}

static void show_no_media(void)
{
    lv_label_set_text(s_song_title, "Không có bài");
    lv_label_set_text(s_song_artist, "Mở nhạc trên PC");
    lv_label_set_text(s_song_time, "");
    lv_obj_add_flag(s_song_track, LV_OBJ_FLAG_HIDDEN);
    lv_image_set_src(s_play_icon, &icon_play);
}

static void show_position(const media_t *media)
{
    s_shown_position = media->position_s;
    const bool has_duration = media->duration_s > 0;
    lv_obj_set_flag(s_song_track, LV_OBJ_FLAG_HIDDEN, !has_duration);
    if (!has_duration) {
        lv_label_set_text(s_song_time, media->state == MEDIA_PLAYING ? "Đang phát" : "Tạm dừng");
        return;
    }

    const uint64_t filled = (uint64_t)SONG_PROGRESS_WIDTH * media->position_s / media->duration_s;
    lv_obj_set_width(s_song_progress, filled);

    char position[SONG_TIME_SIZE];
    char duration[SONG_TIME_SIZE];
    song_time_format(media->position_s, position);
    song_time_format(media->duration_s, duration);
    if (media->duration_s >= S_PER_HOUR) {
        lv_label_set_text(s_song_time, position);   // Không đủ chỗ cho cả hai
    } else {
        lv_label_set_text_fmt(s_song_time, "%s / %s", position, duration);
    }
}

static void show_media(void)
{
    s_shown_media = media_get_revision();
    media_t media;
    media_get(&media);

    key_set_enabled(s_play_key, media.state != MEDIA_NONE);
    if (media.state == MEDIA_NONE) {
        show_no_media();
        return;
    }

    const bool is_playing = media.state == MEDIA_PLAYING;
    lv_label_set_text(s_song_title, media.title[0] != '\0' ? media.title : "Không rõ tên bài");
    lv_label_set_text(s_song_artist, media.artist);
    lv_image_set_src(s_play_icon, is_playing ? &icon_pause : &icon_play);
    show_position(&media);
}

static void refresh_media(void)
{
    if (media_get_revision() != s_shown_media) {
        show_media();
        return;
    }

    media_t media;
    media_get(&media);
    if (media.state != MEDIA_NONE && media.position_s != s_shown_position) {
        show_position(&media);
    }
}

static void create_notification(int32_t y, const notification_t *notification)
{
    lv_obj_t *dot = box_create(s_notifications, 6, 6, LV_RADIUS_CIRCLE, lv_color_hex(notification->color));
    lv_obj_set_pos(dot, BOTTOM_CARD_PADDING, y + 9);

    const int32_t name_x = BOTTOM_CARD_PADDING + 11;
    const int32_t text_right = BOTTOM_CARD_WIDTH - BOTTOM_CARD_PADDING;
    const char *title = notification->title[0] != '\0' ? notification->title : notification->app;
    if (notification->body[0] == '\0') {
        lv_obj_set_pos(create_short_text(s_notifications, title, THEME_COLOR_TEXT, text_right - name_x), name_x, y);
        return;
    }

    lv_obj_t *name = text_create(s_notifications, title, THEME_COLOR_TEXT);
    lv_obj_set_pos(name, name_x, y);
    lv_obj_update_layout(name);   // Cần bề rộng của tên để biết còn bao nhiêu chỗ cho nội dung
    if (lv_obj_get_width(name) > NOTIFICATION_NAME_MAX_WIDTH) {
        lv_label_set_long_mode(name, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_size(name, NOTIFICATION_NAME_MAX_WIDTH, TEXT_LINE_HEIGHT);
        lv_obj_update_layout(name);
    }

    const int32_t body_x = name_x + lv_obj_get_width(name) + 5;
    lv_obj_t *body = create_short_text(s_notifications, notification->body, THEME_COLOR_TEXT_DIM, text_right - body_x);
    lv_obj_set_pos(body, body_x, y);
}

static void show_notification_summary(const notification_t *newest)
{
    lv_obj_t *summary = text_create(s_notifications, "", THEME_COLOR_TEXT);
    lv_obj_set_pos(summary, BOTTOM_CARD_PADDING + 24 + 6, 8);
    const size_t unread_count = notifications_count_after(notifications_get_read_time());
    if (unread_count > 0) {
        lv_label_set_text_fmt(summary, "%u mới", (unsigned)unread_count);
    } else {
        lv_label_set_text(summary, "Đã đọc");
    }

    char age[NOTIFICATION_AGE_SIZE];
    notification_age_format(newest->utc_s, age);
    lv_obj_t *time = text_create(s_notifications, age, THEME_COLOR_TEXT_DIM);
    lv_obj_align(time, LV_ALIGN_TOP_RIGHT, -BOTTOM_CARD_PADDING, 8);
}

static void show_notifications(void)
{
    static notification_t notification;   // Quá lớn để nằm trên stack
    s_shown_notifications = notifications_get_revision();
    s_shown_minute = notification_age_get_minute();
    lv_obj_clean(s_notifications);

    if (!notifications_get(0, &notification)) {
        lv_obj_set_pos(text_create(s_notifications, "Thông báo", THEME_COLOR_TEXT), BOTTOM_CARD_PADDING + 24 + 6, 8);
        lv_obj_t *hint = text_create(s_notifications, "Không có tin mới", THEME_COLOR_TEXT_DIM);
        lv_obj_set_pos(hint, BOTTOM_CARD_PADDING, NOTIFICATION_Y);
        return;
    }

    show_notification_summary(&notification);
    for (size_t i = 0; i < NOTIFICATION_ROWS && notifications_get(i, &notification); i++) {
        create_notification(NOTIFICATION_Y + (int32_t)i * NOTIFICATION_PITCH, &notification);
    }
}

static void refresh_notifications(void)
{
    const bool is_changed = notifications_get_revision() != s_shown_notifications;
    if (is_changed || notification_age_get_minute() != s_shown_minute) {
        show_notifications();
    }
}

static void create_notification_card(lv_obj_t *screen)
{
    lv_obj_t *card = create_card(screen, SCREEN_MARGIN + BOTTOM_CARD_WIDTH + BOTTOM_CARD_GAP, SCREEN_NOTIFICATIONS);

    lv_obj_t *badge = box_create(card, 24, 24, 8, THEME_COLOR_ACCENT_SOFT);
    lv_obj_set_pos(badge, BOTTOM_CARD_PADDING, 8);
    lv_obj_center(icon_create(badge, &icon_bell, THEME_COLOR_ACCENT));

    s_notifications = box_create(card, BOTTOM_CARD_WIDTH, BOTTOM_CARD_HEIGHT, 0, THEME_COLOR_SURFACE);
    lv_obj_set_style_bg_opa(s_notifications, LV_OPA_TRANSP, 0);   // Để thấy màu thẻ khi nhấn
}

static void on_refresh(lv_timer_t *timer)
{
    refresh_media();
    refresh_notifications();
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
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
    show_media();
    create_notification_card(screen);
    show_notifications();

    lv_timer_t *timer = lv_timer_create(on_refresh, REFRESH_MS, NULL);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, timer);
    return screen;
}
