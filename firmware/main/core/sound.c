#include "core/sound.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "boards/board.h"
#include "core/settings.h"

#define WAV_FORMAT_PCM  1
#define BLOCK_SAMPLES   BOARD_SPEAKER_BLOCK_SAMPLES
#define TASK_STACK      4096
#define TASK_PRIORITY   5   /**< Cao hơn task LVGL để âm không bị đứt khi đang vẽ */

/**
 * @brief Vùng nhớ chứa một file WAV
 */
typedef struct {
    const uint8_t *start;   /**< Byte đầu tiên, NULL là không có âm */
    const uint8_t *end;     /**< Ngay sau byte cuối cùng */
} wav_t;

/**
 * @brief Đầu file WAV
 */
typedef struct {
    char riff[4];    /**< "RIFF" */
    uint32_t size;   /**< Kích thước phần còn lại, byte */
    char wave[4];    /**< "WAVE" */
} wav_header_t;

/**
 * @brief Đầu mỗi khối trong file WAV
 */
typedef struct {
    char id[4];      /**< Tên khối, ví dụ "fmt " hoặc "data" */
    uint32_t size;   /**< Kích thước nội dung khối, byte */
} wav_chunk_t;

/**
 * @brief Nội dung khối "fmt "
 */
typedef struct {
    uint16_t format;            /**< 1: PCM */
    uint16_t channels;          /**< Số kênh */
    uint32_t sample_rate_hz;    /**< Tần số lấy mẫu, Hz */
    uint32_t byte_rate;         /**< Số byte mỗi giây */
    uint16_t block_align;       /**< Số byte mỗi mẫu của mọi kênh */
    uint16_t bits_per_sample;   /**< Số bit mỗi mẫu */
} wav_format_t;

static const char *TAG = "sound";

// File nhúng lúc build, xem EMBED_FILES trong CMakeLists.txt
extern const uint8_t startup_wav_start[] asm("_binary_startup_wav_start");
extern const uint8_t startup_wav_end[] asm("_binary_startup_wav_end");
extern const uint8_t touch_wav_start[] asm("_binary_touch_wav_start");
extern const uint8_t touch_wav_end[] asm("_binary_touch_wav_end");
extern const uint8_t chime_ting_wav_start[] asm("_binary_chime_ting_wav_start");
extern const uint8_t chime_ting_wav_end[] asm("_binary_chime_ting_wav_end");
extern const uint8_t chime_tap_wav_start[] asm("_binary_chime_tap_wav_start");
extern const uint8_t chime_tap_wav_end[] asm("_binary_chime_tap_wav_end");

static const wav_t s_startup = {startup_wav_start, startup_wav_end};
static const wav_t s_touch = {touch_wav_start, touch_wav_end};
static const wav_t s_chimes[CHIME_COUNT] = {
    [CHIME_TING] = {chime_ting_wav_start, chime_ting_wav_end},
    [CHIME_TAP] = {chime_tap_wav_start, chime_tap_wav_end},
};

// Âm đang phát vẫn nằm trong hàng đợi tới khi phát xong, nên hàng đợi đầy nghĩa là loa đang bận
static QueueHandle_t s_playing;
static QueueHandle_t s_preview;   // Âm phát thử mới nhất, được ngắt âm đang phát

static bool is_supported(const wav_format_t *format)
{
    if (format->format != WAV_FORMAT_PCM) return false;
    if (format->channels != 1) return false;
    if (format->bits_per_sample != 16) return false;
    if (format->sample_rate_hz != BOARD_SPEAKER_SAMPLE_RATE_HZ) return false;

    return true;
}

static esp_err_t find_samples(const uint8_t *wav, size_t len, const uint8_t **out_samples, size_t *out_size)
{
    wav_header_t header;
    ESP_RETURN_ON_FALSE(len >= sizeof(header), ESP_ERR_INVALID_SIZE, TAG, "WAV file too short");
    memcpy(&header, wav, sizeof(header));
    ESP_RETURN_ON_FALSE((memcmp(header.riff, "RIFF", 4) == 0), ESP_ERR_NOT_SUPPORTED, TAG, "Not a RIFF file");
    ESP_RETURN_ON_FALSE((memcmp(header.wave, "WAVE", 4) == 0), ESP_ERR_NOT_SUPPORTED, TAG, "Not a WAV file");

    bool format_ok = false;
    size_t pos = sizeof(header);

    while (len - pos >= sizeof(wav_chunk_t)) {
        wav_chunk_t chunk;
        memcpy(&chunk, wav + pos, sizeof(chunk));
        pos += sizeof(chunk);
        ESP_RETURN_ON_FALSE(chunk.size <= len - pos, ESP_ERR_INVALID_SIZE, TAG, "WAV file is truncated");

        if ((memcmp(chunk.id, "fmt ", 4) == 0) && (chunk.size >= sizeof(wav_format_t))) {
            wav_format_t format;
            memcpy(&format, wav + pos, sizeof(format));
            format_ok = is_supported(&format);
        } else if (memcmp(chunk.id, "data", 4) == 0) {
            ESP_RETURN_ON_FALSE(format_ok, ESP_ERR_NOT_SUPPORTED, TAG, "WAV must be PCM 16-bit mono %d Hz",
                                BOARD_SPEAKER_SAMPLE_RATE_HZ);
            *out_samples = wav + pos;
            *out_size = chunk.size;
            return ESP_OK;
        }

        // Khối có kích thước lẻ được thêm một byte padding
        const size_t step = chunk.size + (chunk.size & 1);
        if (step >= len - pos) break;
        pos += step;
    }

    ESP_LOGE(TAG, "WAV file has no audio data");
    return ESP_ERR_INVALID_SIZE;
}

static void fade_out(int16_t *block)
{
    for (int32_t i = 0; i < BLOCK_SAMPLES; i++) {
        block[i] = block[i] * (BLOCK_SAMPLES - 1 - i) / BLOCK_SAMPLES;
    }
}

static esp_err_t play_wav(const wav_t *wav)
{
    const uint8_t *samples;
    size_t size;
    ESP_RETURN_ON_ERROR(find_samples(wav->start, wav->end - wav->start, &samples, &size), TAG, "Cannot read WAV file");

    bool is_interrupted = false;
    for (size_t pos = 0; pos < size && !is_interrupted; pos += BLOCK_SAMPLES * sizeof(int16_t)) {
        // Luôn gửi tròn khối DMA, nếu không âm sau sẽ ghi tiếp vào khối dở dang và bị mất phần đầu
        int16_t block[BLOCK_SAMPLES] = {0};
        const size_t left = size - pos;
        memcpy(block, samples + pos, left < sizeof(block) ? left : sizeof(block));

        is_interrupted = uxQueueMessagesWaiting(s_preview) > 0;
        if (is_interrupted) {
            fade_out(block);   // Dừng đột ngột thì loa kêu "tách"
        }

        const int ret = esp_codec_dev_write(board_get_speaker(), block, sizeof(block));
        ESP_RETURN_ON_FALSE(ret == ESP_CODEC_DEV_OK, ESP_FAIL, TAG, "Cannot play sound");
    }
    return ESP_OK;
}

static void play_if_idle(const wav_t *wav)
{
    if (s_playing == NULL) return;

    xQueueSend(s_playing, wav, 0);
}

static void sound_task(void *arg)
{
    while (true) {
        wav_t wav;
        xQueuePeek(s_playing, &wav, portMAX_DELAY);

        wav_t preview;
        if (xQueueReceive(s_preview, &preview, 0) == pdTRUE) {
            wav = preview;
        }
        if (wav.start != NULL) {
            play_wav(&wav);
        }

        xQueueReceive(s_playing, &wav, 0);
        if (uxQueueMessagesWaiting(s_preview) > 0) {
            play_if_idle(&s_chimes[CHIME_NONE]);   // Âm phát thử đến khi loa còn bận nên chưa đánh thức được task
        }
    }
}

esp_err_t sound_init(void)
{
    static StaticQueue_t playing;
    static uint8_t playing_storage[sizeof(wav_t)];
    static StaticQueue_t preview;
    static uint8_t preview_storage[sizeof(wav_t)];

    s_preview = xQueueCreateStatic(1, sizeof(wav_t), preview_storage, &preview);
    s_playing = xQueueCreateStatic(1, sizeof(wav_t), playing_storage, &playing);
    const BaseType_t created = xTaskCreate(sound_task, "sound", TASK_STACK, NULL, TASK_PRIORITY, NULL);
    ESP_RETURN_ON_FALSE(created == pdPASS, ESP_ERR_NO_MEM, TAG, "Cannot create sound task");
    return ESP_OK;
}

esp_err_t sound_set_volume(uint8_t percent)
{
    int ret = esp_codec_dev_set_out_vol(board_get_speaker(), percent);
    ESP_RETURN_ON_FALSE(ret == ESP_CODEC_DEV_OK, ESP_FAIL, TAG, "Cannot set volume");
    return ESP_OK;
}

esp_err_t sound_apply_settings(void)
{
    const settings_t *settings = settings_get();
    return sound_set_volume(settings->muted ? 0 : settings->speaker_volume);
}

void sound_play_startup(void)
{
    play_if_idle(&s_startup);
}

void sound_play_touch(void)
{
    play_if_idle(&s_touch);
}

void sound_play_notification(void)
{
    const settings_t *settings = settings_get();
    const chime_t chime = settings->notification_chime;
    if (settings->silent || settings->muted || chime == CHIME_NONE) return;

    play_if_idle(&s_chimes[chime]);
}

void sound_preview_chime(chime_t chime)
{
    if (s_playing == NULL) return;

    xQueueOverwrite(s_preview, &s_chimes[chime]);
    play_if_idle(&s_chimes[CHIME_NONE]);   // Chỉ để đánh thức task khi loa đang rảnh
}
