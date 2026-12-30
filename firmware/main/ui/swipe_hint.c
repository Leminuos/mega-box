#include "ui/swipe_hint.h"

#include <stdint.h>

#include "lvgl.h"

#include "core/settings.h"
#include "ui/icons/icons.h"
#include "ui/screens.h"
#include "ui/status_bar.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define CARD_HEIGHT         40    /**< Chiều cao thẻ gợi ý, pixel */
#define CARD_RADIUS         14    /**< Bán kính góc thẻ, pixel */
#define DOCK_CARD_WIDTH     180   /**< Chiều ngang thẻ gợi ý mở dock, pixel */
#define DOCK_CARD_Y         (-14) /**< Vị trí so với đáy màn hình, nằm ngay trên vạch gợi ý */
#define PANEL_CARD_WIDTH    232   /**< Chiều ngang thẻ gợi ý mở bảng nhanh, pixel */
#define PANEL_CARD_Y        (STATUS_BAR_HEIGHT + 6)   /**< Vị trí so với đỉnh màn hình, pixel */

#define BADGE_SIZE          26    /**< Cạnh ô chứa mũi tên, pixel */
#define TEXT_X              42    /**< Mép trái của chữ, pixel */
#define ARROW_BOB           2     /**< Mũi tên nhún mỗi phía chừng này, pixel */
#define ARROW_BOB_MS        500   /**< Thời gian một lần nhún lên hoặc xuống */

static lv_obj_t *s_card;   // NULL khi không hiện gợi ý nào

static void set_arrow_y(void *arrow, int32_t y)
{
    lv_obj_set_style_translate_y(arrow, y, 0);
}

static void start_bob(lv_obj_t *arrow)
{
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, arrow);
    lv_anim_set_exec_cb(&anim, set_arrow_y);
    lv_anim_set_values(&anim, ARROW_BOB, -ARROW_BOB);
    lv_anim_set_duration(&anim, ARROW_BOB_MS);
    lv_anim_set_reverse_duration(&anim, ARROW_BOB_MS);
    lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
    lv_anim_start(&anim);
}

static void create_card(int32_t width, const lv_image_dsc_t *icon, const char *text)
{
    s_card = box_create(lv_layer_top(), width, CARD_HEIGHT, CARD_RADIUS, THEME_COLOR_SURFACE);
    floating_style_add(s_card);
    lv_obj_move_background(s_card);   // Nằm dưới dock và bảng nhanh

    lv_obj_t *badge = box_create(s_card, BADGE_SIZE, BADGE_SIZE, 9, THEME_COLOR_ACCENT_SOFT);
    lv_obj_align(badge, LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_t *arrow = icon_create(badge, icon, THEME_COLOR_ACCENT);
    lv_obj_center(arrow);
    start_bob(arrow);

    lv_obj_align(text_create(s_card, text, THEME_COLOR_TEXT), LV_ALIGN_LEFT_MID, TEXT_X, 0);
}

void swipe_hint_show(void)
{
    if (s_card != NULL) {
        lv_obj_delete(s_card);
        s_card = NULL;
    }
    if (screens_get_current() == SCREEN_WAITING) return;

    const settings_t *settings = settings_get();
    if (!settings->dock_hint_done) {
        create_card(DOCK_CARD_WIDTH, &icon_swipe_up, "Vuốt lên để mở menu");
        lv_obj_align(s_card, LV_ALIGN_BOTTOM_MID, 0, DOCK_CARD_Y);
    } else if (!settings->panel_hint_done) {
        create_card(PANEL_CARD_WIDTH, &icon_swipe_down, "Vuốt xuống để mở bảng nhanh");
        lv_obj_align(s_card, LV_ALIGN_TOP_MID, 0, PANEL_CARD_Y);
    }
}

void swipe_hint_dock_used(void)
{
    settings_t settings = *settings_get();
    if (settings.dock_hint_done) return;

    settings.dock_hint_done = true;
    settings_save(&settings);
    swipe_hint_show();
}

void swipe_hint_panel_used(void)
{
    settings_t settings = *settings_get();
    if (settings.panel_hint_done) return;

    settings.panel_hint_done = true;
    settings_save(&settings);
    swipe_hint_show();
}
