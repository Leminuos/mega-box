#include "core/macro_icons.h"

#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "esp_check.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

#include "core/macro_keys.h"

#define PARTITION_NAME   "icons"
#define NVS_NAMESPACE    "icons"
#define KEY_FORMAT       "%08" PRIx32   /**< Khóa của mỗi biểu tượng là mã viết dạng hex */
#define REMOVE_MAX       16   /**< Số biểu tượng xóa nhiều nhất mỗi lần hết chỗ, để không giữ task quá lâu */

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

static size_t find_unused(char (*out_keys)[NVS_KEY_NAME_MAX_SIZE])
{
    size_t count = 0;
    nvs_iterator_t it = NULL;
    esp_err_t err = nvs_entry_find_in_handle(s_nvs, NVS_TYPE_BLOB, &it);
    while (err == ESP_OK && count < REMOVE_MAX) {
        nvs_entry_info_t info;
        uint32_t id;
        nvs_entry_info(it, &info);
        if (sscanf(info.key, "%" SCNx32, &id) != 1 || !macro_keys_use_icon(id)) {
            strcpy(out_keys[count++], info.key);
        }
        err = nvs_entry_next(&it);
    }
    nvs_release_iterator(it);
    return count;
}

static esp_err_t remove_unused(void)
{
    // Tìm xong mới xóa, vì xóa làm iterator không còn đúng
    char keys[REMOVE_MAX][NVS_KEY_NAME_MAX_SIZE];
    const size_t count = find_unused(keys);
    for (size_t i = 0; i < count; i++) {
        ESP_RETURN_ON_ERROR(nvs_erase_key(s_nvs, keys[i]), TAG, "Cannot remove icon %s", keys[i]);
    }
    ESP_LOGI(TAG, "Removed %u unused icons", (unsigned)count);
    return ESP_OK;
}

esp_err_t macro_icons_save(uint32_t id, const uint8_t *pixels)
{
    char key[NVS_KEY_NAME_MAX_SIZE];
    get_key(id, key);

    esp_err_t err = nvs_set_blob(s_nvs, key, pixels, MACRO_ICON_BYTES);
    if (err == ESP_ERR_NVS_NOT_ENOUGH_SPACE) {
        ESP_RETURN_ON_ERROR(remove_unused(), TAG, "Cannot make room for icon %s", key);
        err = nvs_set_blob(s_nvs, key, pixels, MACRO_ICON_BYTES);
    }
    ESP_RETURN_ON_ERROR(err, TAG, "Cannot save icon %s", key);
    ESP_RETURN_ON_ERROR(nvs_commit(s_nvs), TAG, "Cannot commit icon %s", key);
    atomic_fetch_add(&s_revision, 1);
    ESP_LOGI(TAG, "Saved %s", key);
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
