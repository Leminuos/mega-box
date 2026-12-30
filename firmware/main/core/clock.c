#include "core/clock.h"

#include <sys/time.h>

#include "esp_log.h"

static const char *TAG = "clock";

static volatile bool s_is_set;
static volatile int16_t s_offset_min;

void clock_set(uint32_t utc_s, int16_t offset_min)
{
    const struct timeval now = {.tv_sec = utc_s};
    settimeofday(&now, NULL);
    s_offset_min = offset_min;
    s_is_set = true;

    struct tm local;
    clock_get(&local);
    ESP_LOGI(
        TAG,
        "Set to %04d-%02d-%02d %02d:%02d:%02d, UTC offset %d min",
        local.tm_year + 1900,
        local.tm_mon + 1,
        local.tm_mday,
        local.tm_hour,
        local.tm_min,
        local.tm_sec,
        offset_min
    );
}

bool clock_get(struct tm *out_time)
{
    if (!s_is_set) return false;

    const time_t local_s = time(NULL) + s_offset_min * 60;
    gmtime_r(&local_s, out_time);
    return true;
}
