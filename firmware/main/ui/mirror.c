#include "ui/mirror.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "lvgl.h"

#include "protocol/bytes.h"
#include "protocol/link.h"

#define MAX_WIDTH           320
#define MAX_HEIGHT          320
#define MAX_LITERALS        128   /**< Số điểm ảnh tối đa trong một đoạn ghi nguyên */
#define MIN_REPEATS         2
#define MAX_REPEATS         129   /**< Số điểm ảnh tối đa trong một đoạn lặp */
#define REPEAT_FLAG         0x80  /**< Byte đầu đoạn từ giá trị này trở lên là đoạn lặp */
#define ENCODED_ROW_MAX     (2 * MAX_WIDTH + MAX_WIDTH / MAX_LITERALS + 1)
#define IMAGE_HEADER_SIZE   3

static const char *TAG = "mirror";

static atomic_bool s_is_on;
static uint16_t *s_pixels;   // Bản sao màn hình: task LVGL ghi, mirror_send_changes() đọc
static int32_t s_width;
static int32_t s_height;

// Đặt sau khi ghi xong dòng và xóa trước khi đọc dòng, nên dòng bị ghi giữa chừng sẽ được gửi lại
static atomic_bool s_row_changed[MAX_HEIGHT];

static uint8_t s_payload[FRAME_MAX_PAYLOAD];
static size_t s_payload_len;
static int32_t s_next_row;

static void copy_flushed_area(lv_event_t *e)
{
    if (!atomic_load(&s_is_on)) return;

    const lv_area_t *area = lv_event_get_param(e);
    const lv_draw_buf_t *buf = lv_display_get_buf_active(lv_event_get_target(e));
    const size_t row_size = lv_area_get_width(area) * sizeof(uint16_t);
    const uint8_t *source = buf->data;

    for (int32_t y = area->y1; y <= area->y2; y++) {
        memcpy(&s_pixels[y * s_width + area->x1], source, row_size);
        source += buf->header.stride;
        atomic_store(&s_row_changed[y], true);
    }
}

static bool create_copy(void)
{
    lv_display_t *display = lv_display_get_default();
    s_width = lv_display_get_horizontal_resolution(display);
    s_height = lv_display_get_vertical_resolution(display);
    if (s_width > MAX_WIDTH || s_height > MAX_HEIGHT) return false;

    s_pixels = heap_caps_calloc(s_width * s_height, sizeof(uint16_t), MALLOC_CAP_SPIRAM);
    if (s_pixels == NULL) return false;

    lv_display_add_event_cb(display, copy_flushed_area, LV_EVENT_FLUSH_START, NULL);
    return true;
}

static int count_repeats(const uint16_t *pixels, int count)
{
    int repeats = 1;
    while (repeats < count && repeats < MAX_REPEATS && pixels[repeats] == pixels[0]) {
        repeats++;
    }
    return repeats;
}

static size_t encode_row(const uint16_t *pixels, uint8_t *out)
{
    size_t len = 0;
    size_t literal_pos = 0;
    int literals = 0;

    for (int x = 0; x < s_width;) {
        const int repeats = count_repeats(&pixels[x], s_width - x);
        if (repeats > MIN_REPEATS) {
            out[len++] = REPEAT_FLAG + repeats - MIN_REPEATS;
            write_u16(&out[len], pixels[x]);
            len += 2;
            x += repeats;
            literals = 0;
            continue;
        }

        if (literals == 0) {
            literal_pos = len++;
        }
        out[literal_pos] = literals;
        write_u16(&out[len], pixels[x]);
        len += 2;
        x++;
        literals = (literals + 1) % MAX_LITERALS;
    }
    return len;
}

static void send_payload(bool is_last)
{
    s_payload[2] = is_last;
    link_send(MSG_SCREEN_IMAGE, s_payload, s_payload_len);
    s_payload_len = 0;
}

static void add_row(int32_t y)
{
    static uint16_t row[MAX_WIDTH];
    static uint8_t encoded[ENCODED_ROW_MAX];

    memcpy(row, &s_pixels[y * s_width], s_width * sizeof(uint16_t));
    const size_t len = encode_row(row, encoded);

    const bool can_append = y == s_next_row && s_payload_len + len <= sizeof(s_payload);
    if (s_payload_len > 0 && !can_append) {
        send_payload(false);
    }
    if (s_payload_len == 0) {
        write_u16(s_payload, y);
        s_payload_len = IMAGE_HEADER_SIZE;
    }
    memcpy(&s_payload[s_payload_len], encoded, len);
    s_payload_len += len;
    s_next_row = y + 1;
}

void mirror_start(void)
{
    if (s_pixels == NULL && !create_copy()) {
        ESP_LOGW(TAG, "Cannot copy the screen");
        return;
    }
    atomic_store(&s_is_on, true);
    lv_obj_invalidate(lv_screen_active());
}

void mirror_stop(void)
{
    atomic_store(&s_is_on, false);
}

void mirror_send_changes(void)
{
    if (!atomic_load(&s_is_on)) return;

    for (int32_t y = 0; y < s_height; y++) {
        if (atomic_exchange(&s_row_changed[y], false)) {
            add_row(y);
        }
    }
    if (s_payload_len > 0) {
        send_payload(true);
    }
}
