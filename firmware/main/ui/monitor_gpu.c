#include "ui/monitor_gpu.h"

#include <stdint.h>

#include "core/pc_stats.h"
#include "ui/monitor_parts.h"
#include "ui/theme.h"

static monitor_load_t s_load;
static lv_obj_t *s_temp;
static lv_obj_t *s_power;

void monitor_gpu_create(lv_obj_t *page)
{
    s_load = monitor_load_create(page, "GPU", THEME_COLOR_GPU);
    s_temp = monitor_chip_create(s_load.chips);
    s_power = monitor_chip_create(s_load.chips);
}

void monitor_gpu_refresh(void)
{
    pc_info_t info;
    pc_stats_get_info(&info);
    pc_stats_t stats;
    pc_stats_get(&stats);
    int32_t history[PC_STATS_HISTORY];
    pc_stats_get_history(PC_METRIC_GPU, history);

    lv_label_set_text(s_load.name, info.gpu_name[0] != '\0' ? info.gpu_name : "--");
    monitor_load_show(&s_load, stats.gpu_percent, info.interval_s, history);

    char vram[MONITOR_TEXT_SIZE];
    monitor_format_memory(stats.vram_used_mb, info.vram_total_mb, vram);
    lv_label_set_text_fmt(s_load.summary, "VRAM %s", vram);
    monitor_show_value(s_temp, stats.gpu_temp, "°C");
    monitor_show_value(s_power, stats.gpu_power_w, " W");
}
