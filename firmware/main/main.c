#include "esp_err.h"
#include "esp_log.h"

#include "core/sys_info.h"
#include "core/usb_cdc.h"

static const char *TAG = "main";

static void echo(const uint8_t *data, size_t len)
{
    usb_cdc_write(data, len);
}

void app_main(void)
{
    ESP_LOGI(TAG, "Mega Box firmware started");
    sys_info_log();
    ESP_ERROR_CHECK(usb_cdc_init(echo));
}
