#include "ui/screens/screen_list.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ui/dock.h"
#include "ui/icons/icons.h"
#include "ui/key.h"
#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define GRID_X              8    /**< Mép trái của lưới, pixel */
#define GRID_Y              24   /**< Mép trên của lưới, pixel */
#define GRID_COLUMNS        3    /**< Số ô trên một hàng */
#define MODE_KEY_WIDTH      97   /**< Chiều ngang mỗi ô, pixel */
#define MODE_KEY_HEIGHT     62   /**< Chiều cao mỗi ô, pixel */
#define MODE_KEY_GAP        6    /**< Khoảng cách giữa hai ô, pixel */
#define MODE_KEY_RADIUS     12   /**< Bán kính góc mỗi ô, pixel */
#define PINNED_DOT_SIZE     6    /**< Đường kính chấm báo chế độ có trên dock, pixel */
#define PINNED_DOT_MARGIN   7    /**< Khoảng cách từ chấm tới góc ô, pixel */

/**
 * @brief Một ô trong lưới
 */
typedef struct {
    screen_id_t screen;           /**< Màn mở khi chạm */
    const lv_image_dsc_t *icon;   /**< Biểu tượng của ô */
} mode_t;

static const mode_t s_modes[] = {
    {SCREEN_HOME, &icon_home},
    {SCREEN_MONITOR, &icon_monitor},
    {SCREEN_MACRO, &icon_macro},
    {SCREEN_MEDIA, &icon_media},
    {SCREEN_AUDIO, &icon_audio},
    {SCREEN_FOCUS, &icon_focus},
    {SCREEN_NOTIFICATIONS, &icon_notifications},
    {SCREEN_POWER, &icon_power},
    {SCREEN_SETTINGS, &icon_settings},
};

static void on_mode_clicked(lv_event_t *e)
{
    const mode_t *mode = lv_event_get_user_data(e);
    screens_show(mode->screen, 0);
}

static void create_mode_key(lv_obj_t *screen, size_t index)
{
    const mode_t *mode = &s_modes[index];
    const bool is_last_used = mode->screen == screens_get_last_mode();
    const lv_color_t color = is_last_used ? lv_color_white() : THEME_COLOR_TEXT;

    lv_obj_t *key = key_create(screen, is_last_used, MODE_KEY_WIDTH, MODE_KEY_HEIGHT);
    lv_obj_set_pos(key, GRID_X + index % GRID_COLUMNS * (MODE_KEY_WIDTH + MODE_KEY_GAP),
                   GRID_Y + index / GRID_COLUMNS * (MODE_KEY_HEIGHT + MODE_KEY_GAP));
    lv_obj_set_style_radius(key, MODE_KEY_RADIUS, 0);
    lv_obj_add_event_cb(key, on_mode_clicked, LV_EVENT_CLICKED, (void *)mode);

    lv_obj_align(icon_create(key, mode->icon, color), LV_ALIGN_TOP_MID, 0, 9);
    lv_obj_align(text_create(key, screens_get_name(mode->screen), color), LV_ALIGN_TOP_MID, 0, 32);

    if (dock_has_mode(mode->screen)) {
        lv_obj_t *dot = box_create(key, PINNED_DOT_SIZE, PINNED_DOT_SIZE, LV_RADIUS_CIRCLE,
                                   is_last_used ? lv_color_white() : THEME_COLOR_ACCENT);
        lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -PINNED_DOT_MARGIN, PINNED_DOT_MARGIN);
    }
}

lv_obj_t *screen_all_modes_create(void)
{
    lv_obj_t *screen = screen_create_base();

    for (size_t i = 0; i < sizeof(s_modes) / sizeof(s_modes[0]); i++) {
        create_mode_key(screen, i);
    }
    return screen;
}
