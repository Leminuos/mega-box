#include "ui/screens/screen_list.h"

#include <stddef.h>
#include <stdint.h>

#include "esp_app_desc.h"

#include "core/settings.h"
#include "ui/icons/icons.h"
#include "ui/screens.h"
#include "ui/settings_page.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define LIST_Y          24   /**< Mép trên của danh sách nhóm, pixel */
#define CHEVRON_WIDTH   14   /**< Chiều ngang mũi tên ở cuối dòng, pixel */

/**
 * @brief Một nhóm cài đặt
 */
typedef struct {
    screen_id_t screen;                    /**< Màn mở khi chạm */
    const lv_image_dsc_t *icon;            /**< Biểu tượng của nhóm */
    const char *name;                      /**< Tên nhóm */
    void (*set_summary)(lv_obj_t *label);  /**< Ghi tóm tắt ở cuối dòng, NULL là không có */
} settings_group_t;

static void set_display_summary(lv_obj_t *label)
{
    const settings_t *settings = settings_get();

    if (!settings->auto_dim) {
        lv_label_set_text_fmt(label, "%d%%", settings->brightness);
    } else if (settings->dim_after_s < 60) {
        lv_label_set_text_fmt(label, "%d%% · tối sau %d giây", settings->brightness, settings->dim_after_s);
    } else {
        lv_label_set_text_fmt(label, "%d%% · tối sau %d phút", settings->brightness, settings->dim_after_s / 60);
    }
}

static void set_sound_summary(lv_obj_t *label)
{
    const settings_t *settings = settings_get();

    if (settings->muted) {
        lv_label_set_text(label, "Đang tắt tiếng");
    } else {
        lv_label_set_text_fmt(label, "Loa %d%%", settings->speaker_volume);
    }
}

static void set_device_summary(lv_obj_t *label)
{
    lv_label_set_text_fmt(label, "v%s", esp_app_get_description()->version);
}

static const settings_group_t s_groups[] = {
    {SCREEN_SETTINGS_DISPLAY, &icon_sun, "Hiển thị", set_display_summary},
    {SCREEN_SETTINGS_SOUND, &icon_speaker, "Âm thanh", set_sound_summary},
    {SCREEN_SETTINGS_DOCK, &icon_dock, "Biểu tượng trên dock", NULL},
    {SCREEN_SETTINGS_CONNECTION, &icon_link, "Kết nối", NULL},
    {SCREEN_SETTINGS_DEVICE, &icon_chip, "Thiết bị", set_device_summary},
};

#define GROUP_COUNT   (sizeof(s_groups) / sizeof(s_groups[0]))   /**< Số nhóm cài đặt */

static void on_group_clicked(lv_event_t *e)
{
    const settings_group_t *group = lv_event_get_user_data(e);
    screens_show(group->screen, 0);
}

static void create_group_row(lv_obj_t *list, size_t index)
{
    const settings_group_t *group = &s_groups[index];
    lv_obj_t *row = settings_row_create(list, index, group->icon, group->name);

    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_PRESS_LOCK);   // Trượt tay ra khỏi dòng thì không tính là bấm
    lv_obj_set_style_bg_color(row, THEME_COLOR_KEY_PRESSED, LV_STATE_PRESSED);
    lv_obj_add_event_cb(row, on_group_clicked, LV_EVENT_CLICKED, (void *)group);

    lv_obj_align(icon_create(row, &icon_chevron, THEME_COLOR_TEXT_DIM), LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING, 0);
    if (group->set_summary) {
        lv_obj_t *summary = text_create(row, "", THEME_COLOR_TEXT_DIM);
        group->set_summary(summary);
        lv_obj_align(summary, LV_ALIGN_RIGHT_MID, -SETTINGS_ROW_PADDING - CHEVRON_WIDTH - 8, 0);
    }
}

lv_obj_t *screen_settings_create(void)
{
    lv_obj_t *screen = screen_create_base();
    lv_obj_t *list = settings_list_create(screen, LIST_Y, GROUP_COUNT);

    for (size_t i = 0; i < GROUP_COUNT; i++) {
        create_group_row(list, i);
    }
    return screen;
}
