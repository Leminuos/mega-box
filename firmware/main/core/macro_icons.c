#include "core/macro_icons.h"

#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>

#include "esp_check.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

#define PARTITION_NAME   "icons"
#define NVS_NAMESPACE    "icons"
#define KEY_FORMAT       "%08" PRIx32   /**< Khóa của mỗi biểu tượng là mã viết dạng hex */

static const char *TAG = "macro_icons";

static nvs_handle_t s_nvs;
static atomic_uint_fast32_t s_revision;

static esp_err_t init_partition(void)
{
    esp_err_t err = nvs_flash_init_partition(PARTITION_NAME);

    // Vùng này có thể còn dữ liệu cũ từ trước khi chia lại flash
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "Partition unusable (%s), erasing", esp_err_to_name(err));
        ESP_RETURN_ON_ERROR(nvs_flash_erase_partition(PARTITION_NAME), TAG, "Cannot erase partition");
        err = nvs_flash_init_partition(PARTITION_NAME);
    }
    return err;
}

static void get_key(uint32_t id, char out_key[NVS_KEY_NAME_MAX_SIZE])
{
    snprintf(out_key, NVS_KEY_NAME_MAX_SIZE, KEY_FORMAT, id);
}

esp_err_t macro_icons_init(void)
{
    ESP_RETURN_ON_ERROR(init_partition(), TAG, "Partition init failed");

    const esp_err_t err = nvs_open_from_partition(PARTITION_NAME, NVS_NAMESPACE, NVS_READWRITE, &s_nvs);
    ESP_RETURN_ON_ERROR(err, TAG, "Cannot open NVS");
    return ESP_OK;
}

bool macro_icons_has(uint32_t id)
{
    char key[NVS_KEY_NAME_MAX_SIZE];
    size_t size = 0;
    get_key(id, key);
    return nvs_get_blob(s_nvs, key, NULL, &size) == ESP_OK && size == MACRO_ICON_BYTES;
}

bool macro_icons_read(uint32_t id, uint8_t *out_pixels)
{
    char key[NVS_KEY_NAME_MAX_SIZE];
    size_t size = MACRO_ICON_BYTES;
    get_key(id, key);
    return nvs_get_blob(s_nvs, key, out_pixels, &size) == ESP_OK && size == MACRO_ICON_BYTES;
}

esp_err_t macro_icons_save(uint32_t id, const uint8_t *pixels)
{
    char key[NVS_KEY_NAME_MAX_SIZE];
    get_key(id, key);

    ESP_RETURN_ON_ERROR(nvs_set_blob(s_nvs, key, pixels, MACRO_ICON_BYTES), TAG, "Cannot save icon %s", key);
    ESP_RETURN_ON_ERROR(nvs_commit(s_nvs), TAG, "Cannot commit icon %s", key);
    atomic_fetch_add(&s_revision, 1);
    ESP_LOGI(TAG, "Saved %s", key);
    return ESP_OK;
}

static bool is_used(const char *key, const uint32_t *used_ids, size_t count)
{
    uint32_t id;
    if (sscanf(key, "%" SCNx32, &id) != 1) return false;

    for (size_t i = 0; i < count; i++) {
        if (used_ids[i] == id) return true;
    }
    return false;
}

static bool find_unused(const uint32_t *used_ids, size_t count, nvs_entry_info_t *out_info)
{
    bool is_found = false;
    nvs_iterator_t it = NULL;
    esp_err_t err = nvs_entry_find_in_handle(s_nvs, NVS_TYPE_BLOB, &it);
    while (err == ESP_OK && !is_found) {
        nvs_entry_info(it, out_info);
        is_found = !is_used(out_info->key, used_ids, count);
        err = nvs_entry_next(&it);
    }
    nvs_release_iterator(it);
    return is_found;
}

esp_err_t macro_icons_remove_unused(const uint32_t *used_ids, size_t count)
{
    // Xóa làm iterator không còn đúng nên tìm lại từ đầu sau mỗi lần xóa
    nvs_entry_info_t info;
    while (find_unused(used_ids, count, &info)) {
        ESP_RETURN_ON_ERROR(nvs_erase_key(s_nvs, info.key), TAG, "Cannot remove icon %s", info.key);
        ESP_LOGI(TAG, "Removed %s", info.key);
    }
    ESP_RETURN_ON_ERROR(nvs_commit(s_nvs), TAG, "Cannot commit removed icons");
    return ESP_OK;
}

esp_err_t macro_icons_erase(void)
{
    ESP_RETURN_ON_ERROR(nvs_flash_erase_partition(PARTITION_NAME), TAG, "Cannot erase partition");
    return ESP_OK;
}

uint32_t macro_icons_get_revision(void)
{
    return atomic_load(&s_revision);
}
