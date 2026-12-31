#include "ui/monitor_parts.h"

#include "ui/fonts/fonts.h"
#include "ui/history_chart.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define HEADER_Y        22    /**< Mép trên của tên thông số, pixel */
#define NAME_WIDTH      240   /**< Chỗ dành cho tên phần cứng, dài hơn thì cắt bớt, pixel */
#define VALUE_Y         43    /**< Mép trên của số lớn, pixel */
#define SUMMARY_Y       75    /**< Mép trên của dòng chữ dưới số lớn, pixel */
#define CHIPS_Y         43    /**< Mép trên của các nhãn bên phải, pixel */
#define CHIP_PADDING    8     /**< Khoảng cách từ mép nhãn tới chữ, pixel */
#define CHIP_RADIUS     10    /**< Bán kính góc nhãn, pixel */
#define CHIP_GAP_X      6     /**< Khoảng cách ngang giữa hai nhãn, pixel */
#define CHIP_GAP_Y      2     /**< Khoảng cách dọc giữa hai nhãn, pixel */
#define CHART_X         8     /**< Mép trái của biểu đồ, pixel */
#define CHART_Y         96    /**< Mép trên của biểu đồ, pixel */
#define MB_PER_GB       1024
#define BYTES_PER_KB    1024
#define BYTES_PER_MB    (1024 * 1024)

monitor_load_t monitor_load_create(lv_obj_t *page, const char *title, lv_color_t color)
{
    monitor_load_t load;
    load.name = monitor_header_create(page, title, color);

    const number_t number = number_create(page, &manrope_40_extrabold, &manrope_16_extrabold, "%");
    lv_obj_set_pos(number.row, MONITOR_MARGIN, VALUE_Y);
    load.percent = number.value;

    load.summary = text_create(page, "", THEME_COLOR_TEXT_DIM);
    lv_obj_set_pos(load.summary, MONITOR_MARGIN, SUMMARY_Y);

    load.chips = monitor_chips_create(page, LV_FLEX_FLOW_ROW);
    load.chart = monitor_chart_create(page);
    load.line = history_chart_add_line(load.chart, color);
    return load;
}

void monitor_load_show(const monitor_load_t *load, int32_t percent, uint8_t interval_s, const int32_t *history)
{
    monitor_show_value(load->percent, percent, "");
    history_chart_set_interval(load->chart, interval_s);
    history_chart_set(load->chart, load->line, history);
}

lv_obj_t *monitor_header_create(lv_obj_t *page, const char *title, lv_color_t color)
{
    lv_obj_t *title_label = text_create(page, title, color);
    lv_obj_set_style_text_letter_space(title_label, 1, 0);
    lv_obj_set_pos(title_label, MONITOR_MARGIN, HEADER_Y);

    lv_obj_t *name = text_create(page, "", THEME_COLOR_TEXT_DIM);
    lv_label_set_long_mode(name, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(name, NAME_WIDTH, lv_font_get_line_height(&manrope_12_bold));
    lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(name, LV_ALIGN_TOP_RIGHT, -MONITOR_MARGIN, HEADER_Y);
    return name;
}

lv_obj_t *monitor_chips_create(lv_obj_t *page, lv_flex_flow_t flow)
{
    lv_obj_t *chips = lv_obj_create(page);
    lv_obj_remove_style_all(chips);
    lv_obj_remove_flag(chips, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(chips, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(chips, flow);
    lv_obj_set_flex_align(chips, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(chips, CHIP_GAP_X, 0);
    lv_obj_set_style_pad_row(chips, CHIP_GAP_Y, 0);
    lv_obj_align(chips, LV_ALIGN_TOP_RIGHT, -MONITOR_MARGIN, CHIPS_Y);
    return chips;
}

lv_obj_t *monitor_chip_create(lv_obj_t *chips)
{
    lv_obj_t *chip = text_create(chips, "", THEME_COLOR_TEXT_DIM);
    lv_obj_set_style_pad_hor(chip, CHIP_PADDING, 0);
    lv_obj_set_style_pad_ver(chip, 1, 0);
    lv_obj_set_style_radius(chip, CHIP_RADIUS, 0);
    lv_obj_set_style_bg_color(chip, THEME_COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(chip, 1, 0);
    lv_obj_set_style_border_color(chip, THEME_COLOR_OUTLINE, 0);
    return chip;
}

lv_obj_t *monitor_chart_create(lv_obj_t *page)
{
    lv_obj_t *chart = history_chart_create(page);
    lv_obj_set_pos(chart, CHART_X, CHART_Y);
    return chart;
}

void monitor_show_value(lv_obj_t *label, int32_t value, const char *unit)
{
    if (value == PC_STATS_UNKNOWN) {
        lv_label_set_text_fmt(label, "--%s", unit);
        return;
    }
    lv_label_set_text_fmt(label, "%d%s", (int)value, unit);
}

const char *monitor_format_speed(int32_t bytes, char *out_text)
{
    if (bytes == PC_STATS_UNKNOWN) {
        lv_strcpy(out_text, "--");
        return "KB/s";
    }
    if (bytes < 1000 * BYTES_PER_KB) {
        lv_snprintf(out_text, MONITOR_TEXT_SIZE, "%d", (int)(bytes / BYTES_PER_KB));
        return "KB/s";
    }

    const int32_t tenths = ((int64_t)bytes * 10 + BYTES_PER_MB / 2) / BYTES_PER_MB;
    if (tenths < 1000) {
        lv_snprintf(out_text, MONITOR_TEXT_SIZE, "%d,%d", (int)(tenths / 10), (int)(tenths % 10));
    } else {
        lv_snprintf(out_text, MONITOR_TEXT_SIZE, "%d", (int)(tenths / 10));   // Từ 100 MB/s bỏ phần lẻ cho vừa ô
    }
    return "MB/s";
}

void monitor_format_memory(int32_t used_mb, uint32_t total_mb, char *out_text)
{
    if (used_mb == PC_STATS_UNKNOWN || total_mb == 0) {
        lv_strcpy(out_text, "-- GB");
        return;
    }
    const int tenths = ((int64_t)used_mb * 10 + MB_PER_GB / 2) / MB_PER_GB;
    const int total_gb = ((uint64_t)total_mb + MB_PER_GB / 2) / MB_PER_GB;
    lv_snprintf(out_text, MONITOR_TEXT_SIZE, "%d,%d / %d GB", tenths / 10, tenths % 10, total_gb);
}
