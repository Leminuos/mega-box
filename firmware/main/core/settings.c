#include "core/settings.h"

#include "esp_check.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

#define NVS_NAMESPACE     "settings"
#define KEY_BRIGHTNESS    "brightness"
#define KEY_AUTO_DIM      "auto_dim"
#define KEY_DIM_AFTER     "dim_after"
#define KEY_VOLUME        "volume"
#define KEY_STARTUP       "startup_sound"
#define KEY_TOUCH_SOUND   "touch_sound"
#define KEY_MUTED         "muted"
#define KEY_SILENT        "silent"
#define KEY_CHIME         "notify_chime"
#define KEY_DOCK_HINT     "dock_hint_done"
#define KEY_PANEL_HINT    "panel_hint_done"

static const char *TAG = "settings";

static settings_t s_settings = {
    .brightness = 70,
    .auto_dim = true,
    .dim_after_s = 30,
    .speaker_volume = 70,
    .startup_sound = true,
    .touch_sound = true,
    .notification_chime = CHIME_TING,
};
static nvs_handle_t s_nvs;
static settings_saved_cb_t s_on_saved;

static void log_settings(const char *action)
{
    ESP_LOGI(TAG, "%s:", action);
    ESP_LOGI(TAG, "  brightness:    %u%%", s_settings.brightness);
    ESP_LOGI(TAG, "  auto dim:      %d", s_settings.auto_dim);
    ESP_LOGI(TAG, "  dim after:     %u s", s_settings.dim_after_s);
    ESP_LOGI(TAG, "  volume:        %u%%", s_settings.speaker_volume);
    ESP_LOGI(TAG, "  startup sound: %d", s_settings.startup_sound);
    ESP_LOGI(TAG, "  touch sound:   %d", s_settings.touch_sound);
    ESP_LOGI(TAG, "  muted:         %d", s_settings.muted);
    ESP_LOGI(TAG, "  silent:        %d", s_settings.silent);
    ESP_LOGI(TAG, "  chime:         %d", s_settings.notification_chime);
    ESP_LOGI(TAG, "  dock hint:     %d", s_settings.dock_hint_done);
    ESP_LOGI(TAG, "  panel hint:    %d", s_settings.panel_hint_done);
}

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
    uint8_t volume = s_settings.speaker_volume;
    uint8_t startup_sound = s_settings.startup_sound;
    uint8_t touch_sound = s_settings.touch_sound;
    uint8_t muted = s_settings.muted;
    uint8_t silent = s_settings.silent;
    uint8_t chime = s_settings.notification_chime;
    uint8_t dock_hint_done = s_settings.dock_hint_done;
    uint8_t panel_hint_done = s_settings.panel_hint_done;

    nvs_get_u8(s_nvs, KEY_BRIGHTNESS, &brightness);
    nvs_get_u8(s_nvs, KEY_AUTO_DIM, &auto_dim);
    nvs_get_u16(s_nvs, KEY_DIM_AFTER, &s_settings.dim_after_s);
    nvs_get_u8(s_nvs, KEY_VOLUME, &volume);
    nvs_get_u8(s_nvs, KEY_STARTUP, &startup_sound);
    nvs_get_u8(s_nvs, KEY_TOUCH_SOUND, &touch_sound);
    nvs_get_u8(s_nvs, KEY_MUTED, &muted);
    nvs_get_u8(s_nvs, KEY_SILENT, &silent);
    nvs_get_u8(s_nvs, KEY_CHIME, &chime);
    nvs_get_u8(s_nvs, KEY_DOCK_HINT, &dock_hint_done);
    nvs_get_u8(s_nvs, KEY_PANEL_HINT, &panel_hint_done);

    if (brightness <= 100) {
        s_settings.brightness = brightness;
    }
    s_settings.auto_dim = auto_dim != 0;
    if (volume <= 100) {
        s_settings.speaker_volume = volume;
    }
    s_settings.startup_sound = startup_sound != 0;
    s_settings.touch_sound = touch_sound != 0;
    s_settings.muted = muted != 0;
    s_settings.silent = silent != 0;
    if (chime < CHIME_COUNT) {
        s_settings.notification_chime = chime;
    }
    s_settings.dock_hint_done = dock_hint_done != 0;
    s_settings.panel_hint_done = panel_hint_done != 0;
}

esp_err_t settings_init(void)
{
    ESP_RETURN_ON_ERROR(init_flash(), TAG, "NVS init failed");
    ESP_RETURN_ON_ERROR(nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs), TAG, "Cannot open NVS");
    load();
    log_settings("Loaded");
    return ESP_OK;
}

const settings_t *settings_get(void)
{
    return &s_settings;
}

static esp_err_t store(void)
{
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_BRIGHTNESS, s_settings.brightness), TAG, "Cannot save brightness");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_AUTO_DIM, s_settings.auto_dim), TAG, "Cannot save auto dim");
    ESP_RETURN_ON_ERROR(nvs_set_u16(s_nvs, KEY_DIM_AFTER, s_settings.dim_after_s), TAG, "Cannot save dim time");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_VOLUME, s_settings.speaker_volume), TAG, "Cannot save volume");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_STARTUP, s_settings.startup_sound), TAG, "Cannot save startup sound");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_TOUCH_SOUND, s_settings.touch_sound), TAG, "Cannot save touch sound");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_MUTED, s_settings.muted), TAG, "Cannot save muted");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_SILENT, s_settings.silent), TAG, "Cannot save silent");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_CHIME, s_settings.notification_chime), TAG, "Cannot save chime");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_DOCK_HINT, s_settings.dock_hint_done), TAG, "Cannot save dock hint");
    ESP_RETURN_ON_ERROR(nvs_set_u8(s_nvs, KEY_PANEL_HINT, s_settings.panel_hint_done), TAG, "Cannot save panel hint");
    ESP_RETURN_ON_ERROR(nvs_commit(s_nvs), TAG, "Cannot commit settings");
    return ESP_OK;
}

void settings_set_on_saved(settings_saved_cb_t on_saved)
{
    s_on_saved = on_saved;
}

esp_err_t settings_save(const settings_t *settings)
{
    s_settings = *settings;

    const esp_err_t err = store();
    if (err == ESP_OK) {
        log_settings("Saved");
    }
    if (s_on_saved != NULL) s_on_saved();
    return err;
}

esp_err_t settings_erase(void)
{
    ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "Cannot erase NVS");
    ESP_LOGI(TAG, "Erased");
    return ESP_OK;
}
