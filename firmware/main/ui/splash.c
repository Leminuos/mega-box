#include "ui/splash.h"

#include "esp_app_desc.h"
#include "lvgl.h"

#include "ui/fonts/fonts.h"
#include "ui/logo.h"
#include "ui/theme.h"

static lv_obj_t *create_text(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

static void set_progress(void *bar, int32_t percent)
{
    lv_bar_set_value(bar, percent, LV_ANIM_OFF);
}

static void create_progress(lv_obj_t *screen, uint32_t duration_ms)
{
    lv_obj_t *bar = lv_bar_create(screen);
    lv_obj_remove_style_all(bar);
    lv_obj_set_size(bar, 120, 4);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 178);
    lv_obj_set_style_radius(bar, 2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, THEME_COLOR_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, 2, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(bar, THEME_COLOR_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);

    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, bar);
    lv_anim_set_exec_cb(&anim, set_progress);
    lv_anim_set_values(&anim, 0, 100);
    lv_anim_set_duration(&anim, duration_ms);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
    lv_anim_start(&anim);
}

void splash_show(uint32_t duration_ms)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, THEME_COLOR_BG, 0);

    lv_obj_align(logo_create(screen, 64), LV_ALIGN_TOP_MID, 0, 46);

    lv_obj_t *name = create_text(screen, "Mega Box", &manrope_26_extrabold, THEME_COLOR_TEXT);
    lv_obj_align(name, LV_ALIGN_TOP_MID, 0, 121);

    create_progress(screen, duration_ms);

    lv_obj_t *status = create_text(screen, "Đang khởi động…", &manrope_12_bold, THEME_COLOR_TEXT_DIM);
    lv_obj_align(status, LV_ALIGN_TOP_MID, 0, 187);

    lv_obj_t *version = create_text(screen, "", &manrope_12_bold, THEME_COLOR_TEXT_FAINT);
    lv_label_set_text_fmt(version, "v%s", esp_app_get_description()->version);
    lv_obj_align(version, LV_ALIGN_BOTTOM_RIGHT, -10, -8);

    lv_screen_load(screen);
}
