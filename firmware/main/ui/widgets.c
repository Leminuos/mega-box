#include "ui/widgets.h"

#include "ui/fonts/fonts.h"
#include "ui/theme.h"

lv_obj_t *box_create(lv_obj_t *parent, int32_t width, int32_t height, int32_t radius, lv_color_t color)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(box, width, height);
    lv_obj_set_style_radius(box, radius, 0);
    lv_obj_set_style_bg_color(box, color, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    return box;
}

void floating_style_add(lv_obj_t *obj)
{
    lv_obj_set_style_outline_width(obj, 1, 0);
    lv_obj_set_style_outline_color(obj, THEME_COLOR_OUTLINE, 0);
    lv_obj_set_style_shadow_width(obj, 12, 0);
    lv_obj_set_style_shadow_offset_y(obj, 4, 0);
    lv_obj_set_style_shadow_color(obj, THEME_COLOR_TEXT, 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_COVER * 22 / 100, 0);
}

lv_obj_t *icon_create(lv_obj_t *parent, const lv_image_dsc_t *source, lv_color_t color)
{
    lv_obj_t *icon = lv_image_create(parent);
    lv_image_set_src(icon, source);
    lv_obj_set_style_image_recolor(icon, color, 0);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
    return icon;
}

lv_obj_t *text_create(lv_obj_t *parent, const char *text, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &manrope_12_bold, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

number_t number_create(lv_obj_t *parent, const lv_font_t *value_font, const lv_font_t *unit_font, const char *unit)
{
    number_t number;
    number.row = lv_obj_create(parent);
    lv_obj_remove_style_all(number.row);
    lv_obj_remove_flag(number.row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(number.row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(number.row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(number.row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(number.row, 4, 0);

    number.value = text_create(number.row, "--", THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(number.value, value_font, 0);

    // Hai font chừa chỗ dưới chân chữ khác nhau, dời đơn vị để chân chữ thẳng hàng với số
    number.unit = text_create(number.row, unit, THEME_COLOR_TEXT_DIM);
    lv_obj_set_style_text_font(number.unit, unit_font, 0);
    lv_obj_set_style_translate_y(number.unit, unit_font->base_line - value_font->base_line, 0);
    return number;
}

lv_obj_t *slider_create(lv_obj_t *parent, int32_t width, int32_t min, int32_t max)
{
    lv_obj_t *slider = lv_slider_create(parent);
    lv_obj_remove_style_all(slider);
    lv_slider_set_range(slider, min, max);
    lv_obj_set_size(slider, width, 4);
    lv_obj_set_ext_click_area(slider, 18);

    lv_obj_set_style_radius(slider, 2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, THEME_COLOR_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(slider, 2, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, THEME_COLOR_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_INDICATOR);

    lv_obj_set_style_pad_all(slider, 6, LV_PART_KNOB);   // Nút kéo 16 pixel: 4 + 2 x 6
    lv_obj_set_style_radius(slider, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_set_style_bg_color(slider, THEME_COLOR_SURFACE, LV_PART_KNOB);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_border_width(slider, 1, LV_PART_KNOB);
    lv_obj_set_style_border_color(slider, THEME_COLOR_KEY_EDGE, LV_PART_KNOB);
    lv_obj_set_style_shadow_width(slider, 4, LV_PART_KNOB);
    lv_obj_set_style_shadow_offset_y(slider, 2, LV_PART_KNOB);
    lv_obj_set_style_shadow_color(slider, THEME_COLOR_KEY_SHADOW, LV_PART_KNOB);
    lv_obj_set_style_shadow_opa(slider, LV_OPA_COVER * 15 / 100, LV_PART_KNOB);
    return slider;
}

lv_obj_t *switch_create(lv_obj_t *parent, bool on)
{
    lv_obj_t *toggle = lv_switch_create(parent);
    lv_obj_remove_style_all(toggle);
    lv_obj_set_size(toggle, 38, 22);
    lv_obj_set_ext_click_area(toggle, 9);
    lv_obj_set_state(toggle, LV_STATE_CHECKED, on);

    lv_obj_set_style_radius(toggle, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(toggle, THEME_COLOR_KEY_EDGE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(toggle, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(toggle, THEME_COLOR_ACCENT, LV_PART_MAIN | LV_STATE_CHECKED);

    lv_obj_set_style_pad_all(toggle, -3, LV_PART_KNOB);   // Nút tròn nhỏ hơn thân 3 pixel mỗi phía
    lv_obj_set_style_radius(toggle, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_set_style_bg_color(toggle, THEME_COLOR_SURFACE, LV_PART_KNOB);
    lv_obj_set_style_bg_opa(toggle, LV_OPA_COVER, LV_PART_KNOB);
    return toggle;
}
