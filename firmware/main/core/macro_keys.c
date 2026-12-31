#include "core/macro_keys.h"

#include <string.h>

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "nvs.h"

#define NVS_NAMESPACE   "macro"
#define KEY_KEYS        "keys"

static const char *TAG = "macro_keys";

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ s_keys và s_revision
static macro_key_t s_keys[MACRO_SLOT_COUNT];
static uint32_t s_revision;
static nvs_handle_t s_nvs;

esp_err_t macro_keys_init(void)
{
    ESP_RETURN_ON_ERROR(nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs), TAG, "Cannot open NVS");

    macro_key_t keys[MACRO_SLOT_COUNT];
    size_t size = sizeof(keys);
    const esp_err_t err = nvs_get_blob(s_nvs, KEY_KEYS, keys, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) return ESP_OK;
    ESP_RETURN_ON_ERROR(err, TAG, "Cannot read keys");
    ESP_RETURN_ON_FALSE(size == sizeof(keys), ESP_ERR_INVALID_SIZE, TAG, "Saved keys have another format");

    for (size_t i = 0; i < MACRO_SLOT_COUNT; i++) {
        keys[i].name[MACRO_NAME_MAX_LEN] = '\0';
    }
    macro_keys_set(keys);
    ESP_LOGI(TAG, "Loaded");
    return ESP_OK;
}

void macro_keys_set(const macro_key_t *keys)
{
    taskENTER_CRITICAL(&s_lock);
    memcpy(s_keys, keys, sizeof(s_keys));
    s_revision++;
    taskEXIT_CRITICAL(&s_lock);
}

void macro_keys_get(macro_key_t *out_keys)
{
    taskENTER_CRITICAL(&s_lock);
    memcpy(out_keys, s_keys, sizeof(s_keys));
    taskEXIT_CRITICAL(&s_lock);
}

esp_err_t macro_keys_save(void)
{
    macro_key_t keys[MACRO_SLOT_COUNT];
    macro_keys_get(keys);

    ESP_RETURN_ON_ERROR(nvs_set_blob(s_nvs, KEY_KEYS, keys, sizeof(keys)), TAG, "Cannot save keys");
    ESP_RETURN_ON_ERROR(nvs_commit(s_nvs), TAG, "Cannot commit keys");
    ESP_LOGI(TAG, "Saved");
    return ESP_OK;
}

uint32_t macro_keys_get_revision(void)
{
    taskENTER_CRITICAL(&s_lock);
    const uint32_t revision = s_revision;
    taskEXIT_CRITICAL(&s_lock);
    return revision;
}
