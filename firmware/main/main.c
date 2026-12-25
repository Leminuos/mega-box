#include "esp_log.h"

#include "core/sys_info.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "Mega Box firmware started");
    sys_info_log();
}
