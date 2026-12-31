#include "core/pc_stats.h"

#include <stdbool.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MAX_MISSED_INTERVALS  3   /**< Quá số chu kỳ này không có số mới thì coi như app ngừng gửi */

/**
 * @brief Các số đo gần nhất của một loại số liệu, ghi vòng tròn
 */
typedef struct {
    int32_t values[PC_STATS_HISTORY];   /**< Các số đo */
    size_t count;                       /**< Số lượng đang có */
    size_t next;                        /**< Vị trí ghi tiếp theo */
} history_t;

static const pc_stats_t s_unknown_stats = {
    .uptime_s = PC_STATS_UNKNOWN,
    .cpu_percent = PC_STATS_UNKNOWN,
    .cpu_temp = PC_STATS_UNKNOWN,
    .cpu_mhz = PC_STATS_UNKNOWN,
    .gpu_percent = PC_STATS_UNKNOWN,
    .gpu_temp = PC_STATS_UNKNOWN,
    .gpu_power_w = PC_STATS_UNKNOWN,
    .vram_used_mb = PC_STATS_UNKNOWN,
    .ram_used_mb = PC_STATS_UNKNOWN,
    .ram_total_mb = PC_STATS_UNKNOWN,
    .net_down = PC_STATS_UNKNOWN,
    .net_up = PC_STATS_UNKNOWN,
    .net_down_peak = PC_STATS_UNKNOWN,
    .ping_ms = PC_STATS_UNKNOWN,
    .loss_percent = PC_STATS_UNKNOWN,
};

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ mọi biến bên dưới
static pc_info_t s_info = {.parts = PC_PARTS_ALL};
static TickType_t s_info_tick;
static pc_disk_t s_disks[PC_DISKS_MAX];
static size_t s_disk_count;
static pc_stats_t s_stats;
static history_t s_histories[PC_METRIC_COUNT];
static TickType_t s_update_tick;
static bool s_has_stats;
static uint32_t s_revision;

static void add_sample(pc_metric_t metric, int32_t value)
{
    history_t *history = &s_histories[metric];
    history->values[history->next] = value;
    history->next = (history->next + 1) % PC_STATS_HISTORY;
    if (history->count < PC_STATS_HISTORY) {
        history->count++;
    }
}

static int32_t find_peak(pc_metric_t metric)
{
    const history_t *history = &s_histories[metric];
    int32_t peak = PC_STATS_UNKNOWN;
    for (size_t i = 0; i < history->count; i++) {
        if (history->values[i] > peak) {
            peak = history->values[i];
        }
    }
    return peak;
}

static int32_t get_uptime(void)
{
    if (s_info.uptime_s == 0) return PC_STATS_UNKNOWN;

    const uint32_t uptime_s = s_info.uptime_s + (xTaskGetTickCount() - s_info_tick) / configTICK_RATE_HZ;
    return uptime_s <= INT32_MAX ? (int32_t)uptime_s : INT32_MAX;
}

static void clear_stats(void)
{
    if (!s_has_stats) return;

    s_has_stats = false;
    memset(s_histories, 0, sizeof(s_histories));
    s_revision++;
}

static void clear_if_expired(void)
{
    const TickType_t max_age = pdMS_TO_TICKS(s_info.interval_s * MAX_MISSED_INTERVALS * 1000);
    if (xTaskGetTickCount() - s_update_tick > max_age) {
        clear_stats();
    }
}

void pc_stats_set_info(const pc_info_t *info)
{
    taskENTER_CRITICAL(&s_lock);
    if (info->interval_s != s_info.interval_s) {
        memset(s_histories, 0, sizeof(s_histories));
    }
    s_info = *info;
    s_info_tick = xTaskGetTickCount();
    s_revision++;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_get_info(pc_info_t *out_info)
{
    taskENTER_CRITICAL(&s_lock);
    *out_info = s_info;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_update(const pc_stats_t *stats)
{
    taskENTER_CRITICAL(&s_lock);
    s_stats = *stats;
    add_sample(PC_METRIC_CPU, stats->cpu_percent);
    add_sample(PC_METRIC_GPU, stats->gpu_percent);
    add_sample(PC_METRIC_NET_DOWN, stats->net_down);
    add_sample(PC_METRIC_NET_UP, stats->net_up);
    s_stats.uptime_s = get_uptime();
    s_stats.net_down_peak = find_peak(PC_METRIC_NET_DOWN);

    const bool is_total_known = s_info.ram_total_mb > 0 && s_info.ram_total_mb <= INT32_MAX;
    const int32_t ram_total_mb = is_total_known ? (int32_t)s_info.ram_total_mb : PC_STATS_UNKNOWN;
    // Chưa biết dung lượng thì ram_total_mb là số âm nên vế sau cũng sai
    const bool is_ram_valid = stats->ram_used_mb >= 0 && stats->ram_used_mb <= ram_total_mb;
    s_stats.ram_used_mb = is_ram_valid ? stats->ram_used_mb : PC_STATS_UNKNOWN;
    s_stats.ram_total_mb = is_ram_valid ? ram_total_mb : PC_STATS_UNKNOWN;

    s_update_tick = xTaskGetTickCount();
    s_has_stats = true;
    s_revision++;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_set_disks(const pc_disk_t *disks, size_t count)
{
    taskENTER_CRITICAL(&s_lock);
    memcpy(s_disks, disks, count * sizeof(disks[0]));
    s_disk_count = count;
    s_revision++;
    taskEXIT_CRITICAL(&s_lock);
}

size_t pc_stats_get_disks(pc_disk_t *out_disks)
{
    taskENTER_CRITICAL(&s_lock);
    clear_if_expired();
    const size_t count = s_has_stats ? s_disk_count : 0;
    memcpy(out_disks, s_disks, count * sizeof(s_disks[0]));
    taskEXIT_CRITICAL(&s_lock);
    return count;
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
    clear_if_expired();
    *out_stats = s_has_stats ? s_stats : s_unknown_stats;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_stats_get_history(pc_metric_t metric, int32_t *out_values)
{
    const history_t *history = &s_histories[metric];

    taskENTER_CRITICAL(&s_lock);
    const size_t missing = PC_STATS_HISTORY - history->count;
    for (size_t i = 0; i < PC_STATS_HISTORY; i++) {
        // Khi đã đủ số thì vị trí ghi tiếp theo cũng là số cũ nhất
        const size_t index = (history->next + i) % PC_STATS_HISTORY;
        out_values[i] = i < missing ? PC_STATS_UNKNOWN : history->values[index];
    }
    taskEXIT_CRITICAL(&s_lock);
}

uint32_t pc_stats_get_revision(void)
{
    taskENTER_CRITICAL(&s_lock);
    clear_if_expired();
    const uint32_t revision = s_revision;
    taskEXIT_CRITICAL(&s_lock);
    return revision;
}
