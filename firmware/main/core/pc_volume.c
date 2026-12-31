#include "core/pc_volume.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ s_volume
static pc_volume_t s_volume;

void pc_volume_set(const pc_volume_t *volume)
{
    taskENTER_CRITICAL(&s_lock);
    s_volume = *volume;
    taskEXIT_CRITICAL(&s_lock);
}

void pc_volume_clear(void)
{
    const pc_volume_t unknown = {.is_known = false};
    pc_volume_set(&unknown);
}

pc_volume_t pc_volume_get(void)
{
    taskENTER_CRITICAL(&s_lock);
    const pc_volume_t volume = s_volume;
    taskEXIT_CRITICAL(&s_lock);
    return volume;
}
