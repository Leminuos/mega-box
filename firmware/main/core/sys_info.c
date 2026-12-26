#include "core/sys_info.h"

#include <inttypes.h>
#include <stdint.h>

#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_err.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_system.h"

#if CONFIG_SPIRAM
#include "esp_psram.h"
#endif

#define BYTES_PER_KB 1024
#define BYTES_PER_MB (1024 * 1024)

static const char *TAG = "sys_info";

static const char *reset_reason_name(esp_reset_reason_t reason)
{
    switch (reason) {
    case ESP_RST_POWERON:    return "power on";
    case ESP_RST_SW:         return "software restart";
    case ESP_RST_PANIC:      return "panic";
    case ESP_RST_INT_WDT:    return "interrupt watchdog";
    case ESP_RST_TASK_WDT:   return "task watchdog";
    case ESP_RST_WDT:        return "other watchdog";
    case ESP_RST_BROWNOUT:   return "brownout";
    case ESP_RST_USB:        return "USB";
    case ESP_RST_JTAG:       return "JTAG";
    default:                 return "other";
    }
}

static void log_firmware(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    esp_reset_reason_t reason = esp_reset_reason();

    ESP_LOGI(TAG, "Firmware: v%s, ESP-IDF %s", app->version, app->idf_ver);
    ESP_LOGI(TAG, "Reset reason: %s (%d)", reset_reason_name(reason), (int)reason);
}

static void log_chip(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);

    ESP_LOGI(TAG, "Target: %s", CONFIG_IDF_TARGET);
    // revision có dạng MXX: M là bản chính, XX là bản phụ.
    ESP_LOGI(TAG, "Revision: v%d.%d", chip.revision / 100, chip.revision % 100);
    ESP_LOGI(TAG, "CPU: %d MHz", CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ);

    uint8_t mac[6];
    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) == ESP_OK) {
        ESP_LOGI(TAG, "MAC: %02X:%02X:%02X:%02X:%02X:%02X",
               mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    }
}

static void log_flash(void)
{
    uint32_t size = 0;
    esp_err_t err = esp_flash_get_physical_size(NULL, &size);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Flash: cannot read size (%s)", esp_err_to_name(err));
        return;
    }
    ESP_LOGI(TAG, "Flash: %" PRIu32 " MB", size / BYTES_PER_MB);
}

static void log_ram(void)
{
    ESP_LOGI(TAG, "Internal RAM: %u KB free",
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / BYTES_PER_KB));

    if (!esp_psram_is_initialized()) {
        ESP_LOGE(TAG, "PSRAM: not found");
        return;
    }
    ESP_LOGI(TAG, "PSRAM: %u MB, %u KB free",
             (unsigned)(esp_psram_get_size() / BYTES_PER_MB),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / BYTES_PER_KB));
}

void sys_info_log(void)
{
    log_firmware();
    log_chip();
    log_flash();
    log_ram();
}
