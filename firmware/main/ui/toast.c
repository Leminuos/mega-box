#include "ui/toast.h"

#include <stddef.h>

#include "lvgl.h"

#include "ui/icons/icons.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define TOAST_MS        1500   /**< Thời gian hiện thông báo */
#define TOAST_MIN_WIDTH 208    /**< Chiều ngang nhỏ nhất, pixel */
#define TOAST_HEIGHT    40     /**< Chiều cao, pixel */
#define TOAST_RADIUS    14     /**< Bán kính góc, pixel */
#define TOAST_Y         (-12)  /**< Vị trí so với đáy màn hình, pixel */
#define PLATE_X         8      /**< Mép trái của nền biểu tượng, pixel */
#define PLATE_SIZE      26     /**< Cạnh nền biểu tượng, pixel */
#define PLATE_RADIUS    9      /**< Bán kính góc nền biểu tượng, pixel */
#define TEXT_X          42     /**< Mép trái của chữ, pixel */
#define TEXT_OFFSET_Y   (-2)   /**< Chữ cao hơn giữa thông báo, vì phần trên của dòng chữ dành cho dấu */
#define PADDING_RIGHT   12     /**< Khoảng cách từ chữ tới mép phải, pixel */

static lv_obj_t *s_toast;   // NULL khi không hiện thông báo nào

static void on_toast_deleted(lv_event_t *e)
{
    s_toast = NULL;
}

void toast_show(const char *text, bool is_error)
{
    if (s_toast != NULL) {
        lv_obj_delete(s_toast);
    }

    s_toast = box_create(lv_layer_top(), LV_SIZE_CONTENT, TOAST_HEIGHT, TOAST_RADIUS, THEME_COLOR_SURFACE);
    floating_style_add(s_toast);
    lv_obj_set_style_min_width(s_toast, TOAST_MIN_WIDTH, 0);
    lv_obj_set_style_pad_right(s_toast, PADDING_RIGHT, 0);
    lv_obj_align(s_toast, LV_ALIGN_BOTTOM_MID, 0, TOAST_Y);
    lv_obj_move_background(s_toast);   // Nằm dưới dock và bảng nhanh

    const lv_color_t plate_color = is_error ? THEME_COLOR_BAD_SOFT : THEME_COLOR_GOOD_SOFT;
    const lv_color_t icon_color = is_error ? THEME_COLOR_BAD : THEME_COLOR_GOOD;
    lv_obj_t *plate = box_create(s_toast, PLATE_SIZE, PLATE_SIZE, PLATE_RADIUS, plate_color);
    lv_obj_align(plate, LV_ALIGN_LEFT_MID, PLATE_X, 0);
    lv_obj_center(icon_create(plate, is_error ? &icon_cross : &icon_check, icon_color));
    lv_obj_align(text_create(s_toast, text, THEME_COLOR_TEXT), LV_ALIGN_LEFT_MID, TEXT_X, TEXT_OFFSET_Y);

    lv_obj_add_event_cb(s_toast, on_toast_deleted, LV_EVENT_DELETE, NULL);
    lv_obj_delete_delayed(s_toast, TOAST_MS);
}
