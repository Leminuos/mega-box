#pragma once

#include <stddef.h>
#include <stdint.h>

/** Kích thước lớn nhất sau khi mã hóa len byte */
#define COBS_MAX_SIZE(len)  ((len) + (len) / 254 + 1)

/**
 * @brief Mã hóa COBS để dữ liệu không còn byte 00.
 *
 * @param[in]  data  Dữ liệu gốc
 * @param[in]  len   Số byte trong data
 * @param[out] out   Dữ liệu đã mã hóa, cần COBS_MAX_SIZE(len) byte, không trùng vùng nhớ với data
 *
 * @return Số byte đã ghi vào out
 */
size_t cobs_encode(const uint8_t *data, size_t len, uint8_t *out);

/**
 * @brief Giải mã COBS
 *
 * @param[in,out] data  Dữ liệu đã mã hóa, không gồm byte 00 ở ranh giới
 * @param[in]     len   Số byte trong data
 *
 * @return Số byte sau khi giải mã, 0 nếu dữ liệu hỏng
 */
size_t cobs_decode(uint8_t *data, size_t len);
