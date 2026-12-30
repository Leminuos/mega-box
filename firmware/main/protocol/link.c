#include "protocol/link.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "core/clock.h"
#include "core/usb_cdc.h"
#include "protocol/bytes.h"
#include "protocol/cobs.h"
#include "protocol/frame.h"

#define LINK_TIMEOUT_MS     3000   /**< Không có frame hợp lệ trong thời gian này là mất kết nối */
#define ENCODED_MAX_SIZE    COBS_MAX_SIZE(FRAME_MAX_SIZE)
#define OFFSET_MIN_MINUTES  (-12 * 60)   /**< Múi giờ UTC-12 */
#define OFFSET_MAX_MINUTES  (14 * 60)    /**< Múi giờ UTC+14 */

/**
 * @brief Cách nhận một loại message
 */
typedef struct {
    msg_type_t type;                        /**< Loại message */
    uint16_t length;                        /**< Số byte payload phải có */
    void (*handle)(const frame_t *frame);   /**< Hàm xử lý */
} message_t;

static const char *TAG = "link";

static link_changed_cb_t s_on_changed;
static volatile bool s_is_connected;
static TickType_t s_last_frame_tick;
static uint8_t s_other_version;   // Phiên bản khác đã ghi log, 0 là chưa có

static uint8_t s_rx_buf[ENCODED_MAX_SIZE];
static size_t s_rx_len;
static bool s_rx_overflow;

static void set_connected(bool is_connected)
{
    if (is_connected == s_is_connected) return;

    s_is_connected = is_connected;
    ESP_LOGI(TAG, "PC %s", is_connected ? "connected" : "disconnected");
    if (s_on_changed != NULL) {
        s_on_changed();
    }
}

static void send_frame(const frame_t *frame)
{
    static uint8_t raw[FRAME_MAX_SIZE];
    static uint8_t encoded[ENCODED_MAX_SIZE + 2];

    const size_t raw_len = frame_write(frame, raw);
    if (raw_len == 0) return;

    encoded[0] = 0;
    const size_t encoded_len = cobs_encode(raw, raw_len, &encoded[1]);
    encoded[1 + encoded_len] = 0;
    usb_cdc_write(encoded, encoded_len + 2);
}

static void handle_ping(const frame_t *ping)
{
    const frame_t pong = {
        .version = PROTOCOL_VERSION,
        .type = MSG_PONG,
        .seq = ping->seq,
    };
    send_frame(&pong);

    if (ping->version == PROTOCOL_VERSION) {
        s_other_version = 0;
        set_connected(true);
        return;
    }

    if (ping->version != s_other_version) {
        s_other_version = ping->version;
        ESP_LOGW(TAG, "App uses protocol %u, box uses %u", ping->version, PROTOCOL_VERSION);
    }
    set_connected(false);
}

static void handle_time(const frame_t *frame)
{
    const uint32_t utc_s = read_u32(&frame->payload[0]);
    const int16_t offset_min = (int16_t)read_u16(&frame->payload[4]);

    if (offset_min < OFFSET_MIN_MINUTES || offset_min > OFFSET_MAX_MINUTES) {
        ESP_LOGW(TAG, "Dropped TIME with UTC offset %d min", offset_min);
        return;
    }
    clock_set(utc_s, offset_min);
}

static const message_t s_messages[] = {
    {MSG_PING, 0, handle_ping},
    {MSG_TIME, 6, handle_time},
};

static const message_t *find_message(uint8_t type)
{
    for (size_t i = 0; i < sizeof(s_messages) / sizeof(s_messages[0]); i++) {
        if (s_messages[i].type == type) return &s_messages[i];
    }
    return NULL;
}

static void handle_frame(const frame_t *frame)
{
    // PING được nhận ở mọi phiên bản để app biết box đang dùng phiên bản nào
    if (frame->type != MSG_PING && frame->version != PROTOCOL_VERSION) {
        ESP_LOGW(TAG, "Dropped message 0x%02X, protocol %u", frame->type, frame->version);
        return;
    }
    if (frame->flags != 0) {
        ESP_LOGW(TAG, "Dropped message 0x%02X, unsupported flags 0x%02X", frame->type, frame->flags);
        return;
    }
    const message_t *message = find_message(frame->type);
    if (message == NULL) {
        ESP_LOGW(TAG, "Dropped message 0x%02X, not supported", frame->type);
        return;
    }
    if (frame->length != message->length) {
        ESP_LOGW(TAG, "Dropped message 0x%02X with %u byte payload", frame->type, frame->length);
        return;
    }
    if (frame->type != MSG_PING && !s_is_connected) {
        ESP_LOGW(TAG, "Dropped message 0x%02X, not connected", frame->type);
        return;
    }

    s_last_frame_tick = xTaskGetTickCount();
    message->handle(frame);
}

static void handle_rx_buffer(void)
{
    if (s_rx_overflow) {
        ESP_LOGW(TAG, "Dropped data without frame end");
        return;
    }
    if (s_rx_len == 0) return;

    frame_t frame;
    const size_t len = cobs_decode(s_rx_buf, s_rx_len);
    if (!frame_read(s_rx_buf, len, &frame)) {
        ESP_LOGW(TAG, "Dropped bad frame, %u bytes", (unsigned)s_rx_len);
        return;
    }
    handle_frame(&frame);
}

static void clear_rx_buffer(void)
{
    s_rx_len = 0;
    s_rx_overflow = false;
}

void link_set_on_changed(link_changed_cb_t on_changed)
{
    s_on_changed = on_changed;
}

bool link_is_connected(void)
{
    return s_is_connected;
}

void link_handle_port_changed(void)
{
    clear_rx_buffer();
    s_other_version = 0;
    set_connected(false);
}

void link_handle_rx(const uint8_t *data, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        if (data[i] == 0) {
            handle_rx_buffer();
            clear_rx_buffer();
        } else if (s_rx_len < sizeof(s_rx_buf)) {
            s_rx_buf[s_rx_len++] = data[i];
        } else {
            s_rx_overflow = true;
        }
    }
}

void link_check_timeout(void)
{
    if (!s_is_connected) return;
    if (xTaskGetTickCount() - s_last_frame_tick < pdMS_TO_TICKS(LINK_TIMEOUT_MS)) return;

    ESP_LOGW(TAG, "No message from app in %d ms", LINK_TIMEOUT_MS);
    set_connected(false);
}
