#pragma once

#include <stdint.h>

/**
 * @brief Ghi số 16 bit theo little-endian.
 *
 * @param[out] out    Nơi ghi, cần 2 byte
 * @param[in]  value  Giá trị cần ghi
 */
static inline void write_u16(uint8_t *out, uint16_t value)
{
    out[0] = value & 0xFF;
    out[1] = value >> 8;
}

/**
 * @brief Ghi số 32 bit theo little-endian.
 *
 * @param[out] out    Nơi ghi, cần 4 byte
 * @param[in]  value  Giá trị cần ghi
 */
static inline void write_u32(uint8_t *out, uint32_t value)
{
    write_u16(out, value & 0xFFFF);
    write_u16(&out[2], value >> 16);
}

/**
 * @brief Đọc số 16 bit theo little-endian.
 *
 * @param[in] data  Dữ liệu, cần 2 byte
 *
 * @return Giá trị đọc được
 */
static inline uint16_t read_u16(const uint8_t *data)
{
    return (uint16_t)(data[0] | (data[1] << 8));
}

/**
 * @brief Đọc số 32 bit theo little-endian.
 *
 * @param[in] data  Dữ liệu, cần 4 byte
 *
 * @return Giá trị đọc được
 */
static inline uint32_t read_u32(const uint8_t *data)
{
    return read_u16(data) | ((uint32_t)read_u16(&data[2]) << 16);
}
