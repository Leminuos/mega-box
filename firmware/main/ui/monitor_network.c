#include "ui/monitor_network.h"

#include <stdint.h>

#include "core/pc_stats.h"
#include "ui/fonts/fonts.h"
#include "ui/history_chart.h"
#include "ui/monitor_parts.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define UP_X            120   /**< Mép trái của cột tải lên, pixel */
#define CAPTION_Y       42    /**< Mép trên của chữ Tải xuống, Tải lên, pixel */
#define VALUE_Y         60    /**< Mép trên của số tốc độ, pixel */
#define BYTES_PER_KB    1024
#define MIN_SCALE_KB    1024  /**< Tốc độ ở đỉnh biểu đồ ít nhất phải bằng mức này, KB mỗi giây */

/**
 * @brief Một chiều của đường mạng
 */
typedef struct {
    number_t number;           /**< Tốc độ hiện tại */
    lv_chart_series_t *line;   /**< Đường trên biểu đồ */
} direction_t;

static lv_obj_t *s_name;
static lv_obj_t *s_ping;
static lv_obj_t *s_loss;
static lv_obj_t *s_chart;
static direction_t s_down;
static direction_t s_up;

static direction_t create_direction(lv_obj_t *page, int32_t x, const char *caption, lv_color_t color)
{
    lv_obj_t *label = text_create(page, caption, color);
    lv_obj_set_pos(label, x, CAPTION_Y);

    const number_t number = number_create(page, &manrope_26_extrabold, &manrope_12_bold, "KB/s");
    lv_obj_set_pos(number.row, x, VALUE_Y);

    return (direction_t){
        .number = number,
        .line = history_chart_add_line(s_chart, color),
    };
}

static void show_name(const pc_info_t *info)
{
    const uint32_t mbps = info->net_link_mbps;
    const int tenths = mbps / 100;
    if (info->net_name[0] == '\0') {
        lv_label_set_text(s_name, "--");
    } else if (mbps == 0) {
        lv_label_set_text(s_name, info->net_name);
    } else if (mbps < 1000) {
        lv_label_set_text_fmt(s_name, "%s · %d Mbps", info->net_name, (int)mbps);
    } else if (tenths % 10 == 0) {
        lv_label_set_text_fmt(s_name, "%s · %d Gbps", info->net_name, tenths / 10);
    } else {
        lv_label_set_text_fmt(s_name, "%s · %d,%d Gbps", info->net_name, tenths / 10, tenths % 10);
    }
}

static void show_speed(const direction_t *direction, int32_t bytes)
{
    char text[MONITOR_TEXT_SIZE];
    const char *unit = monitor_format_speed(bytes, text);
    lv_label_set_text(direction->number.value, text);
    lv_label_set_text(direction->number.unit, unit);
}

// Đổi sang KB để phép tính của lv_chart không tràn số, trả về số lớn nhất
static int32_t read_history_kb(pc_metric_t metric, int32_t *out_values)
{
    pc_stats_get_history(metric, out_values);
    int32_t peak = 0;
    for (size_t i = 0; i < PC_STATS_HISTORY; i++) {
        if (out_values[i] == PC_STATS_UNKNOWN) continue;
        out_values[i] /= BYTES_PER_KB;
        peak = LV_MAX(peak, out_values[i]);
    }
    return peak;
}

static void show_chart(void)
{
    int32_t down[PC_STATS_HISTORY];
    int32_t up[PC_STATS_HISTORY];
    const int32_t down_peak = read_history_kb(PC_METRIC_NET_DOWN, down);
    const int32_t up_peak = read_history_kb(PC_METRIC_NET_UP, up);
    const int32_t peak = LV_MAX(down_peak, up_peak);

    history_chart_set_max(s_chart, LV_MAX(peak, MIN_SCALE_KB));
    history_chart_set(s_chart, s_down.line, down);
    history_chart_set(s_chart, s_up.line, up);
}

void monitor_network_create(lv_obj_t *page)
{
    s_name = monitor_header_create(page, "MẠNG", THEME_COLOR_NETWORK);
    s_chart = monitor_chart_create(page);
    s_down = create_direction(page, MONITOR_MARGIN, "↓ Tải xuống", THEME_COLOR_NETWORK);
    s_up = create_direction(page, UP_X, "↑ Tải lên", THEME_COLOR_UPLOAD);

    lv_obj_t *chips = monitor_chips_create(page, LV_FLEX_FLOW_COLUMN);
    s_ping = monitor_chip_create(chips);
    s_loss = monitor_chip_create(chips);
}

void monitor_network_refresh(void)
{
    pc_info_t info;
    pc_stats_get_info(&info);
    pc_stats_t stats;
    pc_stats_get(&stats);

    show_name(&info);
    show_speed(&s_down, stats.net_down);
    show_speed(&s_up, stats.net_up);
    monitor_show_value(s_ping, stats.ping_ms, " ms");
    monitor_show_value(s_loss, stats.loss_percent, "% mất gói");
    history_chart_set_interval(s_chart, info.interval_s);
    show_chart();
}
