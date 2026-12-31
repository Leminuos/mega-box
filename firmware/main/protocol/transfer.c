#include "protocol/transfer.h"

#include <inttypes.h>
#include <string.h>

#include "esp_log.h"
#include "esp_rom_crc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "core/macro_icons.h"
#include "protocol/bytes.h"
#include "protocol/link.h"

#define DATA_TIMEOUT_MS   20000   /**< Không có thêm dữ liệu trong thời gian này thì bỏ khối đang nhận */
#define DATA_OFFSET_SIZE  4       /**< Số byte đứng trước dữ liệu trong TRANSFER_DATA */
#define STATUS_SIZE       10
#define KIND_MACRO_ICON   1

typedef enum {
    STATE_RECEIVING = 0,
    STATE_DONE = 1,
    STATE_FAILED = 2,
} transfer_state_t;

// Giá trị của trường error trong TRANSFER_STATUS, xem docs/protocol.md
typedef enum {
    ERROR_NONE = 0,
    ERROR_BUSY = 1,
    ERROR_UNSUPPORTED = 2,
    ERROR_CRC = 4,
    ERROR_STORAGE = 5,
    ERROR_CANCELLED = 7,
} transfer_error_t;

static const char *TAG = "transfer";

static bool s_is_active;
static uint32_t s_id;
static size_t s_received;
static TickType_t s_last_data_tick;
static uint8_t s_data[MACRO_ICON_BYTES];

static void send_status(uint32_t id, transfer_state_t state, transfer_error_t error, uint32_t next_offset)
{
    uint8_t payload[STATUS_SIZE];
    write_u32(&payload[0], id);
    payload[4] = state;
    payload[5] = error;
    write_u32(&payload[6], next_offset);
    link_send(MSG_TRANSFER_STATUS, payload, sizeof(payload));
}

static void fail(transfer_error_t error)
{
    ESP_LOGW(TAG, "Dropped object %08" PRIx32 ", error %d", s_id, error);
    s_is_active = false;
    send_status(s_id, STATE_FAILED, error, s_received);
}

static uint32_t get_object_id(void)
{
    const uint32_t crc = esp_rom_crc32_le(0, s_data, sizeof(s_data));
    return crc < MACRO_ICON_FIRST_SENT ? crc + MACRO_ICON_FIRST_SENT : crc;
}

static void finish(void)
{
    if (get_object_id() != s_id) {
        fail(ERROR_CRC);
        return;
    }
    if (macro_icons_save(s_id, s_data) != ESP_OK) {
        fail(ERROR_STORAGE);
        return;
    }
    s_is_active = false;
    send_status(s_id, STATE_DONE, ERROR_NONE, s_received);
}

void transfer_handle_begin(const frame_t *frame)
{
    const uint8_t kind = frame->payload[0];
    const uint32_t id = read_u32(&frame->payload[1]);
    const uint32_t size = read_u32(&frame->payload[5]);

    // Trùng mã là app gửi lại vì chưa nhận được trả lời
    if (s_is_active && id != s_id) {
        send_status(id, STATE_FAILED, ERROR_BUSY, 0);
        return;
    }
    if (kind != KIND_MACRO_ICON || size != MACRO_ICON_BYTES || id < MACRO_ICON_FIRST_SENT) {
        ESP_LOGW(TAG, "Refused object kind %u, %" PRIu32 " bytes", kind, size);
        s_is_active = false;
        send_status(id, STATE_FAILED, ERROR_UNSUPPORTED, 0);
        return;
    }

    s_is_active = true;
    s_id = id;
    s_received = 0;
    s_last_data_tick = xTaskGetTickCount();
    send_status(s_id, STATE_RECEIVING, ERROR_NONE, 0);
}

void transfer_handle_data(const frame_t *frame)
{
    if (!s_is_active) return;

    const uint32_t offset = read_u32(&frame->payload[0]);
    const size_t len = frame->length - DATA_OFFSET_SIZE;
    if (offset == s_received && len <= sizeof(s_data) - s_received) {
        memcpy(&s_data[s_received], &frame->payload[DATA_OFFSET_SIZE], len);
        s_received += len;
        s_last_data_tick = xTaskGetTickCount();
    }

    if (s_received == sizeof(s_data)) {
        finish();
    } else {
        send_status(s_id, STATE_RECEIVING, ERROR_NONE, s_received);
    }
}

void transfer_handle_cancel(const frame_t *frame)
{
    if (s_is_active && read_u32(&frame->payload[0]) == s_id) {
        fail(ERROR_CANCELLED);
    }
}

void transfer_reset(void)
{
    s_is_active = false;
}

void transfer_check_timeout(void)
{
    if (s_is_active && xTaskGetTickCount() - s_last_data_tick >= pdMS_TO_TICKS(DATA_TIMEOUT_MS)) {
        fail(ERROR_CANCELLED);
    }
}
