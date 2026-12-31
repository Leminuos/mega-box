#include "ui/screens/screen_list.h"

#include <stddef.h>
#include <stdint.h>

#include "esp_log.h"

#include "core/macro_icons.h"
#include "core/macro_keys.h"
#include "protocol/link.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/remote.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define GRID_X              8    /**< Mép trái của lưới, pixel */
#define GRID_Y              24   /**< Mép trên của lưới, pixel */
#define GRID_COLUMNS        3    /**< Số phím trên một hàng */
#define MACRO_KEY_WIDTH     96   /**< Chiều ngang mỗi phím, pixel */
#define MACRO_KEY_HEIGHT    97   /**< Chiều cao mỗi phím, pixel */
#define MACRO_KEY_GAP       8    /**< Khoảng cách giữa hai phím, pixel */
#define PLATE_SIZE          40   /**< Cạnh nền biểu tượng, pixel */
#define PLATE_RADIUS        12   /**< Bán kính góc nền biểu tượng, pixel */
#define PLATE_Y             16   /**< Mép trên của nền biểu tượng, pixel */
#define NAME_Y              62   /**< Mép trên của tên phím, pixel */
#define NAME_WIDTH          88   /**< Chiều ngang tối đa của tên phím, pixel */
#define EMPTY_LINE_OFFSET   10   /**< Khoảng cách từ giữa màn tới mỗi dòng chữ khi chưa có phím, pixel */
#define REFRESH_MS          200  /**< Chu kỳ xem bộ phím và kết nối có đổi không */

static const char *TAG = "macro";

// Biểu tượng có sẵn, vị trí trong bảng là icon_id, xem SET_MACRO_PAGE trong docs/protocol.md
static const lv_image_dsc_t *const s_icons[] = {
    NULL,
    &icon_macro_app,
    &icon_macro_shortcut,
    &icon_macro_text,
    &icon_macro_terminal,
    &icon_macro_screenshot,
    &icon_macro_lock,
    &icon_macro_record,
    &icon_macro_sleep,
};

#define ICON_COUNT    (sizeof(s_icons) / sizeof(s_icons[0]))

static uint32_t s_shown_keys;    // Số đếm của bộ phím đang hiện
static uint32_t s_shown_icons;   // Số đếm của các biểu tượng đang hiện

// Biểu tượng app gửi, mỗi ô một hình
static uint8_t s_sent_pixels[MACRO_SLOT_COUNT][MACRO_ICON_BYTES];
static lv_image_dsc_t s_sent_icons[MACRO_SLOT_COUNT];

static void on_key_clicked(lv_event_t *e)
{
    const uint16_t key_id = (uintptr_t)lv_event_get_user_data(e);
    ESP_LOGI(TAG, "Key %u pressed", key_id);
    remote_press_macro(key_id);
}

static const lv_image_dsc_t *get_sent_icon(size_t slot, uint32_t icon_id)
{
    if (!macro_icons_read(icon_id, s_sent_pixels[slot])) return NULL;

    s_sent_icons[slot] = (lv_image_dsc_t){
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_A8,
            .w = MACRO_ICON_SIZE,
            .h = MACRO_ICON_SIZE,
            .stride = MACRO_ICON_SIZE,
        },
        .data_size = MACRO_ICON_BYTES,
        .data = s_sent_pixels[slot],
    };
    return &s_sent_icons[slot];
}

static const lv_image_dsc_t *get_icon(size_t slot, uint32_t icon_id)
{
    if (icon_id >= MACRO_ICON_FIRST_SENT) return get_sent_icon(slot, icon_id);
    return icon_id < ICON_COUNT ? s_icons[icon_id] : NULL;
}

static void create_name(lv_obj_t *key, const char *name, bool has_icon)
{
    lv_obj_t *label = text_create(key, name, THEME_COLOR_TEXT);
    lv_obj_set_size(label, NAME_WIDTH, manrope_12_bold.line_height);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    if (has_icon) {
        lv_obj_align(label, LV_ALIGN_TOP_MID, 0, NAME_Y);
    } else {
        lv_obj_center(label);
    }
}

static void create_macro_key(lv_obj_t *screen, size_t slot, const macro_key_t *macro)
{
    const int32_t x = GRID_X + slot % GRID_COLUMNS * (MACRO_KEY_WIDTH + MACRO_KEY_GAP);
    const int32_t y = GRID_Y + slot / GRID_COLUMNS * (MACRO_KEY_HEIGHT + MACRO_KEY_GAP);
    lv_obj_t *key = key_create(screen, false, MACRO_KEY_WIDTH, MACRO_KEY_HEIGHT);
    lv_obj_set_pos(key, x, y);
    lv_obj_set_style_opa(key, LV_OPA_50, LV_STATE_DISABLED);
    lv_obj_add_event_cb(key, on_key_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)macro->id);

    const lv_image_dsc_t *icon = get_icon(slot, macro->icon_id);
    if (icon != NULL) {
        lv_obj_t *plate = box_create(key, PLATE_SIZE, PLATE_SIZE, PLATE_RADIUS, THEME_COLOR_ACCENT_SOFT);
        lv_obj_align(plate, LV_ALIGN_TOP_MID, 0, PLATE_Y);
        lv_obj_center(icon_create(plate, icon, THEME_COLOR_ACCENT));
    }
    create_name(key, macro->name, icon != NULL);
}

static void create_empty_text(lv_obj_t *screen)
{
    lv_obj_t *title = text_create(screen, "Chưa có phím macro", THEME_COLOR_TEXT);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -EMPTY_LINE_OFFSET);

    lv_obj_t *hint = text_create(screen, "Thêm phím trong app Mega Box Studio", THEME_COLOR_TEXT_DIM);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, EMPTY_LINE_OFFSET);
}

static void show_keys(lv_obj_t *screen)
{
    s_shown_keys = macro_keys_get_revision();
    s_shown_icons = macro_icons_get_revision();
    macro_key_t keys[MACRO_SLOT_COUNT];
    macro_keys_get(keys);

    lv_obj_clean(screen);
    for (size_t slot = 0; slot < MACRO_SLOT_COUNT; slot++) {
        if (keys[slot].is_used) {
            create_macro_key(screen, slot, &keys[slot]);
        }
    }
    if (lv_obj_get_child_count(screen) == 0) {
        create_empty_text(screen);
    }
}

static void update_enabled(lv_obj_t *screen)
{
    const bool is_connected = link_is_connected();

    for (uint32_t i = 0; i < lv_obj_get_child_count(screen); i++) {
        lv_obj_t *key = lv_obj_get_child(screen, i);
        if (lv_obj_has_state(key, LV_STATE_DISABLED) == !is_connected) continue;

        lv_obj_set_state(key, LV_STATE_DISABLED, !is_connected);
        lv_obj_remove_state(key, LV_STATE_PRESSED);   // Phím bị khóa khi đang nhấn thì không nhận được lúc thả
    }
}

static void on_refresh(lv_timer_t *timer)
{
    lv_obj_t *screen = lv_timer_get_user_data(timer);
    if (macro_keys_get_revision() != s_shown_keys || macro_icons_get_revision() != s_shown_icons) {
        show_keys(screen);
    }
    update_enabled(screen);
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_macro_create(void)
{
    lv_obj_t *screen = screen_create_base();
    show_keys(screen);
    update_enabled(screen);

    lv_timer_t *timer = lv_timer_create(on_refresh, REFRESH_MS, screen);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, timer);
    return screen;
}
