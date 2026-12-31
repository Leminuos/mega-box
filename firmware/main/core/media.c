#include "core/media.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MS_PER_S   1000

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ mọi biến bên dưới
static media_t s_media;
static uint32_t s_revision;
static TickType_t s_position_tick;   // Lúc nhận s_media.position_s

void media_set(const media_t *media)
{
    taskENTER_CRITICAL(&s_lock);
    s_media = *media;
    s_position_tick = xTaskGetTickCount();
    s_revision++;
    taskEXIT_CRITICAL(&s_lock);
}

void media_clear(void)
{
    static const media_t no_media = {.state = MEDIA_NONE};
    media_set(&no_media);
}

void media_set_position(uint32_t position_s)
{
    taskENTER_CRITICAL(&s_lock);
    s_media.position_s = position_s;
    s_position_tick = xTaskGetTickCount();
    taskEXIT_CRITICAL(&s_lock);
}

void media_get(media_t *out_media)
{
    taskENTER_CRITICAL(&s_lock);
    *out_media = s_media;
    const TickType_t elapsed = xTaskGetTickCount() - s_position_tick;
    taskEXIT_CRITICAL(&s_lock);

    if (out_media->state == MEDIA_PLAYING) {
        out_media->position_s += pdTICKS_TO_MS(elapsed) / MS_PER_S;
    }
    if (out_media->position_s > out_media->duration_s) {
        out_media->position_s = out_media->duration_s;
    }
}

uint32_t media_get_revision(void)
{
    taskENTER_CRITICAL(&s_lock);
    const uint32_t revision = s_revision;
    taskEXIT_CRITICAL(&s_lock);
    return revision;
}
