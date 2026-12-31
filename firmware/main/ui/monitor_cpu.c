#include "ui/monitor_cpu.h"

#include <stdint.h>

#include "core/pc_stats.h"
#include "ui/monitor_parts.h"
#include "ui/theme.h"

static monitor_load_t s_load;
static lv_obj_t *s_temp;
static lv_obj_t *s_clock;

static void show_name(const pc_info_t *info)
{
    if (info->cpu_name[0] == '\0') {
        lv_label_set_text(s_load.name, "--");
    } else if (info->cpu_cores == 0) {
        lv_label_set_text(s_load.name, info->cpu_name);
    } else {
        lv_label_set_text_fmt(s_load.name, "%s · %d nhân", info->cpu_name, info->cpu_cores);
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
        lv_label_set_text(s_load.summary, "trung bình -- · cao nhất --");
        return;
    }
    const int32_t average = (sum + count / 2) / count;
    lv_label_set_text_fmt(s_load.summary, "trung bình %d%% · cao nhất %d%%", (int)average, (int)peak);
}

static void show_clock(int32_t mhz)
{
    if (mhz == PC_STATS_UNKNOWN) {
        lv_label_set_text(s_clock, "-- GHz");
        return;
    }
    const int tenths = (mhz + 50) / 100;
    lv_label_set_text_fmt(s_clock, "%d,%d GHz", tenths / 10, tenths % 10);
}

void monitor_cpu_create(lv_obj_t *page)
{
    s_load = monitor_load_create(page, "CPU", THEME_COLOR_CPU);
    s_temp = monitor_chip_create(s_load.chips);
    s_clock = monitor_chip_create(s_load.chips);
}

void monitor_cpu_refresh(void)
{
    pc_info_t info;
    pc_stats_get_info(&info);
    pc_stats_t stats;
    pc_stats_get(&stats);
    int32_t history[PC_STATS_HISTORY];
    pc_stats_get_history(PC_METRIC_CPU, history);

    show_name(&info);
    monitor_load_show(&s_load, stats.cpu_percent, info.interval_s, history);
    show_summary(history);
    monitor_show_value(s_temp, stats.cpu_temp, "°C");
    show_clock(stats.cpu_mhz);
}
