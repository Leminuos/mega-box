#include "ui/toast.h"

#include <stddef.h>

#include "lvgl.h"

#include "ui/theme.h"
#include "ui/widgets.h"

#define TOAST_MS        1500   /**< Thời gian hiện thông báo */
#define TOAST_HEIGHT    20     /**< Chiều cao, pixel */
#define TOAST_PADDING   14     /**< Khoảng cách từ mép trái và phải tới chữ, pixel */
#define TEXT_OFFSET_Y   (-2)   /**< Chữ cao hơn giữa thông báo, vì phần trên của dòng chữ dành cho dấu */
#define TOAST_Y         (-11)  /**< Vị trí so với đáy màn hình, nằm giữa tên phím macro và vạch gợi ý */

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

    const lv_color_t color = is_error ? THEME_COLOR_BAD : THEME_COLOR_TEXT;
    s_toast = box_create(lv_layer_top(), LV_SIZE_CONTENT, TOAST_HEIGHT, LV_RADIUS_CIRCLE, color);
    lv_obj_set_style_pad_hor(s_toast, TOAST_PADDING, 0);
    lv_obj_align(s_toast, LV_ALIGN_BOTTOM_MID, 0, TOAST_Y);
    lv_obj_move_background(s_toast);   // Nằm dưới dock và bảng nhanh
    lv_obj_align(text_create(s_toast, text, lv_color_white()), LV_ALIGN_LEFT_MID, 0, TEXT_OFFSET_Y);

    lv_obj_add_event_cb(s_toast, on_toast_deleted, LV_EVENT_DELETE, NULL);
    lv_obj_delete_delayed(s_toast, TOAST_MS);
}
