#pragma once

#include <stdint.h>

/**
 * @brief Số liệu hệ thống lúc đang chạy
 */
typedef struct {
    uint32_t ram_used_kb;      /**< RAM trong chip đang dùng, KB */
    uint32_t ram_total_kb;     /**< RAM trong chip có thể cấp phát, KB */
    uint32_t flash_used_kb;    /**< Dung lượng firmware chiếm trên flash, KB */
    uint32_t flash_total_kb;   /**< Dung lượng flash, KB */
    uint32_t uptime_s;         /**< Thời gian từ lúc khởi động, giây */
} sys_stats_t;

/**
 * @brief In thông tin firmware, chip, flash và RAM.
 *
 * @note Gọi một lần lúc khởi động. Không gọi trong ISR.
 */
void sys_info_log(void);

/**
 * @brief Đọc số liệu hệ thống hiện tại.
 *
 * @note Không gọi trong ISR.
 *
 * @param[out] out_stats  Số liệu
 */
void sys_info_get_stats(sys_stats_t *out_stats);
