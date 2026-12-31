#include "core/macro_keys.h"

#include <stdlib.h>
#include <string.h>

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "nvs.h"

#define NVS_NAMESPACE   "macro"
#define KEY_KEYS        "keys"
#define PAGE_SIZE       (MACRO_SLOT_COUNT * sizeof(macro_key_t))   /**< Số byte một trang chiếm trong NVS */

static const char *TAG = "macro_keys";

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;   // Bảo vệ s_current, s_saved và s_revision
static macro_layout_t s_current = {.page_count = 1};
static macro_layout_t s_saved = {.page_count = 1};   // Bộ phím nằm trong NVS hoặc đang chờ ghi vào đó
static uint32_t s_revision;
static nvs_handle_t s_nvs;

static esp_err_t read_saved(void)
{
    size_t size = sizeof(s_saved.keys);
    const esp_err_t err = nvs_get_blob(s_nvs, KEY_KEYS, s_saved.keys, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) return ESP_OK;
    ESP_RETURN_ON_ERROR(err, TAG, "Cannot read keys");

    const bool is_whole_pages = size > 0 && size % PAGE_SIZE == 0;
    ESP_RETURN_ON_FALSE(is_whole_pages, ESP_ERR_INVALID_SIZE, TAG, "Saved keys have another format");

    s_saved.page_count = size / PAGE_SIZE;
    for (size_t i = 0; i < MACRO_KEY_MAX; i++) {
        s_saved.keys[i].name[MACRO_NAME_MAX_LEN] = '\0';
    }
    ESP_LOGI(TAG, "Loaded %u pages", s_saved.page_count);
    return ESP_OK;
}

esp_err_t macro_keys_init(void)
{
    ESP_RETURN_ON_ERROR(nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs), TAG, "Cannot open NVS");

    const esp_err_t err = read_saved();
    if (err != ESP_OK) {
        memset(&s_saved, 0, sizeof(s_saved));
        s_saved.page_count = 1;
        return err;
    }
    s_current = s_saved;
    return ESP_OK;
}

void macro_keys_set(const macro_layout_t *layout, bool needs_save)
{
    taskENTER_CRITICAL(&s_lock);
    // App gửi lại bộ cũ mỗi lần kết nối, không đổi gì thì màn không cần dựng lại
    if (memcmp(&s_current, layout, sizeof(s_current)) != 0) {
        memcpy(&s_current, layout, sizeof(s_current));
        s_revision++;
    }
    if (needs_save) {
        memcpy(&s_saved, layout, sizeof(s_saved));
    }
    taskEXIT_CRITICAL(&s_lock);
}

uint8_t macro_keys_get_page_count(void)
{
    taskENTER_CRITICAL(&s_lock);
    const uint8_t page_count = s_current.page_count;
    taskEXIT_CRITICAL(&s_lock);
    return page_count;
}

void macro_keys_get(size_t index, macro_key_t *out_key)
{
    taskENTER_CRITICAL(&s_lock);
    *out_key = s_current.keys[index];
    taskEXIT_CRITICAL(&s_lock);
}

static bool has_icon(const macro_layout_t *layout, uint32_t icon_id)
{
    for (size_t i = 0; i < MACRO_KEY_MAX; i++) {
        if (layout->keys[i].is_used && layout->keys[i].icon_id == icon_id) return true;
    }
    return false;
}

bool macro_keys_use_icon(uint32_t icon_id)
{
    taskENTER_CRITICAL(&s_lock);
    const bool is_used = has_icon(&s_current, icon_id) || has_icon(&s_saved, icon_id);
    taskEXIT_CRITICAL(&s_lock);
    return is_used;
}

static esp_err_t write_keys(const macro_layout_t *layout)
{
    const size_t size = layout->page_count * PAGE_SIZE;
    ESP_RETURN_ON_ERROR(nvs_set_blob(s_nvs, KEY_KEYS, layout->keys, size), TAG, "Cannot save keys");
    ESP_RETURN_ON_ERROR(nvs_commit(s_nvs), TAG, "Cannot commit keys");
    ESP_LOGI(TAG, "Saved %u pages", layout->page_count);
    return ESP_OK;
}

esp_err_t macro_keys_save(void)
{
    // Chép ra trước vì không được ghi flash trong critical section, và stack của task không đủ chỗ
    macro_layout_t *layout = malloc(sizeof(*layout));
    ESP_RETURN_ON_FALSE(layout != NULL, ESP_ERR_NO_MEM, TAG, "Not enough memory to save keys");

    taskENTER_CRITICAL(&s_lock);
    memcpy(layout, &s_saved, sizeof(*layout));
    taskEXIT_CRITICAL(&s_lock);

    const esp_err_t err = write_keys(layout);
    free(layout);
    return err;
}

uint32_t macro_keys_get_revision(void)
{
    taskENTER_CRITICAL(&s_lock);
    const uint32_t revision = s_revision;
    taskEXIT_CRITICAL(&s_lock);
    return revision;
}
