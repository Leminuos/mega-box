#include "ui/screens/screen_list.h"

#include <stddef.h>

#include "esp_log.h"

#include "protocol/link.h"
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
#define REFRESH_MS          200  /**< Chu kỳ xem còn kết nối với app không */

static const char *TAG = "macro";

/**
 * @brief Một phím macro
 */
typedef struct {
    uint16_t id;                  /**< Mã phím báo cho app */
    const char *name;             /**< Tên hiện dưới biểu tượng */
    const lv_image_dsc_t *icon;   /**< Biểu tượng của phím */
} macro_key_t;

// Dữ liệu giả tới khi app gửi bộ phím sang
static const macro_key_t s_keys[] = {
    {1, "Chữ ký", &icon_macro_text},
    {2, "Chụp hình", &icon_macro_screenshot},
    {3, "Khóa PC", &icon_macro_lock},
    {4, "Terminal", &icon_macro_terminal},
    {5, "Ghi hình", &icon_macro_record},
    {6, "Ngủ PC", &icon_macro_sleep},
};

#define KEY_COUNT    (sizeof(s_keys) / sizeof(s_keys[0]))

const char *screen_macro_get_key_name(uint16_t key_id)
{
    for (size_t i = 0; i < KEY_COUNT; i++) {
        if (s_keys[i].id == key_id) return s_keys[i].name;
    }
    return "Phím macro";
}

static void on_key_clicked(lv_event_t *e)
{
    const macro_key_t *key = lv_event_get_user_data(e);
    ESP_LOGI(TAG, "Key %u pressed: %s", key->id, key->name);
    remote_press_macro(key->id);
}

static void create_macro_key(lv_obj_t *screen, size_t index)
{
    const macro_key_t *macro = &s_keys[index];

    lv_obj_t *key = key_create(screen, false, MACRO_KEY_WIDTH, MACRO_KEY_HEIGHT);
    lv_obj_set_pos(key, GRID_X + index % GRID_COLUMNS * (MACRO_KEY_WIDTH + MACRO_KEY_GAP),
                   GRID_Y + index / GRID_COLUMNS * (MACRO_KEY_HEIGHT + MACRO_KEY_GAP));
    lv_obj_set_style_opa(key, LV_OPA_50, LV_STATE_DISABLED);
    lv_obj_add_event_cb(key, on_key_clicked, LV_EVENT_CLICKED, (void *)macro);

    lv_obj_t *plate = box_create(key, PLATE_SIZE, PLATE_SIZE, PLATE_RADIUS, THEME_COLOR_ACCENT_SOFT);
    lv_obj_align(plate, LV_ALIGN_TOP_MID, 0, PLATE_Y);
    lv_obj_center(icon_create(plate, macro->icon, THEME_COLOR_ACCENT));

    lv_obj_align(text_create(key, macro->name, THEME_COLOR_TEXT), LV_ALIGN_TOP_MID, 0, NAME_Y);
}

static void refresh_keys(lv_obj_t *screen)
{
    const bool is_connected = link_is_connected();

    for (size_t i = 0; i < KEY_COUNT; i++) {
        lv_obj_t *key = lv_obj_get_child(screen, i);
        if (lv_obj_has_state(key, LV_STATE_DISABLED) == !is_connected) continue;

        lv_obj_set_state(key, LV_STATE_DISABLED, !is_connected);
        lv_obj_remove_state(key, LV_STATE_PRESSED);   // Phím bị khóa khi đang nhấn thì không nhận được lúc thả
    }
}

static void on_refresh(lv_timer_t *timer)
{
    refresh_keys(lv_timer_get_user_data(timer));
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_macro_create(void)
{
    lv_obj_t *screen = screen_create_base();

    for (size_t i = 0; i < KEY_COUNT; i++) {
        create_macro_key(screen, i);
    }
    refresh_keys(screen);
    lv_timer_t *timer = lv_timer_create(on_refresh, REFRESH_MS, screen);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, timer);
    return screen;
}
