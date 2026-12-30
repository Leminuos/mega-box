#include "ui/monitor_cpu.h"

#include <stdint.h>

#include "core/pc_stats.h"
#include "ui/fonts/fonts.h"
#include "ui/history_chart.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define MARGIN          12    /**< Lề trái và phải của phần chữ, pixel */
#define HEADER_Y        22    /**< Mép trên của tên thông số, pixel */
#define NAME_WIDTH      240   /**< Chỗ dành cho tên CPU, dài hơn thì cắt bớt, pixel */
#define VALUE_Y         43    /**< Mép trên của số lớn, pixel */
#define SUMMARY_Y       75    /**< Mép trên của dòng trung bình, cao nhất, pixel */
#define CHIPS_Y         46    /**< Mép trên của các nhãn bên phải, pixel */
#define CHIP_PADDING    8     /**< Khoảng cách từ mép nhãn tới chữ, pixel */
#define CHIP_RADIUS     10    /**< Bán kính góc nhãn, pixel */
#define CHIP_GAP        6     /**< Khoảng cách giữa hai nhãn, pixel */
#define CHART_X         8     /**< Mép trái của biểu đồ, pixel */
#define CHART_Y         96    /**< Mép trên của biểu đồ, pixel */

static lv_obj_t *s_name;
static lv_obj_t *s_value;
static lv_obj_t *s_summary;
static lv_obj_t *s_temp;
static lv_obj_t *s_clock;
static lv_obj_t *s_chart;

static lv_obj_t *create_chip(lv_obj_t *row)
{
    lv_obj_t *chip = text_create(row, "", THEME_COLOR_TEXT_DIM);
    lv_obj_set_style_pad_hor(chip, CHIP_PADDING, 0);
    lv_obj_set_style_pad_ver(chip, 1, 0);
    lv_obj_set_style_radius(chip, CHIP_RADIUS, 0);
    lv_obj_set_style_bg_color(chip, THEME_COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(chip, 1, 0);
    lv_obj_set_style_border_color(chip, THEME_COLOR_OUTLINE, 0);
    return chip;
}

static void create_chips(lv_obj_t *page)
{
    lv_obj_t *row = lv_obj_create(page);
    lv_obj_remove_style_all(row);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, CHIP_GAP, 0);
    lv_obj_align(row, LV_ALIGN_TOP_RIGHT, -MARGIN, CHIPS_Y);

    s_temp = create_chip(row);
    s_clock = create_chip(row);
}

static void show_name(void)
{
    pc_info_t info;
    pc_stats_get_info(&info);

    if (info.cpu_name[0] == '\0') {
        lv_label_set_text(s_name, "--");
    } else if (info.cpu_cores == 0) {
        lv_label_set_text(s_name, info.cpu_name);
    } else {
        lv_label_set_text_fmt(s_name, "%s · %d nhân", info.cpu_name, info.cpu_cores);
    }
}

static void show_summary(const int32_t *history)
{
    int32_t sum = 0;
    int32_t count = 0;
    int32_t peak = 0;
    for (size_t i = 0; i < PC_STATS_HISTORY; i++) {
        if (history[i] == PC_STATS_UNKNOWN) continue;
        sum += history[i];
        count++;
        peak = LV_MAX(peak, history[i]);
    }

    if (count == 0) {
        lv_label_set_text(s_summary, "trung bình -- · cao nhất --");
        return;
    }
    const int32_t average = (sum + count / 2) / count;
    lv_label_set_text_fmt(s_summary, "trung bình %d%% · cao nhất %d%%", (int)average, (int)peak);
}

static void show_numbers(void)
{
    pc_stats_t stats;
    pc_stats_get(&stats);

    if (stats.cpu_percent == PC_STATS_UNKNOWN) {
        lv_label_set_text(s_value, "--");
    } else {
        lv_label_set_text_fmt(s_value, "%d", (int)stats.cpu_percent);
    }

    if (stats.cpu_temp == PC_STATS_UNKNOWN) {
        lv_label_set_text(s_temp, "--°C");
    } else {
        lv_label_set_text_fmt(s_temp, "%d°C", (int)stats.cpu_temp);
    }

    if (stats.cpu_mhz == PC_STATS_UNKNOWN) {
        lv_label_set_text(s_clock, "-- GHz");
    } else {
        const int tenths = (stats.cpu_mhz + 50) / 100;
        lv_label_set_text_fmt(s_clock, "%d,%d GHz", tenths / 10, tenths % 10);
    }
}

void monitor_cpu_create(lv_obj_t *page)
{
    lv_obj_t *title = text_create(page, "CPU", THEME_COLOR_CPU);
    lv_obj_set_style_text_letter_space(title, 1, 0);
    lv_obj_set_pos(title, MARGIN, HEADER_Y);

    s_name = text_create(page, "", THEME_COLOR_TEXT_DIM);
    lv_label_set_long_mode(s_name, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(s_name, NAME_WIDTH, lv_font_get_line_height(&manrope_12_bold));
    lv_obj_set_style_text_align(s_name, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(s_name, LV_ALIGN_TOP_RIGHT, -MARGIN, HEADER_Y);

    const number_t number = number_create(page, &manrope_40_extrabold, &manrope_16_extrabold, "%");
    lv_obj_set_pos(number.row, MARGIN, VALUE_Y);
    s_value = number.value;

    s_summary = text_create(page, "", THEME_COLOR_TEXT_DIM);
    lv_obj_set_pos(s_summary, MARGIN, SUMMARY_Y);

    create_chips(page);

    s_chart = history_chart_create(page, THEME_COLOR_CPU);
    lv_obj_set_pos(s_chart, CHART_X, CHART_Y);
}

void monitor_cpu_refresh(void)
{
    int32_t history[PC_STATS_HISTORY];
    pc_stats_get_history(PC_METRIC_CPU, history);

    show_name();
    show_numbers();
    show_summary(history);
    history_chart_set(s_chart, history);
}
