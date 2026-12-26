#include "core/usb_cdc.h"

#include <stdbool.h>

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tinyusb.h"
#include "tinyusb_cdc_acm.h"
#include "tinyusb_default_config.h"

#define CDC_PORT            TINYUSB_CDC_ACM_0
#define RX_CHUNK_SIZE       256     /**< Số byte tối đa mỗi lần gọi on_rx */
#define RX_TASK_STACK       4096
#define RX_TASK_PRIORITY    5
#define WRITE_STALL_MS      200

static const char *TAG = "usb";

static usb_cdc_rx_cb_t s_on_rx;
static TaskHandle_t s_rx_task;
static bool s_port_open;

/** @brief Ghi log khi box được nối vào hoặc ngắt khỏi PC. */
static void on_device_event(tinyusb_event_t *event, void *arg)
{
    switch (event->id) {
    case TINYUSB_EVENT_ATTACHED:
        ESP_LOGI(TAG, "Connected to PC");
        break;
    case TINYUSB_EVENT_DETACHED:
        ESP_LOGI(TAG, "Disconnected from PC");
        break;
    default:
        break;
    }
}

/** @brief Ghi log khi chương trình trên PC mở hoặc đóng cổng COM. */
static void on_line_state(int itf, cdcacm_event_t *event)
{
    // Chương trình trên PC bật DTR khi mở cổng và tắt khi đóng.
    bool open = event->line_state_changed_data.dtr;

    if (open != s_port_open) {
        s_port_open = open;
        ESP_LOGI(TAG, "Port %s", open ? "opened" : "closed");
    }
}

/** @brief Báo cho task nhận biết có dữ liệu mới. */
static void on_rx_ready(int itf, cdcacm_event_t *event)
{
    xTaskNotifyGive(s_rx_task);
}

/**
 * @brief Task đọc dữ liệu từ PC và chuyển cho on_rx.
 *
 * Tách khỏi task của TinyUSB để on_rx được phép blocking mà không làm dừng USB.
 */
static void rx_task(void *arg)
{
    static uint8_t buf[RX_CHUNK_SIZE];

    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        size_t len = 0;
        while (tinyusb_cdcacm_read(CDC_PORT, buf, sizeof(buf), &len) == ESP_OK && len > 0) {
            s_on_rx(buf, len);
        }
    }
}

esp_err_t usb_cdc_init(usb_cdc_rx_cb_t on_rx)
{
    ESP_RETURN_ON_FALSE(on_rx != NULL, ESP_ERR_INVALID_ARG, TAG, "on_rx is NULL");
    s_on_rx = on_rx;

    // Tạo task trước khi bật USB, vì on_rx_ready cần s_rx_task ngay khi có dữ liệu.
    BaseType_t created = xTaskCreate(rx_task, "usb_rx", RX_TASK_STACK, NULL, RX_TASK_PRIORITY, &s_rx_task);
    ESP_RETURN_ON_FALSE(created == pdPASS, ESP_ERR_NO_MEM, TAG, "Cannot create RX task");

    const tinyusb_config_t usb_cfg = TINYUSB_DEFAULT_CONFIG(on_device_event);
    ESP_RETURN_ON_ERROR(tinyusb_driver_install(&usb_cfg), TAG, "Cannot start TinyUSB");

    // CDC chỉ khởi tạo được sau khi đã cài driver TinyUSB.
    const tinyusb_config_cdcacm_t cdc_cfg = {
        .cdc_port = CDC_PORT,
        .callback_rx = on_rx_ready,
        .callback_line_state_changed = on_line_state,
    };
    ESP_RETURN_ON_ERROR(tinyusb_cdcacm_init(&cdc_cfg), TAG, "Cannot start CDC");

    ESP_LOGI(TAG, "CDC ready");
    return ESP_OK;
}

esp_err_t usb_cdc_write(const uint8_t *data, size_t len)
{
    TickType_t last_progress = xTaskGetTickCount();

    while (len > 0) {
        size_t queued = tinyusb_cdcacm_write_queue(CDC_PORT, data, len);
        tinyusb_cdcacm_write_flush(CDC_PORT, 0);

        if (queued > 0) {
            data += queued;
            len -= queued;
            last_progress = xTaskGetTickCount();
        } else if (xTaskGetTickCount() - last_progress > pdMS_TO_TICKS(WRITE_STALL_MS)) {
            ESP_LOGW(TAG, "PC is not reading, dropped %u bytes", (unsigned)len);
            return ESP_ERR_TIMEOUT;
        } else {
            // Bộ đệm đầy: nhường CPU 1 tick để TinyUSB kịp gửi bớt.
            vTaskDelay(1);
        }
    }

    return ESP_OK;
}
