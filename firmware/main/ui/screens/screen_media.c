#include "ui/screens/screen_list.h"

#include <stdint.h>

#include "core/media.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/remote.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define COVER_X             8     /**< Mép trái của ảnh bìa, pixel */
#define COVER_Y             26    /**< Mép trên của ảnh bìa, pixel */
#define COVER_SIZE          116   /**< Cạnh ảnh bìa, pixel */
#define COVER_RADIUS        14    /**< Bán kính góc ảnh bìa, pixel */
#define TEXT_X              136   /**< Mép trái của phần chữ, pixel */
#define TEXT_WIDTH          174   /**< Chiều ngang phần chữ, pixel */
#define STATE_Y             28    /**< Mép trên của dòng trạng thái, pixel */
#define TITLE_Y             47    /**< Mép trên của tên bài, pixel */
#define ARTIST_Y            70    /**< Mép trên của dòng nghệ sĩ, pixel */
#define KEYS_CENTER_Y       200   /**< Tâm của hàng nút, pixel */
#define PLAY_KEY_WIDTH      72    /**< Chiều ngang nút phát, pixel */
#define PLAY_KEY_HEIGHT     48    /**< Chiều cao nút phát, pixel */
#define SKIP_KEY_WIDTH      52    /**< Chiều ngang nút chuyển bài, pixel */
#define SKIP_KEY_HEIGHT     44    /**< Chiều cao nút chuyển bài, pixel */
#define KEY_GAP             8     /**< Khoảng cách giữa hai nút, pixel */
#define EMPTY_LINE_OFFSET   10    /**< Khoảng cách từ giữa màn tới mỗi dòng chữ khi không có bài, pixel */
#define REFRESH_MS          100   /**< Chu kỳ xem bài đang phát có đổi không */

static lv_obj_t *s_player;   // Chứa mọi thứ chỉ hiện khi có bài
static lv_obj_t *s_empty;    // Chứa chữ hiện khi không có bài
static lv_obj_t *s_state;
static lv_obj_t *s_title;
static lv_obj_t *s_artist;
static lv_obj_t *s_play_icon;
static lv_obj_t *s_previous_key;
static lv_obj_t *s_next_key;
static uint32_t s_shown_revision;

static void on_play_clicked(lv_event_t *e)
{
    media_t media;
    media_get(&media);
    remote_control_media(media.state == MEDIA_PLAYING ? MEDIA_COMMAND_PAUSE : MEDIA_COMMAND_PLAY);
}

static void on_skip_clicked(lv_event_t *e)
{
    remote_control_media((media_command_t)(uintptr_t)lv_event_get_user_data(e));
}

static lv_obj_t *create_layer(lv_obj_t *screen)
{
    lv_obj_t *layer = lv_obj_create(screen);
    lv_obj_remove_style_all(layer);
    lv_obj_remove_flag(layer, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(layer, LV_PCT(100), LV_PCT(100));
    return layer;
}

static void create_default_cover(lv_obj_t *parent)
{
    lv_obj_t *cover = box_create(parent, COVER_SIZE, COVER_SIZE, COVER_RADIUS, THEME_COLOR_ACCENT);
    lv_obj_set_pos(cover, COVER_X, COVER_Y);
    lv_obj_center(box_create(cover, 80, 80, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT_DARK));
    lv_obj_center(box_create(cover, 28, 28, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT_SOFT));
    lv_obj_center(box_create(cover, 6, 6, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT));
}

static lv_obj_t *create_line(lv_obj_t *parent, int32_t y, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = text_create(parent, "", color);
    lv_obj_set_style_text_font(label, font, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_pos(label, TEXT_X, y);
    lv_obj_set_size(label, TEXT_WIDTH, font->line_height);
    return label;
}

static lv_obj_t *create_skip_key(lv_obj_t *parent, int32_t x, const lv_image_dsc_t *icon, media_command_t command)
{
    lv_obj_t *key = key_create(parent, false, SKIP_KEY_WIDTH, SKIP_KEY_HEIGHT);
    lv_obj_align(key, LV_ALIGN_TOP_MID, x, KEYS_CENTER_Y - SKIP_KEY_HEIGHT / 2);
    lv_obj_center(icon_create(key, icon, THEME_COLOR_TEXT));
    lv_obj_add_event_cb(key, on_skip_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)command);
    return key;
}

static void create_keys(lv_obj_t *parent)
{
    lv_obj_t *play_key = key_create(parent, true, PLAY_KEY_WIDTH, PLAY_KEY_HEIGHT);
    lv_obj_align(play_key, LV_ALIGN_TOP_MID, 0, KEYS_CENTER_Y - PLAY_KEY_HEIGHT / 2);
    lv_obj_add_event_cb(play_key, on_play_clicked, LV_EVENT_CLICKED, NULL);
    s_play_icon = icon_create(play_key, &icon_play_large, lv_color_white());
    lv_obj_center(s_play_icon);

    const int32_t skip_x = PLAY_KEY_WIDTH / 2 + KEY_GAP + SKIP_KEY_WIDTH / 2;
    s_previous_key = create_skip_key(parent, -skip_x, &icon_previous, MEDIA_COMMAND_PREVIOUS);
    s_next_key = create_skip_key(parent, skip_x, &icon_next, MEDIA_COMMAND_NEXT);
}

static void create_player(lv_obj_t *screen)
{
    s_player = create_layer(screen);
    create_default_cover(s_player);

    s_state = create_line(s_player, STATE_Y, &manrope_12_bold, THEME_COLOR_ACCENT);
    lv_obj_set_style_text_letter_space(s_state, 1, 0);
    s_title = create_line(s_player, TITLE_Y, &manrope_16_extrabold, THEME_COLOR_TEXT);
    s_artist = create_line(s_player, ARTIST_Y, &manrope_12_bold, THEME_COLOR_TEXT_DIM);

    create_keys(s_player);
}

static void create_empty(lv_obj_t *screen)
{
    s_empty = create_layer(screen);
    lv_obj_t *title = text_create(s_empty, "Không có bài đang phát", THEME_COLOR_TEXT);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -EMPTY_LINE_OFFSET);

    lv_obj_t *hint = text_create(s_empty, "Mở nhạc hoặc video trên PC để điều khiển", THEME_COLOR_TEXT_DIM);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, EMPTY_LINE_OFFSET);
}

static void show_media(void)
{
    s_shown_revision = media_get_revision();
    media_t media;
    media_get(&media);

    const bool has_media = media.state != MEDIA_NONE;
    lv_obj_set_flag(s_player, LV_OBJ_FLAG_HIDDEN, !has_media);
    lv_obj_set_flag(s_empty, LV_OBJ_FLAG_HIDDEN, has_media);
    if (!has_media) return;

    const bool is_playing = media.state == MEDIA_PLAYING;
    lv_label_set_text(s_state, is_playing ? "ĐANG PHÁT" : "TẠM DỪNG");
    lv_label_set_text(s_title, media.title[0] != '\0' ? media.title : "Không rõ tên bài");
    const bool has_both = media.artist[0] != '\0' && media.album[0] != '\0';
    lv_label_set_text_fmt(s_artist, "%s%s%s", media.artist, has_both ? " · " : "", media.album);
    lv_image_set_src(s_play_icon, is_playing ? &icon_pause_large : &icon_play_large);
    key_set_enabled(s_previous_key, media.can_previous);
    key_set_enabled(s_next_key, media.can_next);
}

static void on_refresh(lv_timer_t *timer)
{
    if (media_get_revision() != s_shown_revision) {
        show_media();
    }
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_media_create(void)
{
    lv_obj_t *screen = screen_create_base();
    create_player(screen);
    create_empty(screen);
    show_media();

    lv_timer_t *timer = lv_timer_create(on_refresh, REFRESH_MS, NULL);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, timer);
    return screen;
}
