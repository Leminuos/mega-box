#include "protocol/frame.h"

#include <string.h>

#define CRC_POLYNOMIAL  0x1021   /**< CRC-16/CCITT-FALSE */
#define CRC_INITIAL     0xFFFF

static uint16_t calculate_crc(const uint8_t *data, size_t len)
{
    uint16_t crc = CRC_INITIAL;

    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)(data[i] << 8);
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ CRC_POLYNOMIAL) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static void write_u16(uint8_t *out, uint16_t value)
{
    out[0] = value & 0xFF;
    out[1] = value >> 8;
}

static uint16_t read_u16(const uint8_t *data)
{
    return (uint16_t)(data[0] | (data[1] << 8));
}

size_t frame_write(const frame_t *frame, uint8_t *out)
{
    if (frame->length > FRAME_MAX_PAYLOAD) return 0;

    out[0] = frame->version;
    out[1] = frame->type;
    out[2] = frame->flags;
    out[3] = 0;   // Reserved
    write_u16(&out[4], frame->seq);
    write_u16(&out[6], frame->length);
    if (frame->length > 0) {
        memcpy(&out[FRAME_HEADER_SIZE], frame->payload, frame->length);
    }

    const size_t crc_pos = FRAME_HEADER_SIZE + frame->length;
    write_u16(&out[crc_pos], calculate_crc(out, crc_pos));
    return crc_pos + FRAME_CRC_SIZE;
}

bool frame_read(const uint8_t *data, size_t len, frame_t *out_frame)
{
    if (len < FRAME_HEADER_SIZE + FRAME_CRC_SIZE) return false;

    const uint16_t length = read_u16(&data[6]);
    if (length > FRAME_MAX_PAYLOAD) return false;
    if (len != (size_t)FRAME_HEADER_SIZE + length + FRAME_CRC_SIZE) return false;

    const size_t crc_pos = len - FRAME_CRC_SIZE;
    if (read_u16(&data[crc_pos]) != calculate_crc(data, crc_pos)) return false;

    *out_frame = (frame_t){
        .version = data[0],
        .type = data[1],
        .flags = data[2],
        .seq = read_u16(&data[4]),
        .length = length,
        .payload = &data[FRAME_HEADER_SIZE],
    };
    return true;
}
