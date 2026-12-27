#include "core/settings.h"

#include "esp_check.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

#define NVS_NAMESPACE     "settings"
#define KEY_BRIGHTNESS    "brightness"
#define KEY_AUTO_DIM      "auto_dim"
#define KEY_DIM_AFTER     "dim_after"

static const char *TAG = "settings";

static settings_t s_settings = {
    .brightness = 70,
    .auto_dim = true,
    .dim_after_s = 30,
};
static nvs_handle_t s_nvs;

static esp_err_t init_flash(void)
{
    esp_err_t err = nvs_flash_init();

    // Vùng NVS đầy hoặc do phiên bản ESP-IDF khác ghi thì không đọc được nữa, phải xóa để dùng lại
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS unusable (%s), erasing", esp_err_to_name(err));
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "Cannot erase NVS");
        err = nvs_flash_init();
    }
    return err;
}

static void load(void)
{
    uint8_t brightness = s_settings.brightness;
    uint8_t auto_dim = s_settings.auto_dim;

    nvs_get_u8(s_nvs, KEY_BRIGHTNESS, &brightness);
    nvs_get_u8(s_nvs, KEY_AUTO_DIM, &auto_dim);
    nvs_get_u16(s_nvs, KEY_DIM_AFTER, &s_settings.dim_after_s);

    if (brightness <= 100) {
        s_settings.brightness = brightness;
    }
    s_settings.auto_dim = auto_dim != 0;
}

esp_err_t settings_init(void)
{
    ESP_RETURN_ON_ERROR(init_flash(), TAG, "NVS init failed");
    ESP_RETURN_ON_ERROR(nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs), TAG, "Cannot open NVS");
    load();
    ESP_LOGI(TAG, "Loaded: brightness %u%%, auto dim %s, dim after %u s", s_settings.brightness,
             s_settings.auto_dim ? "on" : "off", s_settings.dim_after_s);
    return ESP_OK;
}

const settings_t *settings_get(void)
{
    return &s_settings;
}

esp_err_t settings_save(const settings_t *settings)
{
    s_settings = *settings;

    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_BRIGHTNESS, s_settings.brightness), TAG, "Cannot save brightness");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_AUTO_DIM, s_settings.auto_dim), TAG, "Cannot save auto dim");
    ESP_RETURN_ON_ERROR(nvs_set_u16(s_nvs, KEY_DIM_AFTER, s_settings.dim_after_s), TAG, "Cannot save dim time");
    ESP_RETURN_ON_ERROR(nvs_commit(s_nvs), TAG, "Cannot commit settings");
    ESP_LOGI(TAG, "Saved: brightness %u%%, auto dim %s, dim after %u s", s_settings.brightness,
             s_settings.auto_dim ? "on" : "off", s_settings.dim_after_s);
    return ESP_OK;
}
