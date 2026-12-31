#include "ui/key.h"

#include "ui/theme.h"

void key_set_primary(lv_obj_t *key, bool primary)
{
    lv_obj_set_style_bg_color(key, primary ? THEME_COLOR_ACCENT : THEME_COLOR_SURFACE, 0);
    lv_obj_set_style_border_color(key, primary ? THEME_COLOR_ACCENT_DARK : THEME_COLOR_KEY_EDGE, 0);
    lv_obj_set_style_shadow_color(key, primary ? THEME_COLOR_ACCENT : THEME_COLOR_KEY_SHADOW, 0);
    lv_obj_set_style_shadow_opa(key, primary ? LV_OPA_COVER * 25 / 100 : LV_OPA_COVER * 10 / 100, 0);
    lv_obj_set_style_outline_width(key, primary ? 0 : 1, 0);
    lv_obj_set_style_bg_color(key, primary ? THEME_COLOR_ACCENT_DARK : THEME_COLOR_KEY_PRESSED, LV_STATE_PRESSED);
}

void key_set_enabled(lv_obj_t *key, bool enabled)
{
    if (lv_obj_has_state(key, LV_STATE_DISABLED) == !enabled) return;

    lv_obj_set_state(key, LV_STATE_DISABLED, !enabled);
    lv_obj_remove_state(key, LV_STATE_PRESSED);   // Nút bị khóa khi đang nhấn thì không nhận được lúc thả
}

lv_obj_t *key_create(lv_obj_t *parent, bool primary, int32_t width, int32_t height)
{
    lv_obj_t *key = lv_obj_create(parent);
    lv_obj_remove_style_all(key);
    lv_obj_remove_flag(key, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(key, LV_OBJ_FLAG_PRESS_LOCK);   // Trượt tay ra khỏi nút thì không tính là bấm
    lv_obj_set_size(key, width, height);
    lv_obj_set_style_radius(key, primary ? 12 : 14, 0);
    lv_obj_set_style_bg_opa(key, LV_OPA_COVER, 0);

    lv_obj_set_style_border_side(key, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(key, 2, 0);
    lv_obj_set_style_shadow_width(key, 6, 0);
    lv_obj_set_style_shadow_offset_y(key, 3, 0);
    lv_obj_set_style_outline_color(key, THEME_COLOR_OUTLINE, 0);

    lv_obj_set_style_translate_y(key, 1, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(key, 1, LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(key, 0, LV_STATE_PRESSED);

    lv_obj_set_style_opa(key, LV_OPA_50, LV_STATE_DISABLED);

    key_set_primary(key, primary);
    return key;
}
