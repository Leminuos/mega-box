#include "protocol/transfer.h"

#include <inttypes.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_rom_crc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "core/macro_icons.h"
#include "core/media_cover.h"
#include "protocol/bytes.h"
#include "protocol/link.h"

#define DATA_TIMEOUT_MS   20000   /**< Không có thêm dữ liệu trong thời gian này thì bỏ khối đang nhận */
#define DATA_OFFSET_SIZE  4       /**< Số byte đứng trước dữ liệu trong TRANSFER_DATA */
#define STATUS_SIZE       10
#define FIRST_OBJECT_ID   256     /**< Mã nhỏ hơn là biểu tượng có sẵn trên box */
#define OBJECT_MAX_BYTES  MEDIA_COVER_BYTES   /**< Kích thước loại khối lớn nhất */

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
    ERROR_NO_MEMORY = 3,
    ERROR_CRC = 4,
    ERROR_STORAGE = 5,
    ERROR_CANCELLED = 7,
} transfer_error_t;

/**
 * @brief Cách nhận một loại khối
 */
typedef struct {
    uint8_t kind;                                          /**< Giá trị theo docs/protocol.md */
    size_t size;                                           /**< Kích thước khối, byte */
    esp_err_t (*save)(uint32_t id, const uint8_t *data);   /**< Hàm lưu khối đã nhận đủ */
} object_kind_t;

static const char *TAG = "transfer";

static const object_kind_t s_kinds[] = {
    {1, MACRO_ICON_BYTES, macro_icons_save},
    {2, MEDIA_COVER_BYTES, media_cover_save},
};

static bool s_is_active;
static const object_kind_t *s_kind;
static uint32_t s_id;
static size_t s_received;
static TickType_t s_last_data_tick;
static uint8_t *s_data;   // Trong PSRAM, cấp ở lần nhận đầu tiên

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
    const uint32_t crc = esp_rom_crc32_le(0, s_data, s_kind->size);
    return crc < FIRST_OBJECT_ID ? crc + FIRST_OBJECT_ID : crc;
}

static const object_kind_t *find_kind(uint8_t kind)
{
    for (size_t i = 0; i < sizeof(s_kinds) / sizeof(s_kinds[0]); i++) {
        if (s_kinds[i].kind == kind) return &s_kinds[i];
    }
    return NULL;
}

static void finish(void)
{
    if (get_object_id() != s_id) {
        fail(ERROR_CRC);
        return;
    }
    if (s_kind->save(s_id, s_data) != ESP_OK) {
        fail(ERROR_STORAGE);
        return;
    }
    s_is_active = false;
    send_status(s_id, STATE_DONE, ERROR_NONE, s_received);
}

void transfer_handle_begin(const frame_t *frame)
{
    const object_kind_t *kind = find_kind(frame->payload[0]);
    const uint32_t id = read_u32(&frame->payload[1]);
    const uint32_t size = read_u32(&frame->payload[5]);

    // Trùng mã là app gửi lại vì chưa nhận được trả lời
    if (s_is_active && id != s_id) {
        send_status(id, STATE_FAILED, ERROR_BUSY, 0);
        return;
    }
    s_is_active = false;
    if (kind == NULL || size != kind->size || id < FIRST_OBJECT_ID) {
        ESP_LOGW(TAG, "Refused object kind %u, %" PRIu32 " bytes", frame->payload[0], size);
        send_status(id, STATE_FAILED, ERROR_UNSUPPORTED, 0);
        return;
    }
    if (s_data == NULL) {
        s_data = heap_caps_malloc(OBJECT_MAX_BYTES, MALLOC_CAP_SPIRAM);
    }
    if (s_data == NULL) {
        ESP_LOGE(TAG, "Not enough PSRAM to receive objects");
        send_status(id, STATE_FAILED, ERROR_NO_MEMORY, 0);
        return;
    }

    s_is_active = true;
    s_kind = kind;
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
    if (offset == s_received && len <= s_kind->size - s_received) {
        memcpy(&s_data[s_received], &frame->payload[DATA_OFFSET_SIZE], len);
        s_received += len;
        s_last_data_tick = xTaskGetTickCount();
    }

    if (s_received == s_kind->size) {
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
