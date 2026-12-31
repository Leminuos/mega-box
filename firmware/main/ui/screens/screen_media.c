#include "ui/screens/screen_list.h"

#include <stdint.h>
#include <stdlib.h>

#include "esp_heap_caps.h"

#include "core/media.h"
#include "core/media_cover.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/remote.h"
#include "ui/song_time.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define COVER_X             8     /**< Mép trái của ảnh bìa, pixel */
#define COVER_Y             26    /**< Mép trên của ảnh bìa, pixel */
#define COVER_RADIUS        14    /**< Bán kính góc ảnh bìa, pixel */
#define TEXT_X              136   /**< Mép trái của phần chữ, pixel */
#define TEXT_WIDTH          174   /**< Chiều ngang phần chữ, pixel */
#define STATE_Y             28    /**< Mép trên của dòng trạng thái, pixel */
#define TITLE_Y             47    /**< Mép trên của tên bài, pixel */
#define ARTIST_Y            70    /**< Mép trên của dòng nghệ sĩ, pixel */
#define PROGRESS_Y          118   /**< Mép trên của thanh tiến độ, pixel */
#define PROGRESS_INSET      8     /**< Chừa hai đầu thanh cho nút kéo, pixel */
#define TIME_Y              130   /**< Mép trên của dòng thời gian, pixel */
#define KEYS_CENTER_Y       200   /**< Tâm của hàng nút, pixel */
#define PLAY_KEY_WIDTH      72    /**< Chiều ngang nút phát, pixel */
#define PLAY_KEY_HEIGHT     48    /**< Chiều cao nút phát, pixel */
#define SKIP_KEY_WIDTH      52    /**< Chiều ngang nút chuyển bài, pixel */
#define SKIP_KEY_HEIGHT     44    /**< Chiều cao nút chuyển bài, pixel */
#define TOGGLE_KEY_WIDTH    40    /**< Chiều ngang nút trộn bài và nút lặp, pixel */
#define KEY_GAP             8     /**< Khoảng cách giữa hai nút, pixel */
#define EMPTY_LINE_OFFSET   10    /**< Khoảng cách từ giữa màn tới mỗi dòng chữ khi không có bài, pixel */
#define REFRESH_MS          100   /**< Chu kỳ xem bài đang phát có đổi không */

static lv_obj_t *s_player;   // Chứa mọi thứ chỉ hiện khi có bài
static lv_obj_t *s_empty;    // Chứa chữ hiện khi không có bài
static lv_obj_t *s_state;
static lv_obj_t *s_title;
static lv_obj_t *s_artist;
static lv_obj_t *s_progress;   // Chứa thanh tiến độ và thời gian, ẩn khi không biết độ dài bài
static lv_obj_t *s_slider;
static lv_obj_t *s_position;
static lv_obj_t *s_duration;
static lv_obj_t *s_play_icon;
static lv_obj_t *s_previous_key;
static lv_obj_t *s_next_key;
static lv_obj_t *s_shuffle_key;
static lv_obj_t *s_shuffle_icon;
static lv_obj_t *s_repeat_key;
static lv_obj_t *s_repeat_icon;
static lv_obj_t *s_cover;
static uint8_t *s_cover_pixels;   // Trong PSRAM, NULL khi không đủ bộ nhớ
static lv_image_dsc_t s_cover_image;
static uint32_t s_shown_cover;    // Mã ảnh bìa đang hiện, 0 là đang hiện hình đĩa mặc định
static uint32_t s_shown_revision;

static void on_play_clicked(lv_event_t *e)
{
    media_t media;
    media_get(&media);
    remote_control_media(media.state == MEDIA_PLAYING ? MEDIA_COMMAND_PAUSE : MEDIA_COMMAND_PLAY, 0);
}

static void on_skip_clicked(lv_event_t *e)
{
    remote_control_media((media_command_t)(uintptr_t)lv_event_get_user_data(e), 0);
}

static void on_shuffle_clicked(lv_event_t *e)
{
    media_t media;
    media_get(&media);
    remote_control_media(MEDIA_COMMAND_SHUFFLE, !media.is_shuffled);
}

static void on_repeat_clicked(lv_event_t *e)
{
    media_t media;
    media_get(&media);
    remote_control_media(MEDIA_COMMAND_REPEAT, (media.repeat + 1) % MEDIA_REPEAT_COUNT);
}

static void show_time(lv_obj_t *label, uint32_t seconds)
{
    char text[SONG_TIME_SIZE];
    song_time_format(seconds, text);
    if (lv_strcmp(lv_label_get_text(label), text) != 0) {
        lv_label_set_text(label, text);
    }
}

static void on_slider_dragged(lv_event_t *e)
{
    show_time(s_position, lv_slider_get_value(s_slider));
}

static void on_slider_released(lv_event_t *e)
{
    const uint32_t position_s = lv_slider_get_value(s_slider);
    media_set_position(position_s);   // Để thanh không giật về chỗ cũ trong lúc chờ app
    remote_control_media(MEDIA_COMMAND_SEEK, position_s);
}

static void on_cover_deleted(lv_event_t *e)
{
    free(lv_event_get_user_data(e));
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
    lv_obj_t *cover = box_create(parent, MEDIA_COVER_SIZE, MEDIA_COVER_SIZE, COVER_RADIUS, THEME_COLOR_ACCENT);
    lv_obj_set_pos(cover, COVER_X, COVER_Y);
    lv_obj_center(box_create(cover, 80, 80, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT_DARK));
    lv_obj_center(box_create(cover, 28, 28, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT_SOFT));
    lv_obj_center(box_create(cover, 6, 6, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT));
}

static void create_cover(lv_obj_t *parent)
{
    create_default_cover(parent);

    s_shown_cover = 0;
    s_cover_pixels = heap_caps_malloc(MEDIA_COVER_BYTES, MALLOC_CAP_SPIRAM);
    s_cover_image = (lv_image_dsc_t){
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_RGB565,
            .w = MEDIA_COVER_SIZE,
            .h = MEDIA_COVER_SIZE,
            .stride = MEDIA_COVER_SIZE * sizeof(uint16_t),
        },
        .data_size = MEDIA_COVER_BYTES,
        .data = s_cover_pixels,
    };

    s_cover = lv_image_create(parent);
    lv_obj_set_pos(s_cover, COVER_X, COVER_Y);
    lv_obj_set_size(s_cover, MEDIA_COVER_SIZE, MEDIA_COVER_SIZE);
    lv_obj_set_style_radius(s_cover, COVER_RADIUS, 0);
    lv_obj_add_flag(s_cover, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(s_cover, on_cover_deleted, LV_EVENT_DELETE, s_cover_pixels);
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

static void create_progress(lv_obj_t *parent)
{
    s_progress = create_layer(parent);

    s_slider = slider_create(s_progress, TEXT_WIDTH - 2 * PROGRESS_INSET, 0, 1);
    lv_obj_set_pos(s_slider, TEXT_X + PROGRESS_INSET, PROGRESS_Y);
    lv_obj_set_style_bg_opa(s_slider, LV_OPA_TRANSP, LV_PART_KNOB | LV_STATE_DISABLED);
    lv_obj_set_style_border_opa(s_slider, LV_OPA_TRANSP, LV_PART_KNOB | LV_STATE_DISABLED);
    lv_obj_set_style_shadow_opa(s_slider, LV_OPA_TRANSP, LV_PART_KNOB | LV_STATE_DISABLED);
    lv_obj_add_event_cb(s_slider, on_slider_dragged, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(s_slider, on_slider_released, LV_EVENT_RELEASED, NULL);

    const int32_t right = TEXT_X + TEXT_WIDTH - lv_display_get_horizontal_resolution(NULL);
    s_position = text_create(s_progress, "", THEME_COLOR_TEXT_DIM);
    lv_obj_set_pos(s_position, TEXT_X, TIME_Y);
    s_duration = text_create(s_progress, "", THEME_COLOR_TEXT_DIM);
    lv_obj_align(s_duration, LV_ALIGN_TOP_RIGHT, right, TIME_Y);
}

static lv_obj_t *create_side_key(lv_obj_t *parent, int32_t x, int32_t width, lv_event_cb_t on_clicked, void *user_data)
{
    lv_obj_t *key = key_create(parent, false, width, SKIP_KEY_HEIGHT);
    lv_obj_align(key, LV_ALIGN_TOP_MID, x, KEYS_CENTER_Y - SKIP_KEY_HEIGHT / 2);
    lv_obj_add_event_cb(key, on_clicked, LV_EVENT_CLICKED, user_data);
    return key;
}

static lv_obj_t *create_skip_key(lv_obj_t *parent, int32_t x, const lv_image_dsc_t *icon, media_command_t command)
{
    lv_obj_t *key = create_side_key(parent, x, SKIP_KEY_WIDTH, on_skip_clicked, (void *)(uintptr_t)command);
    lv_obj_center(icon_create(key, icon, THEME_COLOR_TEXT));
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

    const int32_t toggle_x = skip_x + SKIP_KEY_WIDTH / 2 + KEY_GAP + TOGGLE_KEY_WIDTH / 2;
    s_shuffle_key = create_side_key(parent, -toggle_x, TOGGLE_KEY_WIDTH, on_shuffle_clicked, NULL);
    s_shuffle_icon = icon_create(s_shuffle_key, &icon_shuffle, THEME_COLOR_TEXT_DIM);
    lv_obj_center(s_shuffle_icon);
    s_repeat_key = create_side_key(parent, toggle_x, TOGGLE_KEY_WIDTH, on_repeat_clicked, NULL);
    s_repeat_icon = icon_create(s_repeat_key, &icon_repeat, THEME_COLOR_TEXT_DIM);
    lv_obj_center(s_repeat_icon);
}

static void create_player(lv_obj_t *screen)
{
    s_player = create_layer(screen);
    create_cover(s_player);

    s_state = create_line(s_player, STATE_Y, &manrope_12_bold, THEME_COLOR_ACCENT);
    lv_obj_set_style_text_letter_space(s_state, 1, 0);
    s_title = create_line(s_player, TITLE_Y, &manrope_16_extrabold, THEME_COLOR_TEXT);
    s_artist = create_line(s_player, ARTIST_Y, &manrope_12_bold, THEME_COLOR_TEXT_DIM);

    create_progress(s_player);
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

static void show_cover(uint32_t cover_id)
{
    if (cover_id == s_shown_cover) return;

    const bool has_cover = s_cover_pixels != NULL && media_cover_read(cover_id, s_cover_pixels);
    s_shown_cover = has_cover ? cover_id : 0;
    lv_obj_set_flag(s_cover, LV_OBJ_FLAG_HIDDEN, !has_cover);
    if (has_cover) {
        lv_image_set_src(s_cover, &s_cover_image);
        lv_obj_invalidate(s_cover);
    }
}

static void show_position(const media_t *media)
{
    if (media->duration_s == 0 || lv_slider_is_dragged(s_slider)) return;

    lv_slider_set_range(s_slider, 0, media->duration_s);
    lv_slider_set_value(s_slider, media->position_s, LV_ANIM_OFF);
    show_time(s_position, media->position_s);
    show_time(s_duration, media->duration_s);
}

static void show_toggle(lv_obj_t *key, lv_obj_t *icon, bool is_on, bool is_enabled)
{
    lv_obj_set_style_bg_color(key, is_on ? THEME_COLOR_ACCENT_SOFT : THEME_COLOR_SURFACE, 0);
    lv_obj_set_style_image_recolor(icon, is_on ? THEME_COLOR_ACCENT : THEME_COLOR_TEXT_DIM, 0);
    key_set_enabled(key, is_enabled);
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

    show_toggle(s_shuffle_key, s_shuffle_icon, media.is_shuffled, media.can_shuffle);
    show_toggle(s_repeat_key, s_repeat_icon, media.repeat != MEDIA_REPEAT_OFF, media.can_repeat);
    lv_image_set_src(s_repeat_icon, media.repeat == MEDIA_REPEAT_SONG ? &icon_repeat_song : &icon_repeat);

    lv_obj_set_flag(s_progress, LV_OBJ_FLAG_HIDDEN, media.duration_s == 0);
    lv_obj_set_state(s_slider, LV_STATE_DISABLED, !media.can_seek);
    show_position(&media);
    show_cover(media.cover_id);
}

static void on_refresh(lv_timer_t *timer)
{
    if (media_get_revision() != s_shown_revision) {
        show_media();
        return;
    }

    media_t media;
    media_get(&media);
    if (media.state != MEDIA_NONE) {
        show_position(&media);
        show_cover(media.cover_id);   // Ảnh bìa thường tới sau tên bài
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
