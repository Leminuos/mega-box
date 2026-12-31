#include "ui/monitor_gpu.h"

#include <stdint.h>

#include "core/pc_stats.h"
#include "ui/monitor_parts.h"
#include "ui/theme.h"

#define MB_PER_GB       1024

static monitor_load_t s_load;
static lv_obj_t *s_temp;
static lv_obj_t *s_power;

static void show_vram(int32_t used_mb, uint32_t total_mb)
{
    if (used_mb == PC_STATS_UNKNOWN || total_mb == 0) {
        lv_label_set_text(s_load.summary, "VRAM -- GB");
        return;
    }
    const int tenths = ((int64_t)used_mb * 10 + MB_PER_GB / 2) / MB_PER_GB;
    const int total_gb = (total_mb + MB_PER_GB / 2) / MB_PER_GB;
    lv_label_set_text_fmt(s_load.summary, "VRAM %d,%d / %d GB", tenths / 10, tenths % 10, total_gb);
}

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
    monitor_load_show(&s_load, stats.gpu_percent, history);
    show_vram(stats.vram_used_mb, info.vram_total_mb);
    monitor_show_value(s_temp, stats.gpu_temp, "°C");
    monitor_show_value(s_power, stats.gpu_power_w, " W");
}
