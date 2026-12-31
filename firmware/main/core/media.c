#include "core/media.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ mọi biến bên dưới
static media_t s_media;
static uint32_t s_revision;

void media_set(const media_t *media)
{
    taskENTER_CRITICAL(&s_lock);
    s_media = *media;
    s_revision++;
    taskEXIT_CRITICAL(&s_lock);
}

void media_clear(void)
{
    static const media_t no_media = {.state = MEDIA_NONE};
    media_set(&no_media);
}

void media_get(media_t *out_media)
{
    taskENTER_CRITICAL(&s_lock);
    *out_media = s_media;
    taskEXIT_CRITICAL(&s_lock);
}

uint32_t media_get_revision(void)
{
    taskENTER_CRITICAL(&s_lock);
    const uint32_t revision = s_revision;
    taskEXIT_CRITICAL(&s_lock);
    return revision;
}
