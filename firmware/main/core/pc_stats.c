#include "core/pc_stats.h"

#include <stdbool.h>
#include <stddef.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MAX_MISSED_INTERVALS  3    /**< Quá số chu kỳ này không có số mới thì coi như app ngừng gửi */
#define HISTORY_SIZE          60   /**< Số lần đo dùng để tìm tốc độ cao nhất */

static const pc_stats_t s_unknown_stats = {
    .cpu_percent = PC_STATS_UNKNOWN,
    .cpu_temp = PC_STATS_UNKNOWN,
    .gpu_percent = PC_STATS_UNKNOWN,
    .gpu_temp = PC_STATS_UNKNOWN,
    .ram_used_mb = PC_STATS_UNKNOWN,
    .ram_total_mb = PC_STATS_UNKNOWN,
    .net_down = PC_STATS_UNKNOWN,
    .net_up = PC_STATS_UNKNOWN,
    .net_down_peak = PC_STATS_UNKNOWN,
};

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ mọi biến bên dưới
static uint8_t s_interval_s;
static int32_t s_ram_total_mb = PC_STATS_UNKNOWN;
static pc_stats_t s_stats;
static TickType_t s_update_tick;
static bool s_has_stats;
static int32_t s_net_history[HISTORY_SIZE];
static size_t s_net_count;
static size_t s_net_next;

static void clear_stats(void)
{
    s_has_stats = false;
    s_net_count = 0;
    s_net_next = 0;
}

static void add_net_sample(int32_t net_down)
{
    s_net_history[s_net_next] = net_down;
    s_net_next = (s_net_next + 1) % HISTORY_SIZE;
    if (s_net_count < HISTORY_SIZE) {
        s_net_count++;
    }
}

static int32_t find_net_peak(void)
{
    int32_t peak = PC_STATS_UNKNOWN;
    for (size_t i = 0; i < s_net_count; i++) {
        if (s_net_history[i] > peak) {
            peak = s_net_history[i];
        }
    }
    return peak;
}

void pc_stats_set_info(uint8_t interval_s, uint32_t ram_total_mb)
{
    const bool is_total_known = ram_total_mb > 0 && ram_total_mb <= INT32_MAX;

    taskENTER_CRITICAL(&s_lock);
    s_interval_s = interval_s;
    s_ram_total_mb = is_total_known ? (int32_t)ram_total_mb : PC_STATS_UNKNOWN;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_update(const pc_stats_t *stats)
{
    taskENTER_CRITICAL(&s_lock);
    s_stats = *stats;
    add_net_sample(stats->net_down);
    s_stats.net_down_peak = find_net_peak();

    // Chưa biết dung lượng thì s_ram_total_mb là số âm nên vế sau cũng sai
    const bool is_ram_valid = (stats->ram_used_mb >= 0) && (stats->ram_used_mb <= s_ram_total_mb);
    s_stats.ram_used_mb = is_ram_valid ? stats->ram_used_mb : PC_STATS_UNKNOWN;
    s_stats.ram_total_mb = is_ram_valid ? s_ram_total_mb : PC_STATS_UNKNOWN;

    s_update_tick = xTaskGetTickCount();
    s_has_stats = true;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_clear(void)
{
    taskENTER_CRITICAL(&s_lock);
    clear_stats();
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_get(pc_stats_t *out_stats)
{
    taskENTER_CRITICAL(&s_lock);
    const TickType_t max_age = pdMS_TO_TICKS(s_interval_s * MAX_MISSED_INTERVALS * 1000);
    const bool is_expired = xTaskGetTickCount() - s_update_tick > max_age;
    if (s_has_stats && is_expired) {
        clear_stats();
    }
    *out_stats = s_has_stats ? s_stats : s_unknown_stats;
    taskEXIT_CRITICAL(&s_lock);
}
