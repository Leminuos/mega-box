#include "core/pc_stats.h"

#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MAX_MISSED_INTERVALS  3   /**< Quá số chu kỳ này không có số mới thì coi như app ngừng gửi */

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ mọi biến bên dưới
static uint8_t s_interval_s;
static uint32_t s_ram_total_mb;
static uint8_t s_cpu_percent;
static uint32_t s_ram_used_mb;
static TickType_t s_update_tick;
static bool s_has_stats;

void pc_stats_set_info(uint8_t interval_s, uint32_t ram_total_mb)
{
    taskENTER_CRITICAL(&s_lock);
    s_interval_s = interval_s;
    s_ram_total_mb = ram_total_mb;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_update(uint8_t cpu_percent, uint32_t ram_used_mb)
{
    const TickType_t now = xTaskGetTickCount();

    taskENTER_CRITICAL(&s_lock);
    s_cpu_percent = cpu_percent;
    s_ram_used_mb = ram_used_mb;
    s_update_tick = now;
    s_has_stats = true;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_clear(void)
{
    taskENTER_CRITICAL(&s_lock);
    s_has_stats = false;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_get(pc_stats_t *out_stats)
{
    *out_stats = (pc_stats_t){-1, -1, -1};

    taskENTER_CRITICAL(&s_lock);
    const TickType_t max_age = pdMS_TO_TICKS(s_interval_s * MAX_MISSED_INTERVALS * 1000);
    if (s_has_stats && xTaskGetTickCount() - s_update_tick > max_age) {
        s_has_stats = false;
    }
    if (s_has_stats && s_cpu_percent <= 100) {
        out_stats->cpu_percent = s_cpu_percent;
    }
    if (s_has_stats && s_ram_total_mb > 0 && s_ram_used_mb <= s_ram_total_mb) {
        out_stats->ram_used_mb = s_ram_used_mb;
        out_stats->ram_total_mb = s_ram_total_mb;
    }
    taskEXIT_CRITICAL(&s_lock);
}
