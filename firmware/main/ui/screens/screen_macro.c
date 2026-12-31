#include "ui/screens/screen_list.h"

#include <stddef.h>
#include <stdint.h>

#include "esp_log.h"

#include "ui/icons/icons.h"
#include "ui/key.h"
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

static const char *TAG = "macro";

/**
 * @brief Một phím macro
 */
typedef struct {
    const char *name;             /**< Tên hiện dưới biểu tượng */
    const lv_image_dsc_t *icon;   /**< Biểu tượng của phím */
} macro_key_t;

// Dữ liệu giả tới khi app gửi bộ phím sang
static const macro_key_t s_keys[] = {
    {"Tắt mic", &icon_macro_mic_off},
    {"Chụp hình", &icon_macro_screenshot},
    {"Khóa PC", &icon_macro_lock},
    {"Terminal", &icon_macro_terminal},
    {"Ghi hình", &icon_macro_record},
    {"Ngủ PC", &icon_macro_sleep},
};

static void on_key_clicked(lv_event_t *e)
{
    const macro_key_t *key = lv_event_get_user_data(e);
    ESP_LOGI(TAG, "Key %d pressed: %s", (int)(key - s_keys) + 1, key->name);
}

static void create_macro_key(lv_obj_t *screen, size_t index)
{
    const macro_key_t *macro = &s_keys[index];

    lv_obj_t *key = key_create(screen, false, MACRO_KEY_WIDTH, MACRO_KEY_HEIGHT);
    lv_obj_set_pos(key, GRID_X + index % GRID_COLUMNS * (MACRO_KEY_WIDTH + MACRO_KEY_GAP),
                   GRID_Y + index / GRID_COLUMNS * (MACRO_KEY_HEIGHT + MACRO_KEY_GAP));
    lv_obj_add_event_cb(key, on_key_clicked, LV_EVENT_CLICKED, (void *)macro);

    lv_obj_t *plate = box_create(key, PLATE_SIZE, PLATE_SIZE, PLATE_RADIUS, THEME_COLOR_ACCENT_SOFT);
    lv_obj_align(plate, LV_ALIGN_TOP_MID, 0, PLATE_Y);
    lv_obj_center(icon_create(plate, macro->icon, THEME_COLOR_ACCENT));

    lv_obj_align(text_create(key, macro->name, THEME_COLOR_TEXT), LV_ALIGN_TOP_MID, 0, NAME_Y);
}

lv_obj_t *screen_macro_create(void)
{
    lv_obj_t *screen = screen_create_base();

    for (size_t i = 0; i < sizeof(s_keys) / sizeof(s_keys[0]); i++) {
        create_macro_key(screen, i);
    }
    return screen;
}
