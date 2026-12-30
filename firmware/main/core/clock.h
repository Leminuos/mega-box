#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

/**
 * @brief Đặt giờ, sau đó box tự chạy đồng hồ kể cả khi mất PC.
 *
 * @param[in] utc_s       Số giây từ 00:00:00 ngày 1/1/1970, giờ UTC
 * @param[in] offset_min  Độ lệch của giờ địa phương so với UTC, phút
 */
void clock_set(uint32_t utc_s, int16_t offset_min);

/**
 * @brief Lấy ngày giờ địa phương. Gọi được từ mọi task.
 *
 * @param[out] out_time  Ngày giờ hiện tại, chỉ hợp lệ khi hàm trả về true
 *
 * @return false nếu chưa được đặt giờ từ lúc khởi động
 */
bool clock_get(struct tm *out_time);
