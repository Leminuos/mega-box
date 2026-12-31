#include "ui/screens/screen_list.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"

#include "core/macro_icons.h"
#include "core/macro_keys.h"
#include "protocol/link.h"
#include "ui/dock.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/page_dots.h"
#include "ui/quick_panel.h"
#include "ui/remote.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define GRID_X              8    /**< Mép trái của lưới, pixel */
#define GRID_X_WITH_DOTS    4    /**< Mép trái của lưới khi bên phải có chấm chỉ trang, pixel */
#define DOTS_MARGIN         3    /**< Khoảng cách từ chấm chỉ trang tới mép phải, pixel */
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

/**
 * @brief Biểu tượng app gửi, sống cùng hình đang hiện nó
 */
typedef struct {
    lv_image_dsc_t image;
    uint8_t pixels[MACRO_ICON_BYTES];
} sent_icon_t;

static lv_obj_t *s_pager;        // NULL khi chưa có phím nào
static lv_obj_t *s_dots;         // NULL khi chỉ có một trang
static uint32_t s_current_page;
static uint32_t s_shown_keys;    // Số đếm của bộ phím đang hiện
static uint32_t s_shown_icons;   // Số đếm của các biểu tượng đang hiện
static uint16_t s_shown_ids[MACRO_KEY_MAX];   // Mã các phím đang hiện, 0 là ô trống

static void on_key_clicked(lv_event_t *e)
{
    const uint16_t key_id = (uintptr_t)lv_event_get_user_data(e);
    ESP_LOGI(TAG, "Key %u pressed", key_id);
    remote_press_macro(key_id);
}

static void on_sent_icon_deleted(lv_event_t *e)
{
    free(lv_event_get_user_data(e));
}

static sent_icon_t *read_sent_icon(uint32_t icon_id)
{
    // Bộ phím đầy cần khoảng 30 KB cho biểu tượng, để ở RAM trong thì quá nhiều
    sent_icon_t *icon = heap_caps_malloc(sizeof(*icon), MALLOC_CAP_SPIRAM);
    if (icon == NULL) return NULL;
    if (!macro_icons_read(icon_id, icon->pixels)) {
        free(icon);
        return NULL;
    }

    icon->image = (lv_image_dsc_t){
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_A8,
            .w = MACRO_ICON_SIZE,
            .h = MACRO_ICON_SIZE,
            .stride = MACRO_ICON_SIZE,
        },
        .data_size = MACRO_ICON_BYTES,
        .data = icon->pixels,
    };
    return icon;
}

static bool create_icon(lv_obj_t *key, uint32_t icon_id)
{
    const bool is_sent = icon_id >= MACRO_ICON_FIRST_SENT;
    sent_icon_t *sent_icon = is_sent ? read_sent_icon(icon_id) : NULL;
    const lv_image_dsc_t *source = icon_id < ICON_COUNT ? s_icons[icon_id] : NULL;
    if (sent_icon != NULL) {
        source = &sent_icon->image;
    }
    if (source == NULL) return false;

    lv_obj_t *plate = box_create(key, PLATE_SIZE, PLATE_SIZE, PLATE_RADIUS, THEME_COLOR_ACCENT_SOFT);
    lv_obj_align(plate, LV_ALIGN_TOP_MID, 0, PLATE_Y);
    lv_obj_t *icon = icon_create(plate, source, THEME_COLOR_ACCENT);
    lv_obj_center(icon);
    if (sent_icon != NULL) {
        lv_obj_add_event_cb(icon, on_sent_icon_deleted, LV_EVENT_DELETE, sent_icon);
    }
    return true;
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

static void create_macro_key(lv_obj_t *page, int32_t grid_x, size_t slot, const macro_key_t *macro)
{
    const int32_t x = grid_x + slot % GRID_COLUMNS * (MACRO_KEY_WIDTH + MACRO_KEY_GAP);
    const int32_t y = GRID_Y + slot / GRID_COLUMNS * (MACRO_KEY_HEIGHT + MACRO_KEY_GAP);
    lv_obj_t *key = key_create(page, false, MACRO_KEY_WIDTH, MACRO_KEY_HEIGHT);
    lv_obj_set_pos(key, x, y);
    lv_obj_set_style_opa(key, LV_OPA_50, LV_STATE_DISABLED);
    lv_obj_add_event_cb(key, on_key_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)macro->id);

    const bool has_icon = create_icon(key, macro->icon_id);
    create_name(key, macro->name, has_icon);
}

static void create_empty_text(lv_obj_t *screen)
{
    lv_obj_t *title = text_create(screen, "Chưa có phím macro", THEME_COLOR_TEXT);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -EMPTY_LINE_OFFSET);

    lv_obj_t *hint = text_create(screen, "Thêm phím trong app Mega Box Studio", THEME_COLOR_TEXT_DIM);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, EMPTY_LINE_OFFSET);
}

static void on_scrolled(lv_event_t *e)
{
    const int32_t height = lv_obj_get_height(s_pager);
    const int32_t nearest = (lv_obj_get_scroll_y(s_pager) + height / 2) / height;
    const uint32_t page = LV_CLAMP(0, nearest, (int32_t)lv_obj_get_child_count(s_pager) - 1);
    if (page != s_current_page && s_dots != NULL) {
        s_current_page = page;
        page_dots_set_current(s_dots, page);
    }
}

// Vuốt từ hai mép là để mở dock hoặc bảng nhanh, trang đứng yên
static void on_press(lv_event_t *e)
{
    if (s_pager == NULL) return;

    lv_point_t point;
    lv_indev_get_point(lv_event_get_current_target(e), &point);
    const int32_t bottom_edge = lv_display_get_vertical_resolution(NULL) - DOCK_EDGE_HEIGHT;
    const bool is_between_edges = point.y >= QUICK_PANEL_EDGE_HEIGHT && point.y < bottom_edge;
    lv_obj_set_flag(s_pager, LV_OBJ_FLAG_SCROLLABLE, is_between_edges);
}

static void create_page(uint32_t page, int32_t grid_x)
{
    lv_obj_t *tile = lv_tileview_add_tile(s_pager, 0, page, LV_DIR_VER);
    lv_obj_remove_flag(tile, LV_OBJ_FLAG_SCROLLABLE);

    for (size_t slot = 0; slot < MACRO_SLOT_COUNT; slot++) {
        macro_key_t key;
        macro_keys_get(page * MACRO_SLOT_COUNT + slot, &key);
        if (key.is_used) {
            create_macro_key(tile, grid_x, slot, &key);
        }
    }
}

static void create_pager(lv_obj_t *screen, uint32_t page_count)
{
    s_pager = lv_tileview_create(screen);
    lv_obj_remove_flag(s_pager, LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_style_bg_opa(s_pager, LV_OPA_TRANSP, 0);
    lv_obj_set_scrollbar_mode(s_pager, LV_SCROLLBAR_MODE_OFF);

    for (uint32_t page = 0; page < page_count; page++) {
        create_page(page, page_count > 1 ? GRID_X_WITH_DOTS : GRID_X);
    }
    if (page_count > 1) {
        s_dots = page_dots_create(screen, page_count, true);
        lv_obj_align(s_dots, LV_ALIGN_RIGHT_MID, -DOTS_MARGIN, 0);
    }
    lv_obj_add_event_cb(s_pager, on_scrolled, LV_EVENT_SCROLL, NULL);
}

static bool is_id_shown(uint16_t id)
{
    for (size_t i = 0; i < MACRO_KEY_MAX; i++) {
        if (s_shown_ids[i] == id) return true;
    }
    return false;
}

static bool update_shown_ids(size_t *out_key_count)
{
    uint16_t ids[MACRO_KEY_MAX] = {0};
    bool has_common_key = false;
    *out_key_count = 0;
    for (size_t i = 0; i < MACRO_KEY_MAX; i++) {
        macro_key_t key;
        macro_keys_get(i, &key);
        if (!key.is_used) continue;

        ids[i] = key.id;
        (*out_key_count)++;
        has_common_key = has_common_key || is_id_shown(key.id);
    }
    memcpy(s_shown_ids, ids, sizeof(s_shown_ids));
    return has_common_key;
}

static void show_keys(lv_obj_t *screen)
{
    s_shown_keys = macro_keys_get_revision();
    s_shown_icons = macro_icons_get_revision();
    const uint32_t page_count = macro_keys_get_page_count();
    size_t key_count;
    // Hồ sơ khác nhau không có phím chung. Vẫn hồ sơ cũ thì giữ trang đang xem
    const bool is_same_profile = update_shown_ids(&key_count);
    const uint32_t page = is_same_profile ? LV_MIN(s_current_page, page_count - 1) : 0;

    lv_obj_clean(screen);
    s_pager = NULL;
    s_dots = NULL;
    s_current_page = 0;
    if (key_count == 0) {
        create_empty_text(screen);
        return;
    }
    create_pager(screen, page_count);
    lv_tileview_set_tile_by_index(s_pager, 0, page, LV_ANIM_OFF);
}

static void update_page_enabled(lv_obj_t *page, bool is_connected)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(page); i++) {
        lv_obj_t *key = lv_obj_get_child(page, i);
        if (lv_obj_has_state(key, LV_STATE_DISABLED) == !is_connected) continue;

        lv_obj_set_state(key, LV_STATE_DISABLED, !is_connected);
        lv_obj_remove_state(key, LV_STATE_PRESSED);   // Phím bị khóa khi đang nhấn thì không nhận được lúc thả
    }
}

static void update_enabled(void)
{
    if (s_pager == NULL) return;

    const bool is_connected = link_is_connected();
    for (uint32_t i = 0; i < lv_obj_get_child_count(s_pager); i++) {
        update_page_enabled(lv_obj_get_child(s_pager, i), is_connected);
    }
}

static void on_refresh(lv_timer_t *timer)
{
    lv_obj_t *screen = lv_timer_get_user_data(timer);
    if (macro_keys_get_revision() != s_shown_keys || macro_icons_get_revision() != s_shown_icons) {
        show_keys(screen);
    }
    update_enabled();
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_indev_remove_event_cb_with_user_data(lv_indev_get_next(NULL), on_press, lv_event_get_target(e));
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_macro_create(void)
{
    lv_obj_t *screen = screen_create_base();
    memset(s_shown_ids, 0, sizeof(s_shown_ids));
    show_keys(screen);
    update_enabled();

    // Nghe mọi lần chạm vì phím nhận sự kiện trước, trang không biết lúc bắt đầu vuốt
    lv_indev_add_event_cb(lv_indev_get_next(NULL), on_press, LV_EVENT_PRESSED, screen);
    lv_timer_t *timer = lv_timer_create(on_refresh, REFRESH_MS, screen);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, timer);
    return screen;
}
