#include "core/sys_info.h"

#include <inttypes.h>
#include <stdint.h>

#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_err.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_image_format.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"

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

static uint32_t read_firmware_size(void)
{
    const esp_partition_t *partition = esp_ota_get_running_partition();
    const esp_partition_pos_t position = {.offset = partition->address, .size = partition->size};
    esp_image_metadata_t image;

    esp_err_t err = esp_image_get_metadata(&position, &image);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Cannot read firmware size (%s)", esp_err_to_name(err));
        return 0;
    }
    return image.image_len;
}

void sys_info_get_stats(sys_stats_t *out_stats)
{
    static uint32_t s_firmware_size;
    static uint32_t s_flash_size;
    if (s_flash_size == 0) {
        s_firmware_size = read_firmware_size();
        ESP_ERROR_CHECK(esp_flash_get_size(NULL, &s_flash_size));
    }

    const size_t ram_total = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    const size_t ram_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);

    *out_stats = (sys_stats_t){
        .ram_used_kb = (ram_total - ram_free) / BYTES_PER_KB,
        .ram_total_kb = ram_total / BYTES_PER_KB,
        .flash_used_kb = s_firmware_size / BYTES_PER_KB,
        .flash_total_kb = s_flash_size / BYTES_PER_KB,
        .uptime_s = esp_timer_get_time() / 1000000,
    };
}
