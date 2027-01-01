#include "core/weather.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MAX_AGE_MS   (60 * 60 * 1000)   /**< App gửi lại mỗi 15 phút, quá mức này là dữ liệu đã cũ */

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ các biến bên dưới
static weather_t s_weather = {.state = WEATHER_NONE};
static TickType_t s_received_tick;
static uint32_t s_revision;

// Gọi khi đang giữ s_lock
static void drop_if_old(void)
{
    const bool is_old = xTaskGetTickCount() - s_received_tick > pdMS_TO_TICKS(MAX_AGE_MS);
    if (is_old && s_weather.state != WEATHER_NONE) {
        s_weather.state = WEATHER_NONE;
        s_revision++;
    }
}

void weather_set(const weather_t *weather)
{
    taskENTER_CRITICAL(&s_lock);
    s_weather = *weather;
    s_received_tick = xTaskGetTickCount();
    s_revision++;
    taskEXIT_CRITICAL(&s_lock);
}

weather_t weather_get(void)
{
    taskENTER_CRITICAL(&s_lock);
    drop_if_old();
    const weather_t weather = s_weather;
    taskEXIT_CRITICAL(&s_lock);
    return weather;
}

uint32_t weather_get_revision(void)
{
    taskENTER_CRITICAL(&s_lock);
    drop_if_old();
    const uint32_t revision = s_revision;
    taskEXIT_CRITICAL(&s_lock);
    return revision;
}
