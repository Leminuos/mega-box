#include "ui/history_chart.h"

#include <stdbool.h>

#include "core/pc_stats.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define CARD_WIDTH      304   /**< Chiều ngang thẻ, pixel */
#define CARD_HEIGHT     106   /**< Chiều cao thẻ, pixel */
#define CARD_RADIUS     14    /**< Bán kính góc thẻ, pixel */
#define CARD_PADDING    10    /**< Khoảng cách từ mép thẻ tới biểu đồ và chữ, pixel */
#define CHART_Y         8     /**< Mép trên của biểu đồ trong thẻ, pixel */
#define CHART_WIDTH     (CARD_WIDTH - 2 * CARD_PADDING)
#define CHART_HEIGHT    76    /**< Chiều cao biểu đồ, pixel */
#define LINE_WIDTH      2     /**< Độ dày của đường, pixel */
#define FILL_OPA        (LV_OPA_COVER * 14 / 100)
#define LABEL_BOTTOM    3     /**< Khoảng cách từ chữ tới đáy thẻ, pixel */
#define SPAN_LABEL_CHILD    1   /**< Nhãn khoảng thời gian là đối tượng con thứ hai của thẻ */
#define SECONDS_PER_MINUTE  60
#define DEFAULT_MAX     100

// Tô vùng dưới một đoạn của đường: hình chữ nhật dưới điểm thấp hơn, tam giác lấp phần chéo phía trên
static void fill_segment(lv_layer_t *layer, lv_color_t color, lv_point_t from, lv_point_t to, int32_t bottom)
{
    const int32_t low_y = LV_MAX(from.y, to.y);

    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_color = color;
    rect.bg_opa = FILL_OPA;
    const lv_area_t area = {from.x, low_y, to.x - 1, bottom};
    lv_draw_rect(layer, &rect, &area);

    if (from.y == to.y) return;

    lv_draw_triangle_dsc_t triangle;
    lv_draw_triangle_dsc_init(&triangle);
    triangle.color = color;
    triangle.opa = FILL_OPA;
    triangle.p[0] = (lv_point_precise_t){from.x, from.y};
    triangle.p[1] = (lv_point_precise_t){to.x, to.y};
    triangle.p[2] = (lv_point_precise_t){from.y < to.y ? from.x : to.x, low_y};
    lv_draw_triangle(layer, &triangle);
}

static lv_point_t get_point(lv_obj_t *chart, lv_chart_series_t *series, uint32_t index)
{
    lv_area_t area;
    lv_obj_get_coords(chart, &area);

    lv_point_t point;
    lv_chart_get_point_pos_by_id(chart, series, index, &point);
    point.x += area.x1;
    point.y += area.y1;
    return point;
}

static void fill_line(lv_obj_t *chart, lv_chart_series_t *series, lv_layer_t *layer)
{
    const lv_color_t color = lv_chart_get_series_color(chart, series);
    const int32_t *values = lv_chart_get_series_y_array(chart, series);

    lv_area_t area;
    lv_obj_get_coords(chart, &area);
    for (uint32_t i = 1; i < PC_STATS_HISTORY; i++) {
        const bool has_segment = values[i - 1] != LV_CHART_POINT_NONE && values[i] != LV_CHART_POINT_NONE;
        if (!has_segment) continue;

        const lv_point_t from = get_point(chart, series, i - 1);
        const lv_point_t to = get_point(chart, series, i);
        fill_segment(layer, color, from, to, area.y2);
    }
}

static void draw_fill(lv_event_t *e)
{
    lv_obj_t *chart = lv_event_get_target_obj(e);
    lv_chart_series_t *series = lv_chart_get_series_next(chart, NULL);
    while (series != NULL) {
        fill_line(chart, series, lv_event_get_layer(e));
        series = lv_chart_get_series_next(chart, series);
    }
}

static lv_obj_t *create_chart(lv_obj_t *card)
{
    lv_obj_t *chart = lv_chart_create(card);
    lv_obj_remove_style_all(chart);
    lv_obj_remove_flag(chart, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(chart, CHART_WIDTH, CHART_HEIGHT);
    lv_obj_set_pos(chart, CARD_PADDING, CHART_Y);
    lv_obj_set_style_pad_ver(chart, LINE_WIDTH / 2, 0);   // Chừa chỗ cho nửa nét khi số là 0 hoặc 100
    lv_obj_set_style_line_width(chart, LINE_WIDTH, LV_PART_ITEMS);

    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_div_line_count(chart, 0, 0);
    lv_chart_set_point_count(chart, PC_STATS_HISTORY);
    lv_chart_set_axis_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, DEFAULT_MAX);
    lv_obj_add_event_cb(chart, draw_fill, LV_EVENT_DRAW_MAIN_BEGIN, NULL);
    return chart;
}

lv_obj_t *history_chart_create(lv_obj_t *parent)
{
    lv_obj_t *card = box_create(parent, CARD_WIDTH, CARD_HEIGHT, CARD_RADIUS, THEME_COLOR_SURFACE);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_border_color(card, THEME_COLOR_OUTLINE, 0);
    lv_obj_set_style_border_post(card, true, 0);

    lv_obj_t *middle = box_create(card, CHART_WIDTH, 1, 0, THEME_COLOR_DIVIDER);
    lv_obj_set_pos(middle, CARD_PADDING, CHART_Y + CHART_HEIGHT / 2);

    lv_obj_t *start = text_create(card, "60 giây", THEME_COLOR_TEXT_FAINT);
    lv_obj_align(start, LV_ALIGN_BOTTOM_LEFT, CARD_PADDING, -LABEL_BOTTOM);
    lv_obj_t *end = text_create(card, "bây giờ", THEME_COLOR_TEXT_FAINT);
    lv_obj_align(end, LV_ALIGN_BOTTOM_RIGHT, -CARD_PADDING, -LABEL_BOTTOM);

    lv_obj_set_user_data(card, create_chart(card));
    return card;
}

lv_chart_series_t *history_chart_add_line(lv_obj_t *card, lv_color_t color)
{
    return lv_chart_add_series(lv_obj_get_user_data(card), color, LV_CHART_AXIS_PRIMARY_Y);
}

void history_chart_set_interval(lv_obj_t *card, uint8_t interval_s)
{
    lv_obj_t *label = lv_obj_get_child(card, SPAN_LABEL_CHILD);
    const int seconds = PC_STATS_HISTORY * LV_MAX(interval_s, 1);
    if (seconds <= SECONDS_PER_MINUTE) {
        lv_label_set_text_fmt(label, "%d giây", seconds);
    } else {
        lv_label_set_text_fmt(label, "%d phút", seconds / SECONDS_PER_MINUTE);
    }
}

void history_chart_set_max(lv_obj_t *card, int32_t max)
{
    lv_chart_set_axis_range(lv_obj_get_user_data(card), LV_CHART_AXIS_PRIMARY_Y, 0, max);
}

void history_chart_set(lv_obj_t *card, lv_chart_series_t *line, const int32_t *values)
{
    lv_obj_t *chart = lv_obj_get_user_data(card);
    int32_t *points = lv_chart_get_series_y_array(chart, line);
    for (size_t i = 0; i < PC_STATS_HISTORY; i++) {
        points[i] = values[i] == PC_STATS_UNKNOWN ? LV_CHART_POINT_NONE : values[i];
    }
    lv_chart_refresh(chart);
}
