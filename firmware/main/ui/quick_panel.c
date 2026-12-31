#include "ui/quick_panel.h"

#include <stdint.h>

#include "lvgl.h"

#include "boards/board.h"
#include "core/pc_volume.h"
#include "core/settings.h"
#include "core/sound.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/remote.h"
#include "ui/screens.h"
#include "ui/status_bar.h"
#include "ui/swipe_hint.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define PANEL_WIDTH         320   /**< Chiều ngang bảng, pixel */
#define PANEL_HEIGHT        220   /**< Chiều cao bảng, bằng phần dưới thanh trạng thái, pixel */
#define LIP_HEIGHT          20    /**< Chiều cao mép dưới của bảng, chứa vạch để kéo, pixel */
#define SLIDE_MS            200   /**< Thời gian kéo ra hoặc cuộn lại */

#define SWIPE_MIN           15    /**< Kéo ít nhất chừng này mới tính là vuốt, pixel */
#define SWIPE_CANCEL        20    /**< Kéo ngược lại chừng này thì hủy cú vuốt, pixel */

#define AUTO_CLOSE_MS       5000  /**< Không chạm trong thời gian này thì bảng tự đóng */
#define REFRESH_MS          100   /**< Chu kỳ cập nhật âm lượng PC và kiểm tra tự đóng khi bảng đang mở */
#define PC_VOLUME_SEND_MS   100   /**< Khoảng cách ít nhất giữa hai lần gửi khi đang kéo */
#define PC_VOLUME_HOLD_MS   400   /**< Chờ PC đổi xong rồi mới hiện lại giá trị PC báo, để thanh không giật */

#define CONTENT_Y           6     /**< Mép trên của thanh trượt và ô, tính từ đỉnh bảng, pixel */
#define CONTENT_HEIGHT      144   /**< Chiều cao thanh trượt đứng và cả khối ô, pixel */
#define MARGIN              8     /**< Khoảng cách tới mép bảng và giữa các thành phần, pixel */
#define LEVEL_WIDTH         64    /**< Chiều ngang một thanh trượt, pixel */
#define TILE_X              152   /**< Mép trái của khối ô, pixel */
#define TILE_WIDTH          76    /**< Chiều ngang một ô, pixel */
#define TILE_HEIGHT         ((CONTENT_HEIGHT - MARGIN) / 2)   /**< Chiều cao một ô, pixel */

#define PC_VOLUME_Y         (CONTENT_Y + CONTENT_HEIGHT + MARGIN)   /**< Mép trên của thanh âm lượng PC, pixel */
#define PC_VOLUME_HEIGHT    36    /**< Chiều cao thanh âm lượng PC, pixel */
#define PC_VOLUME_PADDING   10    /**< Khoảng cách từ hai đầu thanh âm lượng PC tới chữ, pixel */
#define NAME_LINE_SPACE     (-4)  /**< Kéo hai dòng tên ô lại gần để không chạm biểu tượng, pixel */

#define PERCENT_COVERED     91    /**< Từ mức này phần tô che gần hết số phần trăm */
#define ICON_COVERED        34    /**< Từ mức này phần tô che hết biểu tượng và tên */

/**
 * @brief Một thanh trượt đứng
 */
typedef struct {
    lv_obj_t *slider;    /**< Thanh trượt 0 đến 100 */
    lv_obj_t *percent;   /**< Số phần trăm ở trên */
    lv_obj_t *icon;      /**< Biểu tượng ở dưới */
    lv_obj_t *name;      /**< Tên ở dưới */
} level_t;

/**
 * @brief Một ô bấm
 */
typedef struct {
    lv_obj_t *key;     /**< Nút chứa cả ô */
    lv_obj_t *badge;   /**< Ô nhỏ chứa biểu tượng */
    lv_obj_t *icon;    /**< Biểu tượng */
    lv_obj_t *name;    /**< Tên */
} tile_t;

static lv_obj_t *s_panel;
static level_t s_brightness;
static level_t s_volume;
static lv_obj_t *s_pc_volume;
static lv_obj_t *s_pc_volume_text;
static uint32_t s_pc_volume_tick;   // Lần gửi âm lượng PC gần nhất
static tile_t s_silent;
static tile_t s_muted;
static tile_t s_auto_dim;

static bool s_is_open;
static bool s_is_changed;   // Có cài đặt đổi từ lúc mở bảng
static lv_timer_t *s_refresh_timer;

static lv_indev_t *s_touch;
static lv_timer_t *s_drag_timer;
static lv_point_t s_drag_start;
static int32_t s_drag_farthest;
static bool s_is_dragging;

static void show_level(const level_t *level, int32_t value)
{
    const lv_color_t bottom_color = value >= ICON_COVERED ? lv_color_white() : THEME_COLOR_TEXT_DIM;

    lv_label_set_text_fmt(level->percent, "%d%%", (int)value);
    lv_obj_set_style_text_color(level->percent, value >= PERCENT_COVERED ? lv_color_white() : THEME_COLOR_TEXT, 0);
    lv_obj_set_style_image_recolor(level->icon, bottom_color, 0);
    lv_obj_set_style_text_color(level->name, bottom_color, 0);
}

static void set_level(const level_t *level, int32_t value)
{
    lv_slider_set_value(level->slider, value, LV_ANIM_OFF);
    show_level(level, value);
}

static void set_tile(const tile_t *tile, bool on)
{
    key_set_primary(tile->key, on);
    lv_obj_set_style_bg_color(tile->badge, on ? lv_color_white() : THEME_COLOR_PRESSED, 0);
    lv_obj_set_style_bg_opa(tile->badge, on ? LV_OPA_20 : LV_OPA_COVER, 0);
    lv_obj_set_style_image_recolor(tile->icon, on ? lv_color_white() : THEME_COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_color(tile->name, on ? lv_color_white() : THEME_COLOR_TEXT, 0);
}

static void show_settings(void)
{
    const settings_t *settings = settings_get();

    set_level(&s_brightness, settings->brightness);
    set_level(&s_volume, settings->speaker_volume);
    set_tile(&s_silent, settings->silent);
    set_tile(&s_muted, settings->muted);
    set_tile(&s_auto_dim, settings->auto_dim);
}

static void show_pc_volume(void)
{
    const pc_volume_t volume = pc_volume_get();
    if (lv_obj_has_state(s_pc_volume, LV_STATE_DISABLED) == volume.is_known) {
        lv_obj_set_state(s_pc_volume, LV_STATE_DISABLED, !volume.is_known);
        lv_obj_remove_state(s_pc_volume, LV_STATE_PRESSED);   // Bị khóa khi đang kéo thì không nhận được lúc thả
    }

    const int32_t percent = volume.is_known ? volume.percent : 0;
    if (lv_slider_get_value(s_pc_volume) != percent) {
        lv_slider_set_value(s_pc_volume, percent, LV_ANIM_OFF);
    }

    char text[16];
    if (!volume.is_known) {
        lv_strcpy(text, "--");
    } else if (volume.is_muted) {
        lv_strcpy(text, "Tắt tiếng");
    } else {
        lv_snprintf(text, sizeof(text), "%d%%", (int)percent);
    }
    if (lv_strcmp(lv_label_get_text(s_pc_volume_text), text) != 0) {
        lv_label_set_text(s_pc_volume_text, text);
    }
}

static void change_settings(const settings_t *settings)
{
    s_is_changed = true;
    settings_save(settings);
    show_settings();
}

// Bảng mở như kéo rèm: nội dung đứng yên, chỉ mép dưới chạy. Vẽ lại cả bảng mất hơn 100 ms nên
// mỗi khung chỉ vẽ dải mà mép dưới vừa đi qua.
static void set_revealed_height(void *panel, int32_t height)
{
    lv_obj_update_layout(panel);   // Thay đổi khác đang chờ, ví dụ tên trên thanh trạng thái, vẫn phải được vẽ
    const int32_t old_height = lv_obj_get_height(panel);

    lv_display_enable_invalidation(NULL, false);
    lv_obj_set_height(panel, height);
    lv_obj_update_layout(panel);
    lv_display_enable_invalidation(NULL, true);

    const lv_area_t changed = {
        .x1 = 0,
        .y1 = STATUS_BAR_HEIGHT + LV_MAX(LV_MIN(old_height, height) - LIP_HEIGHT, 0),
        .x2 = PANEL_WIDTH - 1,
        .y2 = STATUS_BAR_HEIGHT + LV_MAX(old_height, height) - 1,
    };
    lv_obj_invalidate_area(lv_layer_top(), &changed);
}

static void on_slide_done(lv_anim_t *anim)
{
    if (!s_is_open) {
        lv_obj_add_flag(s_panel, LV_OBJ_FLAG_HIDDEN);
    }
}

static void slide_panel(int32_t target_height)
{
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, s_panel);
    lv_anim_set_exec_cb(&anim, set_revealed_height);
    lv_anim_set_values(&anim, lv_obj_get_height(s_panel), target_height);
    lv_anim_set_duration(&anim, SLIDE_MS);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_out);
    lv_anim_set_completed_cb(&anim, on_slide_done);
    lv_anim_start(&anim);
}

static void panel_open(void)
{
    s_is_open = true;
    status_bar_set_title("Bảng nhanh");
    slide_panel(PANEL_HEIGHT);
    lv_timer_resume(s_refresh_timer);
}

static void panel_close(void)
{
    if (s_is_open) {   // Kéo dở rồi hủy thì chưa tính là đã mở
        swipe_hint_panel_used();
    }
    s_is_open = false;
    lv_timer_pause(s_refresh_timer);
    slide_panel(0);

    if (s_is_changed && screens_get_mode(screens_get_current()) == SCREEN_SETTINGS) {
        screens_show(screens_get_current(), 0);   // Màn cài đặt bên dưới còn hiện giá trị cũ
    } else {
        screens_show_title();
    }
    s_is_changed = false;
}

static void on_refresh(lv_timer_t *timer)
{
    const bool is_changing = lv_obj_has_state(s_pc_volume, LV_STATE_PRESSED) ||
                             lv_tick_elaps(s_pc_volume_tick) < PC_VOLUME_HOLD_MS;
    if (!is_changing || !pc_volume_get().is_known) {
        show_pc_volume();
    }
    if (lv_display_get_inactive_time(NULL) >= AUTO_CLOSE_MS) {
        panel_close();
    }
}

static void on_press(lv_event_t *e)
{
    lv_indev_get_point(s_touch, &s_drag_start);

    // Trên thanh trượt thì kéo lên là tăng giá trị, không phải đóng bảng
    const bool can_drag = s_is_open ? !lv_obj_check_type(lv_event_get_param(e), &lv_slider_class)
                                    : s_drag_start.y < QUICK_PANEL_EDGE_HEIGHT;
    if (can_drag) {
        lv_timer_resume(s_drag_timer);
    }
}

static void begin_drag(bool pressed)
{
    s_is_dragging = true;
    s_drag_farthest = 0;
    if (pressed) {
        lv_indev_wait_release(s_touch);   // Hủy lần chạm này để không bấm nhầm nút bên dưới
    }
    lv_anim_delete(s_panel, set_revealed_height);
    if (!s_is_open) {
        show_settings();
        show_pc_volume();
        set_revealed_height(s_panel, 0);
        lv_obj_remove_flag(s_panel, LV_OBJ_FLAG_HIDDEN);
    }
}

// Chỉ chạy từ lúc chạm tới lúc nhấc tay, vì LVGL không báo di chuyển cho thiết bị cảm ứng
static void track_drag(lv_timer_t *timer)
{
    const bool pressed = lv_indev_get_state(s_touch) == LV_INDEV_STATE_PRESSED;
    lv_point_t point;
    lv_indev_get_point(s_touch, &point);

    const int32_t down = point.y - s_drag_start.y;
    const int32_t distance = s_is_open ? -down : down;   // Quãng đã kéo theo chiều mở hoặc đóng

    if (!pressed) {
        lv_timer_pause(timer);
    }
    if (!s_is_dragging && distance >= SWIPE_MIN && distance > LV_ABS(point.x - s_drag_start.x)) {
        begin_drag(pressed);
    }
    if (!s_is_dragging) {
        return;
    }

    s_drag_farthest = LV_MAX(s_drag_farthest, distance);
    if (pressed) {
        const int32_t from_height = s_is_open ? PANEL_HEIGHT : 0;
        set_revealed_height(s_panel, LV_CLAMP(0, from_height + down, PANEL_HEIGHT));
        return;
    }

    s_is_dragging = false;
    const bool completed = distance > s_drag_farthest - SWIPE_CANCEL;
    if (completed != s_is_open) {
        panel_open();
    } else {
        panel_close();
    }
}

static void on_brightness_changed(lv_event_t *e)
{
    const int32_t value = lv_slider_get_value(s_brightness.slider);
    show_level(&s_brightness, value);
    board_display_set_brightness(value);
}

static void on_brightness_released(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.brightness = lv_slider_get_value(s_brightness.slider);
    change_settings(&settings);
}

static void on_volume_changed(lv_event_t *e)
{
    const int32_t value = lv_slider_get_value(s_volume.slider);
    show_level(&s_volume, value);
    sound_set_volume(value);
}

static void on_volume_released(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.speaker_volume = lv_slider_get_value(s_volume.slider);
    settings.muted = false;
    change_settings(&settings);
    sound_apply_settings();
    sound_play_touch();   // Cho nghe thử âm lượng vừa chọn
}

static void send_pc_volume(void)
{
    s_pc_volume_tick = lv_tick_get();
    remote_set_pc_volume(lv_slider_get_value(s_pc_volume), false);
}

static void on_pc_volume_changed(lv_event_t *e)
{
    lv_label_set_text_fmt(s_pc_volume_text, "%d%%", (int)lv_slider_get_value(s_pc_volume));
    if (lv_tick_elaps(s_pc_volume_tick) >= PC_VOLUME_SEND_MS) {
        send_pc_volume();
    }
}

static void on_pc_volume_released(lv_event_t *e)
{
    send_pc_volume();
}

static void on_silent_clicked(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.silent = !settings.silent;
    change_settings(&settings);
}

static void on_muted_clicked(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.muted = !settings.muted;
    change_settings(&settings);
    sound_apply_settings();
    if (!settings.muted) {
        sound_play_touch();   // Báo là đã có tiếng trở lại
    }
}

static void on_auto_dim_clicked(lv_event_t *e)
{
    settings_t settings = *settings_get();
    settings.auto_dim = !settings.auto_dim;
    change_settings(&settings);
}

static void on_settings_clicked(lv_event_t *e)
{
    panel_close();
    screens_show(SCREEN_SETTINGS, 0);
}

static lv_obj_t *create_slider(
    int32_t width,
    int32_t height,
    int32_t radius,
    lv_color_t color,
    lv_event_cb_t on_changed,
    lv_event_cb_t on_released
)
{
    lv_obj_t *slider = lv_slider_create(s_panel);
    lv_obj_remove_style_all(slider);
    lv_obj_set_size(slider, width, height);
    lv_obj_set_style_radius(slider, radius, LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, THEME_COLOR_SURFACE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_outline_width(slider, 1, LV_PART_MAIN);
    lv_obj_set_style_outline_color(slider, THEME_COLOR_OUTLINE, LV_PART_MAIN);
    lv_obj_set_style_outline_width(slider, 2, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_outline_color(slider, THEME_COLOR_ACCENT, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(slider, color, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_add_event_cb(slider, on_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(slider, on_released, LV_EVENT_RELEASED, NULL);
    return slider;
}

static void create_level(level_t *level, int32_t column, const lv_image_dsc_t *icon, const char *name,
                         lv_event_cb_t on_changed, lv_event_cb_t on_released)
{
    lv_obj_t *slider = create_slider(LEVEL_WIDTH, CONTENT_HEIGHT, 18, THEME_COLOR_ACCENT, on_changed, on_released);
    lv_obj_set_pos(slider, MARGIN + column * (LEVEL_WIDTH + MARGIN), CONTENT_Y);

    level->slider = slider;
    level->percent = text_create(slider, "", THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(level->percent, &manrope_16_extrabold, 0);
    lv_obj_align(level->percent, LV_ALIGN_TOP_MID, 0, 6);
    level->icon = icon_create(slider, icon, lv_color_white());
    lv_obj_align(level->icon, LV_ALIGN_BOTTOM_MID, 0, -29);
    level->name = text_create(slider, name, lv_color_white());
    lv_obj_align(level->name, LV_ALIGN_BOTTOM_MID, 0, -8);
}

static void create_pc_volume(void)
{
    s_pc_volume = create_slider(
        PANEL_WIDTH - 2 * MARGIN,
        PC_VOLUME_HEIGHT,
        12,
        THEME_COLOR_ACCENT_SOFT,
        on_pc_volume_changed,
        on_pc_volume_released
    );
    lv_obj_set_pos(s_pc_volume, MARGIN, PC_VOLUME_Y);
    lv_obj_set_style_opa(s_pc_volume, LV_OPA_50, LV_STATE_DISABLED);

    lv_obj_t *icon = icon_create(s_pc_volume, &icon_pc_volume, THEME_COLOR_ACCENT);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, PC_VOLUME_PADDING, 0);
    lv_obj_t *name = text_create(s_pc_volume, "Âm lượng PC", THEME_COLOR_TEXT);
    lv_obj_align_to(name, icon, LV_ALIGN_OUT_RIGHT_MID, 7, 0);
    s_pc_volume_text = text_create(s_pc_volume, "", THEME_COLOR_TEXT);
    lv_obj_align(s_pc_volume_text, LV_ALIGN_RIGHT_MID, -PC_VOLUME_PADDING, 0);
}

static void create_tile(tile_t *tile, int32_t column, int32_t row, const lv_image_dsc_t *icon, const char *name,
                        lv_event_cb_t on_clicked)
{
    lv_obj_t *key = key_create(s_panel, false, TILE_WIDTH, TILE_HEIGHT);
    lv_obj_set_pos(key, TILE_X + column * (TILE_WIDTH + MARGIN), CONTENT_Y + row * (TILE_HEIGHT + MARGIN));
    lv_obj_set_style_radius(key, 16, 0);
    lv_obj_add_event_cb(key, on_clicked, LV_EVENT_CLICKED, NULL);

    tile->key = key;
    tile->badge = box_create(key, 26, 26, 9, THEME_COLOR_PRESSED);
    lv_obj_set_pos(tile->badge, 8, 6);
    tile->icon = icon_create(tile->badge, icon, THEME_COLOR_TEXT_DIM);
    lv_obj_center(tile->icon);
    tile->name = text_create(key, name, THEME_COLOR_TEXT);
    lv_obj_set_width(tile->name, TILE_WIDTH - 2 * MARGIN);   // Tên dài thì xuống dòng
    lv_obj_set_style_text_line_space(tile->name, NAME_LINE_SPACE, 0);
    lv_obj_align(tile->name, LV_ALIGN_BOTTOM_LEFT, 8, -1);
    set_tile(tile, false);
}

static void create_panel(void)
{
    s_panel = box_create(lv_layer_top(), PANEL_WIDTH, 0, 0, THEME_COLOR_BG);
    lv_obj_add_flag(s_panel, LV_OBJ_FLAG_CLICKABLE);   // Chặn chạm xuống màn bên dưới
    lv_obj_add_flag(s_panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_y(s_panel, STATUS_BAR_HEIGHT);
}

static void create_lip(void)
{
    lv_obj_t *lip = box_create(s_panel, PANEL_WIDTH, LIP_HEIGHT, 0, THEME_COLOR_BG);
    lv_obj_align(lip, LV_ALIGN_BOTTOM_MID, 0, 0);

    // Nền bảng cùng màu nền màn, cần một vạch để thấy mép khi đang kéo
    lv_obj_align(box_create(lip, PANEL_WIDTH, 2, 0, THEME_COLOR_KEY_EDGE), LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_align(box_create(lip, 32, 4, 2, THEME_COLOR_HANDLE), LV_ALIGN_BOTTOM_MID, 0, -8);
}

void quick_panel_create(void)
{
    create_panel();
    create_level(&s_brightness, 0, &icon_brightness, "Độ sáng", on_brightness_changed, on_brightness_released);
    create_level(&s_volume, 1, &icon_volume, "Âm lượng", on_volume_changed, on_volume_released);

    tile_t open_settings;   // Ô này không đổi trạng thái nên không cần giữ lại
    create_tile(&s_silent, 0, 0, &icon_moon, "Im lặng", on_silent_clicked);
    create_tile(&s_muted, 1, 0, &icon_mute, "Tắt tiếng box", on_muted_clicked);
    create_tile(&s_auto_dim, 0, 1, &icon_contrast, "Tự giảm sáng", on_auto_dim_clicked);
    create_tile(&open_settings, 1, 1, &icon_settings_small, "Cài đặt", on_settings_clicked);
    create_pc_volume();
    create_lip();   // Tạo sau cùng để che nội dung chưa kéo tới

    s_touch = lv_indev_get_next(NULL);
    s_drag_timer = lv_timer_create(track_drag, LV_DEF_REFR_PERIOD, NULL);
    lv_timer_pause(s_drag_timer);
    lv_indev_add_event_cb(s_touch, on_press, LV_EVENT_PRESSED, NULL);

    s_refresh_timer = lv_timer_create(on_refresh, REFRESH_MS, NULL);
    lv_timer_pause(s_refresh_timer);
}

bool quick_panel_is_open(void)
{
    return s_is_open;
}

void quick_panel_refresh(void)
{
    show_settings();
    s_is_changed = s_is_open;   // Màn cài đặt bên dưới được dựng lại khi đóng bảng
}

void quick_panel_close(void)
{
    if (s_is_open) {
        panel_close();
    }
}
