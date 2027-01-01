#include "core/notifications.h"

#include <string.h>

#include "esp_check.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "notifications";

static SemaphoreHandle_t s_mutex;   // Bảo vệ mọi biến bên dưới
static notification_t *s_items;     // Mới trước cũ sau
static size_t s_count;
static uint32_t s_read_time_s;
static uint32_t s_revision;

static void remove_at(size_t index)
{
    s_count--;
    memmove(&s_items[index], &s_items[index + 1], (s_count - index) * sizeof(*s_items));
}

static void remove_id(uint32_t id)
{
    for (size_t i = 0; i < s_count; i++) {
        if (s_items[i].id == id) {
            remove_at(i);
            return;
        }
    }
}

static void insert(const notification_t *notification)
{
    size_t index = 0;
    while (index < s_count && s_items[index].utc_s > notification->utc_s) {
        index++;
    }
    if (index == NOTIFICATION_MAX) return;   // Cũ hơn mọi thông báo đang giữ

    if (s_count == NOTIFICATION_MAX) {
        s_count--;
    }
    memmove(&s_items[index + 1], &s_items[index], (s_count - index) * sizeof(*s_items));
    s_items[index] = *notification;
    s_count++;
}

esp_err_t notifications_init(void)
{
    static StaticSemaphore_t mutex;
    s_mutex = xSemaphoreCreateMutexStatic(&mutex);
    s_items = heap_caps_malloc(NOTIFICATION_MAX * sizeof(*s_items), MALLOC_CAP_SPIRAM);
    ESP_RETURN_ON_FALSE(s_items != NULL, ESP_ERR_NO_MEM, TAG, "Not enough PSRAM for notifications");
    return ESP_OK;
}

void notifications_set(const notification_t *notification)
{
    if (s_items == NULL) return;

    xSemaphoreTake(s_mutex, portMAX_DELAY);
    remove_id(notification->id);
    insert(notification);
    s_revision++;
    xSemaphoreGive(s_mutex);
}

void notifications_remove(uint32_t id)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    if (id == NOTIFICATION_ALL) {
        s_count = 0;
    } else {
        remove_id(id);
    }
    s_revision++;
    xSemaphoreGive(s_mutex);
}

bool notifications_get(size_t index, notification_t *out_notification)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    const bool has_item = index < s_count;
    if (has_item) {
        *out_notification = s_items[index];
    }
    xSemaphoreGive(s_mutex);
    return has_item;
}

size_t notifications_count_after(uint32_t utc_s)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    size_t count = 0;
    while (count < s_count && s_items[count].utc_s > utc_s) {
        count++;
    }
    xSemaphoreGive(s_mutex);
    return count;
}

void notifications_mark_read(void)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    if (s_count > 0 && s_items[0].utc_s > s_read_time_s) {
        s_read_time_s = s_items[0].utc_s;
        s_revision++;
    }
    xSemaphoreGive(s_mutex);
}

uint32_t notifications_get_read_time(void)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    const uint32_t read_time_s = s_read_time_s;
    xSemaphoreGive(s_mutex);
    return read_time_s;
}

uint32_t notifications_get_revision(void)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    const uint32_t revision = s_revision;
    xSemaphoreGive(s_mutex);
    return revision;
}
