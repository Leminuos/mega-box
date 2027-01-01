#include "protocol/link.h"

#include <string.h>

#include "esp_bit_defs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "core/clock.h"
#include "core/macro_keys.h"
#include "core/media.h"
#include "core/notifications.h"
#include "core/pc_stats.h"
#include "core/pc_volume.h"
#include "core/sound.h"
#include "core/usb_cdc.h"
#include "core/weather.h"
#include "protocol/bytes.h"
#include "protocol/cobs.h"
#include "protocol/frame.h"
#include "protocol/transfer.h"

#define LINK_TIMEOUT_MS     3000   /**< Không có frame hợp lệ trong thời gian này là mất kết nối */
#define ACK_TIMEOUT_MS      1000   /**< Không có MSG_ACK trong thời gian này là app chưa nhận được */
#define ENCODED_MAX_SIZE    COBS_MAX_SIZE(FRAME_MAX_SIZE)
#define OFFSET_MIN_MINUTES  (-12 * 60)   /**< Múi giờ UTC-12 */
#define OFFSET_MAX_MINUTES  (14 * 60)    /**< Múi giờ UTC+14 */
#define WEATHER_CITY        8            /**< Vị trí tên thành phố trong WEATHER */
#define WEATHER_MIN_SIZE    (WEATHER_CITY + 1)   /**< Khi tên thành phố rỗng */
#define WEATHER_MAX_SIZE    (WEATHER_MIN_SIZE + WEATHER_CITY_MAX_LEN)
#define WEATHER_UNKNOWN     255          /**< App chưa có dữ liệu */
#define PC_INFO_MIN_SIZE    23           /**< Khi cả bốn chuỗi trong PC_INFO đều rỗng */
#define PC_INFO_MAX_SIZE    (PC_INFO_MIN_SIZE + 4 * PC_NAME_MAX_LEN)
#define PC_INFO_NAMES       19           /**< Vị trí chuỗi đầu tiên trong PC_INFO */
#define PC_STATS_SIZE       29
#define MACRO_RESULT_SIZE   3
#define MACRO_PAGE_KEYS     6            /**< Vị trí phím đầu tiên trong SET_MACRO_PAGE */
#define MACRO_KEY_FIXED     7            /**< Số byte đứng trước tên của mỗi phím */
#define MACRO_KEY_MAX_SIZE  (MACRO_KEY_FIXED + 1 + MACRO_NAME_MAX_LEN)
#define MACRO_PAGE_MAX_SIZE (MACRO_PAGE_KEYS + MACRO_SLOT_COUNT * MACRO_KEY_MAX_SIZE)
#define MEDIA_TEXTS         15           /**< Vị trí chuỗi đầu tiên trong MEDIA */
#define MEDIA_MIN_SIZE      (MEDIA_TEXTS + 3)   /**< Khi cả ba chuỗi trong MEDIA đều rỗng */
#define MEDIA_MAX_SIZE      (MEDIA_MIN_SIZE + 3 * MEDIA_TEXT_MAX_LEN)
#define MEDIA_SHUFFLED      BIT(0)
#define MEDIA_CAN_PREVIOUS  BIT(1)
#define MEDIA_CAN_NEXT      BIT(2)
#define MEDIA_CAN_SEEK      BIT(3)
#define MEDIA_CAN_SHUFFLE   BIT(4)
#define MEDIA_CAN_REPEAT    BIT(5)
#define AUDIO_CHANNELS      2            /**< Vị trí kênh đầu tiên trong AUDIO */
#define AUDIO_CHANNEL_MAX   5            /**< Số kênh nhiều nhất */
#define AUDIO_CHANNEL_FIXED 3            /**< Số byte đứng trước tên của mỗi kênh */
#define AUDIO_NAME_MAX_LEN  32
#define AUDIO_MAX_SIZE      (AUDIO_CHANNELS + AUDIO_CHANNEL_MAX * (AUDIO_CHANNEL_FIXED + 1 + AUDIO_NAME_MAX_LEN))
#define NOTIFICATION_SWITCHES 12
#define NOTIFICATION_QUIET  BIT(0)       /**< Không phát âm báo */
#define NOTIFICATION_TEXTS  13           /**< Vị trí chuỗi đầu tiên trong NOTIFICATION */
#define NOTIFICATION_MIN_SIZE (NOTIFICATION_TEXTS + 3)   /**< Khi cả ba chuỗi đều rỗng */
#define NOTIFICATION_MAX_SIZE (NOTIFICATION_MIN_SIZE + 3 * NOTIFICATION_TEXT_MAX_LEN)
#define PC_DISK_SIZES       8            /**< Số byte của hai dung lượng đứng trước tên ổ đĩa */
#define PC_DISKS_MAX_SIZE   (1 + PC_DISKS_MAX * (PC_DISK_SIZES + 1 + PC_DISK_NAME_LEN))

/**
 * @brief Cách nhận một loại message
 */
typedef struct {
    msg_type_t type;                        /**< Loại message */
    uint16_t min_length;                    /**< Số byte payload ít nhất */
    uint16_t max_length;                    /**< Số byte payload nhiều nhất */
    void (*handle)(const frame_t *frame);   /**< Hàm xử lý */
} message_t;

/**
 * @brief Yêu cầu gần nhất gửi cho app
 */
typedef struct {
    bool is_pending;        /**< Đang chờ app xác nhận */
    uint16_t seq;           /**< Số thứ tự của frame đã gửi */
    TickType_t sent_tick;   /**< Lúc gửi */
} request_t;

static const char *TAG = "link";

static link_changed_cb_t s_on_changed;
static const link_commands_t *s_commands;
static volatile bool s_is_connected;
static TickType_t s_last_frame_tick;
static uint8_t s_other_version;   // Phiên bản khác đã ghi log, 0 là chưa có

static SemaphoreHandle_t s_tx_mutex;   // Để frame của các task không xen vào nhau, bảo vệ cả s_next_seq và s_request
static uint16_t s_next_seq;
static request_t s_request;

static macro_layout_t s_macro_layout;   // Bộ phím đang nhận, page_count bằng 0 là chưa nhận trang nào
static uint16_t s_macro_layout_id;
static uint8_t s_macro_pages;           // Các trang đã nhận, mỗi trang một bit

static uint8_t s_rx_buf[ENCODED_MAX_SIZE];
static size_t s_rx_len;
static bool s_rx_overflow;

static request_t get_request(void)
{
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    const request_t request = s_request;
    xSemaphoreGive(s_tx_mutex);
    return request;
}

// Bỏ qua nếu seq không phải của yêu cầu gần nhất
static void finish_request(uint16_t seq, bool is_confirmed)
{
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    const bool is_waiting = s_request.is_pending && s_request.seq == seq;
    if (is_waiting) {
        s_request.is_pending = false;
    }
    xSemaphoreGive(s_tx_mutex);

    if (is_waiting) {
        s_commands->on_request_done(is_confirmed);
    }
}

static void set_connected(bool is_connected)
{
    if (is_connected == s_is_connected) return;

    s_is_connected = is_connected;
    if (!is_connected) {
        pc_stats_clear();
        media_clear();
        pc_volume_clear();
        transfer_reset();
        s_macro_layout.page_count = 0;
        finish_request(get_request().seq, false);
    }
    ESP_LOGI(TAG, "PC %s", is_connected ? "connected" : "disconnected");
    if (s_on_changed != NULL) {
        s_on_changed();
    }
}

static bool write_frame(const frame_t *frame)
{
    static uint8_t raw[FRAME_MAX_SIZE];
    static uint8_t encoded[ENCODED_MAX_SIZE + 2];

    const size_t raw_len = frame_write(frame, raw);
    if (raw_len == 0) return false;

    encoded[0] = 0;
    const size_t encoded_len = cobs_encode(raw, raw_len, &encoded[1]);
    encoded[1 + encoded_len] = 0;
    return usb_cdc_write(encoded, encoded_len + 2) == ESP_OK;
}

static void reply(const frame_t *request, msg_type_t type)
{
    const frame_t frame = {
        .version = PROTOCOL_VERSION,
        .type = type,
        .seq = request->seq,
    };

    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    write_frame(&frame);
    xSemaphoreGive(s_tx_mutex);
}

static void handle_ping(const frame_t *ping)
{
    reply(ping, MSG_PONG);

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

static void handle_ack(const frame_t *ack)
{
    finish_request(ack->seq, true);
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

// Đọc chuỗi ở vị trí *offset rồi dời *offset qua chuỗi đó. out_text cần max_len + 1 byte
static bool read_name(const frame_t *frame, size_t *offset, size_t max_len, char *out_text)
{
    if (*offset >= frame->length) return false;

    const size_t len = frame->payload[*offset];
    const size_t end = *offset + 1 + len;
    if (len > max_len || end > frame->length) return false;

    memcpy(out_text, &frame->payload[*offset + 1], len);
    out_text[len] = '\0';
    *offset = end;
    return true;
}

static void handle_weather(const frame_t *frame)
{
    const uint8_t code = frame->payload[0];
    weather_t weather = {
        .state = code == WEATHER_UNKNOWN ? WEATHER_NONE : code,
        .temp = (int16_t)read_u16(&frame->payload[2]),
        .high = (int16_t)read_u16(&frame->payload[4]),
        .low = (int16_t)read_u16(&frame->payload[6]),
    };
    size_t offset = WEATHER_CITY;

    const bool is_valid = (code < WEATHER_NONE || code == WEATHER_UNKNOWN) &&
                          read_name(frame, &offset, WEATHER_CITY_MAX_LEN, weather.city);
    if (!is_valid) {
        ESP_LOGW(TAG, "Dropped invalid WEATHER");
        return;
    }
    weather_set(&weather);
}

static void handle_pc_info(const frame_t *frame)
{
    const uint8_t interval_s = frame->payload[1];
    pc_info_t info = {
        .parts = frame->payload[0] & PC_PARTS_ALL,
        .interval_s = interval_s,
        .uptime_s = read_u32(&frame->payload[2]),
        .cpu_cores = frame->payload[6],
        .ram_total_mb = read_u32(&frame->payload[7]),
        .vram_total_mb = read_u32(&frame->payload[11]),
        .net_link_mbps = read_u32(&frame->payload[15]),
    };

    const bool is_interval_valid = interval_s == 1 || interval_s == 2 || interval_s == 5;
    if (!is_interval_valid) {
        ESP_LOGW(TAG, "Dropped PC_INFO with interval %u s", interval_s);
        return;
    }

    char pc_name[PC_NAME_MAX_LEN + 1];
    size_t offset = PC_INFO_NAMES;
    char *const names[] = {pc_name, info.cpu_name, info.gpu_name, info.net_name};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (!read_name(frame, &offset, PC_NAME_MAX_LEN, names[i])) {
            ESP_LOGW(TAG, "Dropped PC_INFO with invalid name");
            return;
        }
    }
    pc_stats_set_info(&info);
}

static int32_t read_percent(const uint8_t *data)
{
    return data[0] <= 100 ? data[0] : PC_STATS_UNKNOWN;
}

static int32_t read_temperature(const uint8_t *data)
{
    const int16_t celsius = (int16_t)read_u16(data);
    return celsius != INT16_MIN ? celsius : PC_STATS_UNKNOWN;
}

static int32_t read_u16_value(const uint8_t *data)
{
    const uint16_t value = read_u16(data);
    return value != UINT16_MAX ? value : PC_STATS_UNKNOWN;
}

static int32_t read_amount(const uint8_t *data)
{
    const uint32_t value = read_u32(data);
    if (value == UINT32_MAX) return PC_STATS_UNKNOWN;
    return value <= INT32_MAX ? (int32_t)value : INT32_MAX;
}

static void handle_pc_stats(const frame_t *frame)
{
    const pc_stats_t stats = {
        .cpu_percent = read_percent(&frame->payload[0]),
        .cpu_temp = read_temperature(&frame->payload[1]),
        .cpu_mhz = read_u16_value(&frame->payload[3]),
        .gpu_percent = read_percent(&frame->payload[5]),
        .gpu_temp = read_temperature(&frame->payload[6]),
        .gpu_power_w = read_u16_value(&frame->payload[8]),
        .vram_used_mb = read_amount(&frame->payload[14]),
        .ram_used_mb = read_amount(&frame->payload[10]),
        .net_down = read_amount(&frame->payload[18]),
        .net_up = read_amount(&frame->payload[22]),
        .ping_ms = read_u16_value(&frame->payload[26]),
        .loss_percent = read_percent(&frame->payload[28]),
    };
    pc_stats_update(&stats);
}

static bool read_disk(const frame_t *frame, size_t *offset, pc_disk_t *out_disk)
{
    if (*offset + PC_DISK_SIZES > frame->length) return false;

    out_disk->used_mb = read_u32(&frame->payload[*offset]);
    out_disk->total_mb = read_u32(&frame->payload[*offset + 4]);
    *offset += PC_DISK_SIZES;
    if (out_disk->total_mb == 0 || out_disk->used_mb > out_disk->total_mb) return false;

    return read_name(frame, offset, PC_DISK_NAME_LEN, out_disk->name);
}

static void handle_pc_disks(const frame_t *frame)
{
    const size_t count = frame->payload[0];
    if (count > PC_DISKS_MAX) {
        ESP_LOGW(TAG, "Dropped PC_DISKS with %u disks", (unsigned)count);
        return;
    }

    pc_disk_t disks[PC_DISKS_MAX];
    size_t offset = 1;
    for (size_t i = 0; i < count; i++) {
        if (!read_disk(frame, &offset, &disks[i])) {
            ESP_LOGW(TAG, "Dropped PC_DISKS with invalid disk");
            return;
        }
    }
    pc_stats_set_disks(disks, count);
}

static void handle_media(const frame_t *frame)
{
    const uint8_t switches = frame->payload[1];
    media_t media = {
        .state = frame->payload[0],
        .can_previous = switches & MEDIA_CAN_PREVIOUS,
        .can_next = switches & MEDIA_CAN_NEXT,
        .can_seek = switches & MEDIA_CAN_SEEK,
        .can_shuffle = switches & MEDIA_CAN_SHUFFLE,
        .can_repeat = switches & MEDIA_CAN_REPEAT,
        .is_shuffled = switches & MEDIA_SHUFFLED,
        .repeat = frame->payload[2],
        .position_s = read_u32(&frame->payload[3]),
        .duration_s = read_u32(&frame->payload[7]),
        .cover_id = read_u32(&frame->payload[11]),
    };
    size_t offset = MEDIA_TEXTS;

    const bool is_valid = media.state < MEDIA_STATE_COUNT &&
                          media.repeat < MEDIA_REPEAT_COUNT &&
                          read_name(frame, &offset, MEDIA_TEXT_MAX_LEN, media.title) &&
                          read_name(frame, &offset, MEDIA_TEXT_MAX_LEN, media.artist) &&
                          read_name(frame, &offset, MEDIA_TEXT_MAX_LEN, media.album);
    if (!is_valid) {
        ESP_LOGW(TAG, "Dropped invalid MEDIA");
        return;
    }
    media_set(&media);
    s_commands->on_media_changed();
}

// Chỉ cần âm lượng tổng, là kênh đầu tiên. Không có kênh nào là PC không có loa
static void handle_audio(const frame_t *frame)
{
    if (frame->payload[1] == 0) {
        pc_volume_clear();
        return;
    }

    char name[AUDIO_NAME_MAX_LEN + 1];
    const uint8_t *channel = &frame->payload[AUDIO_CHANNELS];
    size_t offset = AUDIO_CHANNELS + AUDIO_CHANNEL_FIXED;
    if (!read_name(frame, &offset, AUDIO_NAME_MAX_LEN, name) || channel[0] != 0 || channel[1] > 100) {
        ESP_LOGW(TAG, "Dropped invalid AUDIO");
        return;
    }

    const pc_volume_t volume = {
        .is_known = true,
        .percent = channel[1],
        .is_muted = channel[2],
    };
    pc_volume_set(&volume);
}

static void handle_notification(const frame_t *frame)
{
    static notification_t notification;   // Quá lớn để nằm trên stack của task nhận
    notification.id = read_u32(&frame->payload[0]);
    notification.utc_s = read_u32(&frame->payload[4]);
    notification.color = read_u32(&frame->payload[8]);
    size_t offset = NOTIFICATION_TEXTS;

    const bool is_valid = notification.id != NOTIFICATION_ALL &&
                          read_name(frame, &offset, NOTIFICATION_TEXT_MAX_LEN, notification.app) &&
                          read_name(frame, &offset, NOTIFICATION_TEXT_MAX_LEN, notification.title) &&
                          read_name(frame, &offset, NOTIFICATION_TEXT_MAX_LEN, notification.body);
    if (!is_valid) {
        ESP_LOGW(TAG, "Dropped invalid NOTIFICATION");
        return;
    }
    notifications_set(&notification);
    if (!(frame->payload[NOTIFICATION_SWITCHES] & NOTIFICATION_QUIET)) {
        sound_play_notification();
    }
}

static void handle_notification_remove(const frame_t *frame)
{
    notifications_remove(read_u32(frame->payload));
}

static void handle_get_state(const frame_t *frame)
{
    s_commands->on_get_state();
}

static void handle_set_settings(const frame_t *frame)
{
    s_commands->on_set_settings(frame->payload);
}

static void handle_show_screen(const frame_t *frame)
{
    s_commands->on_show_screen(frame->payload[0]);
}

static void handle_reboot(const frame_t *frame)
{
    s_commands->on_reboot();
}

static void handle_factory_reset(const frame_t *frame)
{
    s_commands->on_factory_reset();
}

static void handle_set_preview(const frame_t *frame)
{
    s_commands->on_set_preview(frame->payload[0] != 0);
}

static bool read_macro_key(const frame_t *frame, size_t *offset, macro_key_t *keys)
{
    if (*offset + MACRO_KEY_FIXED > frame->length) return false;

    const uint8_t *data = &frame->payload[*offset];
    const uint8_t slot = data[0];
    if (slot >= MACRO_SLOT_COUNT || keys[slot].is_used) return false;

    macro_key_t *key = &keys[slot];
    key->is_used = true;
    key->id = read_u16(&data[1]);
    key->icon_id = read_u32(&data[3]);
    *offset += MACRO_KEY_FIXED;
    return read_name(frame, offset, MACRO_NAME_MAX_LEN, key->name);
}

static bool read_macro_page(const frame_t *frame, macro_key_t *keys)
{
    const uint8_t key_count = frame->payload[5];
    size_t offset = MACRO_PAGE_KEYS;

    memset(keys, 0, MACRO_SLOT_COUNT * sizeof(*keys));
    for (size_t i = 0; i < key_count; i++) {
        if (!read_macro_key(frame, &offset, keys)) return false;
    }
    return true;
}

static void begin_macro_layout(uint16_t layout_id, uint8_t page_count)
{
    memset(&s_macro_layout, 0, sizeof(s_macro_layout));
    s_macro_layout.page_count = page_count;
    s_macro_layout_id = layout_id;
    s_macro_pages = 0;
}

static void handle_set_macro_page(const frame_t *frame)
{
    const uint16_t layout_id = read_u16(&frame->payload[0]);
    const uint8_t page = frame->payload[2];
    const uint8_t page_count = frame->payload[3];
    const bool needs_save = frame->payload[4] != 0;

    if (page_count > MACRO_PAGE_MAX || page >= page_count) {
        ESP_LOGW(TAG, "Dropped macro page %u of %u", page, page_count);
        return;
    }
    if (layout_id != s_macro_layout_id || page_count != s_macro_layout.page_count) {
        begin_macro_layout(layout_id, page_count);
    }
    if (!read_macro_page(frame, &s_macro_layout.keys[page * MACRO_SLOT_COUNT])) {
        ESP_LOGW(TAG, "Dropped macro page with invalid key");
        s_macro_pages &= ~BIT(page);
        return;
    }

    s_macro_pages |= BIT(page);
    if (s_macro_pages != BIT(page_count) - 1) return;

    macro_keys_set(&s_macro_layout, needs_save);
    s_macro_layout.page_count = 0;   // Trang nhận sau đó thuộc bộ phím mới
    s_commands->on_macro_keys_changed(needs_save);
}

static void handle_macro_result(const frame_t *frame)
{
    const uint16_t key_id = read_u16(&frame->payload[0]);
    const uint8_t result = frame->payload[2];

    if (result != 0) {
        ESP_LOGW(TAG, "App could not run macro key %u, result %u", key_id, result);
    }
    s_commands->on_macro_result(key_id, result == 0);
}

static const message_t s_messages[] = {
    {MSG_PING, 0, 0, handle_ping},
    {MSG_ACK, 0, 0, handle_ack},
    {MSG_GET_STATE, 0, 0, handle_get_state},
    {MSG_SET_SETTINGS, SETTINGS_PAYLOAD_SIZE, SETTINGS_PAYLOAD_SIZE, handle_set_settings},
    {MSG_SHOW_SCREEN, 1, 1, handle_show_screen},
    {MSG_REBOOT, 0, 0, handle_reboot},
    {MSG_FACTORY_RESET, 0, 0, handle_factory_reset},
    {MSG_SET_MACRO_PAGE, MACRO_PAGE_KEYS, MACRO_PAGE_MAX_SIZE, handle_set_macro_page},
    {MSG_SET_PREVIEW, 1, 1, handle_set_preview},
    {MSG_TIME, 6, 6, handle_time},
    {MSG_WEATHER, WEATHER_MIN_SIZE, WEATHER_MAX_SIZE, handle_weather},
    {MSG_PC_INFO, PC_INFO_MIN_SIZE, PC_INFO_MAX_SIZE, handle_pc_info},
    {MSG_PC_STATS, PC_STATS_SIZE, PC_STATS_SIZE, handle_pc_stats},
    {MSG_PC_DISKS, 1, PC_DISKS_MAX_SIZE, handle_pc_disks},
    {MSG_MEDIA, MEDIA_MIN_SIZE, MEDIA_MAX_SIZE, handle_media},
    {MSG_AUDIO, AUDIO_CHANNELS, AUDIO_MAX_SIZE, handle_audio},
    {MSG_NOTIFICATION, NOTIFICATION_MIN_SIZE, NOTIFICATION_MAX_SIZE, handle_notification},
    {MSG_NOTIFICATION_REMOVE, 4, 4, handle_notification_remove},
    {MSG_MACRO_RESULT, MACRO_RESULT_SIZE, MACRO_RESULT_SIZE, handle_macro_result},
    {MSG_TRANSFER_BEGIN, TRANSFER_BEGIN_SIZE, TRANSFER_BEGIN_SIZE, transfer_handle_begin},
    {MSG_TRANSFER_DATA, TRANSFER_DATA_MIN_SIZE, FRAME_MAX_PAYLOAD, transfer_handle_data},
    {MSG_TRANSFER_CANCEL, TRANSFER_CANCEL_SIZE, TRANSFER_CANCEL_SIZE, transfer_handle_cancel},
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
    if ((frame->flags & ~FRAME_FLAG_ACK_REQ) != 0) {
        ESP_LOGW(TAG, "Dropped message 0x%02X, unsupported flags 0x%02X", frame->type, frame->flags);
        return;
    }
    const message_t *message = find_message(frame->type);
    if (message == NULL) {
        ESP_LOGW(TAG, "Dropped message 0x%02X, not supported", frame->type);
        return;
    }
    if (frame->length < message->min_length || frame->length > message->max_length) {
        ESP_LOGW(TAG, "Dropped message 0x%02X with %u byte payload", frame->type, frame->length);
        return;
    }
    if (frame->type != MSG_PING && !s_is_connected) {
        ESP_LOGW(TAG, "Dropped message 0x%02X, not connected", frame->type);
        return;
    }

    s_last_frame_tick = xTaskGetTickCount();
    if (frame->flags & FRAME_FLAG_ACK_REQ) {
        reply(frame, MSG_ACK);
    }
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

void link_init(void)
{
    static StaticSemaphore_t tx_mutex;
    s_tx_mutex = xSemaphoreCreateMutexStatic(&tx_mutex);
}

void link_set_commands(const link_commands_t *commands)
{
    s_commands = commands;
}

static bool send_message(msg_type_t type, const uint8_t *payload, size_t len, bool needs_ack)
{
    if (!s_is_connected) return false;

    frame_t frame = {
        .version = PROTOCOL_VERSION,
        .type = type,
        .flags = needs_ack ? FRAME_FLAG_ACK_REQ : 0,
        .length = len,
        .payload = payload,
    };

    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    frame.seq = s_next_seq++;
    const bool sent = write_frame(&frame);
    if (needs_ack) {
        s_request = (request_t){
            .is_pending = sent,
            .seq = frame.seq,
            .sent_tick = xTaskGetTickCount(),
        };
    }
    xSemaphoreGive(s_tx_mutex);
    return sent;
}

bool link_send(msg_type_t type, const uint8_t *payload, size_t len)
{
    return send_message(type, payload, len, false);
}

bool link_send_request(msg_type_t type, const uint8_t *payload, size_t len)
{
    return send_message(type, payload, len, true);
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

    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    s_next_seq = 0;
    xSemaphoreGive(s_tx_mutex);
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

static void check_request_timeout(void)
{
    const request_t request = get_request();
    if (!request.is_pending) return;
    if (xTaskGetTickCount() - request.sent_tick < pdMS_TO_TICKS(ACK_TIMEOUT_MS)) return;

    ESP_LOGW(TAG, "App did not confirm in %d ms", ACK_TIMEOUT_MS);
    finish_request(request.seq, false);
}

void link_check_timeout(void)
{
    if (!s_is_connected) return;

    check_request_timeout();
    transfer_check_timeout();
    if (xTaskGetTickCount() - s_last_frame_tick < pdMS_TO_TICKS(LINK_TIMEOUT_MS)) return;

    ESP_LOGW(TAG, "No message from app in %d ms", LINK_TIMEOUT_MS);
    set_connected(false);
}
