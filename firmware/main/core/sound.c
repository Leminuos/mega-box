#include "core/sound.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "esp_check.h"
#include "esp_log.h"

#include "boards/board.h"

#define WAV_FORMAT_PCM  1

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

static esp_err_t play_wav(const uint8_t *wav, size_t len)
{
    const uint8_t *samples;
    size_t size;
    ESP_RETURN_ON_ERROR(find_samples(wav, len, &samples, &size), TAG, "Cannot read WAV file");

    int ret = esp_codec_dev_write(board_get_speaker(), (void *)samples, size);
    ESP_RETURN_ON_FALSE(ret == ESP_CODEC_DEV_OK, ESP_FAIL, TAG, "Cannot play sound");
    return ESP_OK;
}

esp_err_t sound_play_startup(void)
{
    return play_wav(startup_wav_start, startup_wav_end - startup_wav_start);
}
