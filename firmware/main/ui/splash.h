#pragma once

#include <stdint.h>

/**
 * @brief Hiện màn splash, thanh tiến độ chạy đầy trong duration_ms.
 *
 * @param[in] duration_ms  Thời gian thanh tiến độ chạy từ 0 đến 100%
 */
void splash_show(uint32_t duration_ms);
