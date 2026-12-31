#include "core/media_cover.h"

#include <string.h>

#include "esp_check.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "media_cover";

static SemaphoreHandle_t s_mutex;   // Bảo vệ s_id và s_pixels
static uint32_t s_id;               // 0 là chưa có ảnh
static uint8_t *s_pixels;

esp_err_t media_cover_init(void)
{
    static StaticSemaphore_t mutex;
    s_mutex = xSemaphoreCreateMutexStatic(&mutex);
    s_pixels = heap_caps_malloc(MEDIA_COVER_BYTES, MALLOC_CAP_SPIRAM);
    ESP_RETURN_ON_FALSE(s_pixels != NULL, ESP_ERR_NO_MEM, TAG, "Not enough PSRAM for cover");
    return ESP_OK;
}

bool media_cover_has(uint32_t id)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    const bool has_cover = id != 0 && id == s_id;
    xSemaphoreGive(s_mutex);
    return has_cover;
}

bool media_cover_read(uint32_t id, uint8_t *out_pixels)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    const bool has_cover = id != 0 && id == s_id;
    if (has_cover) {
        memcpy(out_pixels, s_pixels, MEDIA_COVER_BYTES);
    }
    xSemaphoreGive(s_mutex);
    return has_cover;
}

esp_err_t media_cover_save(uint32_t id, const uint8_t *pixels)
{
    if (s_pixels == NULL) return ESP_ERR_INVALID_STATE;

    xSemaphoreTake(s_mutex, portMAX_DELAY);
    memcpy(s_pixels, pixels, MEDIA_COVER_BYTES);
    s_id = id;
    xSemaphoreGive(s_mutex);
    return ESP_OK;
}
