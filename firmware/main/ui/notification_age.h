#pragma once

#include <stdint.h>

#define NOTIFICATION_AGE_SIZE   20   /**< Số byte đủ cho mọi thời gian, tính cả ký tự kết thúc */

/**
 * @brief Đổi thời điểm nhận thành chữ, dạng "Vừa xong", "2 phút", "3 giờ" hoặc "4 ngày".
 *
 * @param[in]  utc_s     Thời điểm nhận, số giây từ 1/1/1970 giờ UTC
 * @param[out] out_text  Nơi nhận, cần NOTIFICATION_AGE_SIZE byte
 */
void notification_age_format(uint32_t utc_s, char *out_text);

/**
 * @brief Lấy số phút hiện tại, để biết khi nào cần viết lại các thời gian đang hiện.
 *
 * @return Số phút từ 1/1/1970, khác lần trước là cần viết lại
 */
uint32_t notification_age_get_minute(void);
