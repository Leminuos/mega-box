#include "ui/logo.h"

#include "ui/theme.h"
#include "ui/widgets.h"

#define DESIGN_SIZE     64   /**< Cạnh logo ứng với các số đo bên dưới, pixel */
#define LOGO_RADIUS     17
#define FRAME_SIZE      28   /**< Cạnh khung trắng ở giữa, pixel */
#define FRAME_RADIUS    7
#define FRAME_WIDTH     4    /**< Độ dày nét khung trắng, pixel */

static int32_t scale(int32_t value, int32_t size)
{
    return (value * size + DESIGN_SIZE / 2) / DESIGN_SIZE;
}

lv_obj_t *logo_create(lv_obj_t *parent, int32_t size)
{
    lv_obj_t *logo = box_create(parent, size, size, scale(LOGO_RADIUS, size), THEME_COLOR_ACCENT);
    lv_obj_set_style_shadow_color(logo, THEME_COLOR_ACCENT, 0);
    lv_obj_set_style_shadow_opa(logo, LV_OPA_COVER / 4, 0);
    lv_obj_set_style_shadow_width(logo, 10, 0);
    lv_obj_set_style_shadow_offset_y(logo, 4, 0);

    const int32_t frame_size = scale(FRAME_SIZE, size);
    lv_obj_t *frame = box_create(logo, frame_size, frame_size, scale(FRAME_RADIUS, size), THEME_COLOR_ACCENT);
    lv_obj_center(frame);
    lv_obj_set_style_border_width(frame, scale(FRAME_WIDTH, size), 0);
    lv_obj_set_style_border_color(frame, lv_color_white(), 0);
    return logo;
}
