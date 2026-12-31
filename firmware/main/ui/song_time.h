#pragma once

#include <stddef.h>
#include <stdint.h>

#define SONG_TIME_SIZE   16   /**< Số byte đủ cho mọi thời gian, tính cả ký tự kết thúc */

/**
 * @brief Đổi thời gian trong bài thành chữ, dạng "1:24" hoặc "1:02:03" từ một giờ trở lên.
 *
 * @param[in]  seconds   Số giây
 * @param[out] out_text  Nơi nhận, cần SONG_TIME_SIZE byte
 */
void song_time_format(uint32_t seconds, char *out_text);
