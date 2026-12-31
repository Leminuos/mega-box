#include "ui/page_dots.h"

#include "ui/theme.h"
#include "ui/widgets.h"

#define DOT_SIZE   6    /**< Cạnh của chấm, pixel */
#define DOT_LONG   16   /**< Chiều dài chấm của trang đang xem, pixel */
#define DOT_GAP    5    /**< Khoảng cách giữa hai chấm, pixel */

lv_obj_t *page_dots_create(lv_obj_t *parent, uint32_t page_count, bool is_vertical)
{
    lv_obj_t *dots = lv_obj_create(parent);
    lv_obj_remove_style_all(dots);
    lv_obj_remove_flag(dots, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(dots, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(dots, is_vertical ? LV_FLEX_FLOW_COLUMN : LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_gap(dots, DOT_GAP, 0);

    for (uint32_t i = 0; i < page_count; i++) {
        box_create(dots, DOT_SIZE, DOT_SIZE, DOT_SIZE / 2, THEME_COLOR_HANDLE);
    }
    page_dots_set_current(dots, 0);
    return dots;
}

void page_dots_set_current(lv_obj_t *dots, uint32_t page)
{
    const bool is_vertical = lv_obj_get_style_flex_flow(dots, 0) == LV_FLEX_FLOW_COLUMN;

    for (uint32_t i = 0; i < lv_obj_get_child_count(dots); i++) {
        const bool is_current = i == page;
        const int32_t length = is_current ? DOT_LONG : DOT_SIZE;
        lv_obj_t *dot = lv_obj_get_child(dots, i);
        lv_obj_set_size(dot, is_vertical ? DOT_SIZE : length, is_vertical ? length : DOT_SIZE);
        lv_obj_set_style_bg_color(dot, is_current ? THEME_COLOR_ACCENT : THEME_COLOR_HANDLE, 0);
    }
}
