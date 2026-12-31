#include "core/usb_cdc.h"

#include <stdbool.h>

#include "esp_check.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/usb_serial_jtag_ll.h"
#include "soc/rtc_cntl_reg.h"
#include "tinyusb.h"
#include "tinyusb_cdc_acm.h"
#include "tinyusb_default_config.h"

#define CDC_PORT            TINYUSB_CDC_ACM_0
#define RX_CHUNK_SIZE       256     /**< Số byte tối đa mỗi lần gọi on_rx */
#define RX_TASK_STACK       4096
#define RX_TASK_PRIORITY    5
#define TICK_PERIOD_MS      100     /**< Chu kỳ gọi on_tick khi không có dữ liệu */
#define WRITE_STALL_MS      200
#define DOWNLOAD_BAUD       1200    /**< PC mở rồi đóng cổng ở tốc độ này (bps) để yêu cầu vào chế độ nạp */
#define PORT_CLOSE_MS       50      /**< Chờ PC đóng cổng hoặc nhận nốt dữ liệu trước khi ngắt USB */
#define USB_DETACH_MS       200     /**< Chờ PC nhận ra USB đã ngắt */

static const char *TAG = "usb";

static usb_cdc_callbacks_t s_callbacks;
static TaskHandle_t s_rx_task;
static bool s_port_open;
static volatile bool s_port_changed;   // Task của TinyUSB đặt, rx_task xóa

/** @brief Ghi nhận cổng vừa mở hoặc đóng, rx_task sẽ gọi on_port_changed. */
static void set_port_open(bool open)
{
    if (open == s_port_open) return;

    s_port_open = open;
    s_port_changed = true;
    ESP_LOGI(TAG, "Port %s", open ? "opened" : "closed");
    xTaskNotifyGive(s_rx_task);
}

/** @brief Ghi log khi box được kết nối hoặc ngắt khỏi PC. */
static void on_device_event(tinyusb_event_t *event, void *arg)
{
    switch (event->id) {
    case TINYUSB_EVENT_ATTACHED:
        ESP_LOGI(TAG, "Connected to PC");
        break;
    case TINYUSB_EVENT_DETACHED:
        ESP_LOGI(TAG, "Disconnected from PC");
        set_port_open(false);
        break;
    default:
        break;
    }
}

/** @brief Ngắt USB và chờ PC nhận ra. */
static void detach(void)
{
    vTaskDelay(pdMS_TO_TICKS(PORT_CLOSE_MS));
    tud_disconnect();
    vTaskDelay(pdMS_TO_TICKS(USB_DETACH_MS));
}

/**
 * @brief Chuyển chân USB từ cổng USB-Serial/JTAG có sẵn của chip sang TinyUSB.
 *
 * Phải ngắt USB trước khi chuyển, nếu không PC có thể vẫn giữ cổng cũ và không thấy cổng của box.
 */
static esp_err_t start_tinyusb(void)
{
    const uint32_t jtag_conf = USB_SERIAL_JTAG.conf0.val;
    const usb_serial_jtag_pull_override_vals_t detached = {.dp_pd = true, .dm_pd = true};
    usb_serial_jtag_ll_phy_enable_pull_override(&detached);
    vTaskDelay(pdMS_TO_TICKS(USB_DETACH_MS));

    const tinyusb_config_t usb_cfg = TINYUSB_DEFAULT_CONFIG(on_device_event);
    const esp_err_t err = tinyusb_driver_install(&usb_cfg);

    // Trả lại như cũ để cổng này dùng được khi vào chế độ nạp
    USB_SERIAL_JTAG.conf0.val = jtag_conf;
    return err;
}

/** @brief Khởi động lại vào chế độ nạp, thay cho giữ BOOT và nhấn RESET. */
static void enter_download_mode(void)
{
    ESP_LOGI(TAG, "Entering download mode");
    detach();

    // Trả chân USB từ TinyUSB về USB-Serial/JTAG, cổng mà ROM dùng để nạp.
    CLEAR_PERI_REG_MASK(RTC_CNTL_USB_CONF_REG, RTC_CNTL_SW_HW_USB_PHY_SEL | RTC_CNTL_SW_USB_PHY_SEL);
    REG_SET_BIT(RTC_CNTL_OPTION1_REG, RTC_CNTL_FORCE_DOWNLOAD_BOOT);

    // esp_restart() chỉ reset CPU, khối USB vẫn giữ cấu hình của TinyUSB nên PC không thấy cổng nạp.
    esp_rom_software_reset_system();
}

/** @brief Theo dõi chương trình trên PC mở, đóng cổng COM và yêu cầu vào chế độ nạp. */
static void on_line_state(int itf, cdcacm_event_t *event)
{
    // Chương trình trên PC bật DTR khi mở cổng và tắt khi đóng.
    bool open = event->line_state_changed_data.dtr;

    if (open != s_port_open) {
        set_port_open(open);

        cdc_line_coding_t coding;
        tud_cdc_n_get_line_coding(itf, &coding);
        if (!open && coding.bit_rate == DOWNLOAD_BAUD) {
            enter_download_mode();
        }
    }
}

/** @brief Báo cho task nhận biết có dữ liệu mới. */
static void on_rx_ready(int itf, cdcacm_event_t *event)
{
    xTaskNotifyGive(s_rx_task);
}

/**
 * @brief Task đọc dữ liệu từ PC và gọi các callback.
 *
 * Tách khỏi task của TinyUSB để callback được phép blocking mà không làm dừng USB.
 */
static void rx_task(void *arg)
{
    static uint8_t buf[RX_CHUNK_SIZE];

    while (true) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(TICK_PERIOD_MS));

        size_t len;
        do {
            len = 0;
            tinyusb_cdcacm_read(CDC_PORT, buf, sizeof(buf), &len);

            // Báo cổng vừa mở trước khi chuyển dữ liệu đầu tiên của lần mở đó
            if (s_port_changed) {
                s_port_changed = false;
                s_callbacks.on_port_changed();
            }
            if (len > 0) {
                s_callbacks.on_rx(buf, len);
            }
        } while (len > 0);

        s_callbacks.on_tick();
    }
}

esp_err_t usb_cdc_init(const usb_cdc_callbacks_t *callbacks)
{
    const bool is_complete = callbacks->on_port_changed != NULL && callbacks->on_rx != NULL && callbacks->on_tick != NULL;
    ESP_RETURN_ON_FALSE(is_complete, ESP_ERR_INVALID_ARG, TAG, "Missing callback");
    s_callbacks = *callbacks;

    ESP_RETURN_ON_ERROR(start_tinyusb(), TAG, "Cannot start TinyUSB");

    // Tạo task trước khi mở CDC, vì on_rx_ready cần s_rx_task ngay khi có dữ liệu.
    BaseType_t created = xTaskCreate(rx_task, "usb_rx", RX_TASK_STACK, NULL, RX_TASK_PRIORITY, &s_rx_task);
    ESP_RETURN_ON_FALSE(created == pdPASS, ESP_ERR_NO_MEM, TAG, "Cannot create RX task");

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

void usb_cdc_restart(void)
{
    ESP_LOGI(TAG, "Restarting");
    detach();
    esp_rom_software_reset_system();   // esp_restart() không reset khối USB
    while (true) {
    }
}
