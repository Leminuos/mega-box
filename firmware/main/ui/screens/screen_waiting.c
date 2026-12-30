#include "ui/screens/screen_list.h"

#include <stdint.h>

#include "ui/fonts/fonts.h"
#include "ui/key.h"
#include "ui/logo.h"
#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define SCREEN_MARGIN   8     /**< Khoảng cách từ mép màn hình tới thẻ và nút, pixel */
#define CONTENT_WIDTH   304   /**< Chiều ngang thẻ và nút, pixel */

#define LOGO_X          14
#define LOGO_Y          32
#define LOGO_SIZE       40
#define HEADING_X       (LOGO_X + LOGO_SIZE + 12)

#define STEPS_Y         84    /**< Mép trên của thẻ hướng dẫn, pixel */
#define STEPS_HEIGHT    78    /**< Chiều cao thẻ hướng dẫn, pixel */
#define STEP_X          12    /**< Khoảng cách từ mép thẻ tới số thứ tự, pixel */
#define STEP_Y          15    /**< Mép trên của bước đầu tiên trong thẻ, pixel */
#define STEP_PITCH      28    /**< Khoảng cách giữa hai bước, pixel */
#define STEP_BADGE      20    /**< Đường kính ô số thứ tự, pixel */

#define OFFLINE_KEY_Y       172
#define OFFLINE_KEY_HEIGHT  44

static const char *const s_steps[] = {
    "Mở app Mega Box Studio trên PC",
    "Cắm cáp USB từ box vào PC",
};

static void create_heading(lv_obj_t *screen)
{
    lv_obj_set_pos(logo_create(screen, LOGO_SIZE), LOGO_X, LOGO_Y);

    lv_obj_t *title = text_create(screen, "Đang chờ PC", THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(title, &manrope_16_extrabold, 0);
    lv_obj_set_pos(title, HEADING_X, LOGO_Y - 2);

    lv_obj_t *status = text_create(screen, "Đang tìm qua cổng USB…", THEME_COLOR_TEXT_DIM);
    lv_obj_set_pos(status, HEADING_X, LOGO_Y + 21);
}

static void create_steps(lv_obj_t *screen)
{
    lv_obj_t *card = box_create(screen, CONTENT_WIDTH, STEPS_HEIGHT, 14, THEME_COLOR_SURFACE);
    lv_obj_set_pos(card, SCREEN_MARGIN, STEPS_Y);
    lv_obj_set_style_outline_width(card, 1, 0);
    lv_obj_set_style_outline_color(card, THEME_COLOR_OUTLINE, 0);

    for (size_t i = 0; i < sizeof(s_steps) / sizeof(s_steps[0]); i++) {
        lv_obj_t *badge = box_create(card, STEP_BADGE, STEP_BADGE, LV_RADIUS_CIRCLE, THEME_COLOR_ACCENT_SOFT);
        lv_obj_set_pos(badge, STEP_X, STEP_Y + (int32_t)i * STEP_PITCH);

        lv_obj_t *number = text_create(badge, "", THEME_COLOR_ACCENT);
        lv_label_set_text_fmt(number, "%d", (int)i + 1);
        lv_obj_align(number, LV_ALIGN_CENTER, 0, -1);

        lv_obj_t *text = text_create(card, s_steps[i], THEME_COLOR_TEXT);
        lv_obj_align_to(text, badge, LV_ALIGN_OUT_RIGHT_MID, 8, -1);
    }
}

static void on_offline_clicked(lv_event_t *e)
{
    screens_show(SCREEN_HOME, 0);
}

static void create_offline_key(lv_obj_t *screen)
{
    lv_obj_t *key = key_create(screen, false, CONTENT_WIDTH, OFFLINE_KEY_HEIGHT);
    lv_obj_set_pos(key, SCREEN_MARGIN, OFFLINE_KEY_Y);
    lv_obj_center(text_create(key, "Dùng ngoại tuyến", THEME_COLOR_TEXT_DIM));
    lv_obj_add_event_cb(key, on_offline_clicked, LV_EVENT_CLICKED, NULL);
}

lv_obj_t *screen_waiting_create(void)
{
    lv_obj_t *screen = screen_create_base();
    create_heading(screen);
    create_steps(screen);
    create_offline_key(screen);
    return screen;
}
