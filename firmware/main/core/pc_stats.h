#pragma once

#include <stddef.h>
#include <stdint.h>

#define PC_STATS_UNKNOWN    INT32_MIN   /**< Không có số liệu */
#define PC_STATS_HISTORY    60          /**< Số lần đo gần nhất được giữ lại */
#define PC_NAME_MAX_LEN     64          /**< Độ dài tối đa của một tên, byte */

/**
 * @brief Phần ít thay đổi của số liệu PC
 */
typedef struct {
    uint8_t interval_s;                   /**< Chu kỳ app gửi số liệu, giây */
    uint8_t cpu_cores;                    /**< Số nhân CPU. 0: không biết */
    uint32_t ram_total_mb;                /**< Dung lượng RAM, MB. 0: không biết */
    uint32_t vram_total_mb;               /**< Dung lượng VRAM, MB. 0: không có */
    uint32_t net_link_mbps;               /**< Tốc độ của card mạng, Mbps. 0: không biết */
    char cpu_name[PC_NAME_MAX_LEN + 1];   /**< Tên CPU, rỗng nếu không biết */
    char gpu_name[PC_NAME_MAX_LEN + 1];   /**< Tên GPU, rỗng nếu không có */
    char net_name[PC_NAME_MAX_LEN + 1];   /**< Tên card mạng, rỗng nếu không có mạng */
} pc_info_t;

/**
 * @brief Số liệu được giữ lại để vẽ biểu đồ
 */
typedef enum {
    PC_METRIC_CPU,        /**< Tải CPU, phần trăm */
    PC_METRIC_GPU,        /**< Tải GPU, phần trăm */
    PC_METRIC_NET_DOWN,   /**< Tốc độ tải xuống, byte mỗi giây */
    PC_METRIC_NET_UP,     /**< Tốc độ tải lên, byte mỗi giây */
    PC_METRIC_COUNT,      /**< Số loại số liệu */
} pc_metric_t;

/**
 * @brief Số liệu PC, trường không có số liệu thì bằng PC_STATS_UNKNOWN
 */
typedef struct {
    int32_t cpu_percent;    /**< Tải CPU, 0 đến 100 */
    int32_t cpu_temp;       /**< Nhiệt độ CPU, °C */
    int32_t cpu_mhz;        /**< Xung nhịp CPU, MHz */
    int32_t gpu_percent;    /**< Tải GPU, 0 đến 100 */
    int32_t gpu_temp;       /**< Nhiệt độ GPU, °C */
    int32_t gpu_power_w;    /**< Công suất GPU, W */
    int32_t vram_used_mb;   /**< VRAM đang dùng, MB */
    int32_t ram_used_mb;    /**< RAM đang dùng, MB */
    int32_t ram_total_mb;   /**< Dung lượng RAM, MB. Luôn lớn hơn 0 khi có ram_used_mb */
    int32_t net_down;       /**< Tốc độ tải xuống, byte mỗi giây */
    int32_t net_up;         /**< Tốc độ tải lên, byte mỗi giây */
    int32_t net_down_peak;  /**< Tốc độ tải xuống cao nhất trong 60 số liệu gần nhất, byte mỗi giây */
    int32_t ping_ms;        /**< Độ trễ mạng, ms */
    int32_t loss_percent;   /**< Tỉ lệ mất gói, 0 đến 100 */
} pc_stats_t;

/**
 * @brief Lưu phần ít thay đổi. Chưa gọi hàm này thì chưa có số liệu nào.
 *
 * @param[in] info  Thông tin mới
 */
void pc_stats_set_info(const pc_info_t *info);

/**
 * @brief Lấy phần ít thay đổi. Gọi được từ mọi task.
 *
 * @param[out] out_info  Bản nhận gần nhất, mọi trường là 0 hoặc rỗng khi chưa nhận được
 */
void pc_stats_get_info(pc_info_t *out_info);

/**
 * @brief Lưu số liệu vừa nhận. Gọi được từ mọi task.
 *
 * @param[in] stats  Số liệu mới, bỏ qua ram_total_mb và net_down_peak
 */
void pc_stats_update(const pc_stats_t *stats);

/**
 * @brief Bỏ số liệu đang có, dùng khi mất kết nối. Phần ít thay đổi vẫn được giữ.
 */
void pc_stats_clear(void);

/**
 * @brief Lấy số liệu hiện tại. Gọi được từ mọi task.
 *
 * @param[out] out_stats  Số liệu, mọi trường là PC_STATS_UNKNOWN nếu quá 3 chu kỳ chưa nhận được số mới
 */
void pc_stats_get(pc_stats_t *out_stats);

/**
 * @brief Lấy các số đo gần nhất của một loại số liệu. Gọi được từ mọi task.
 *
 * @param[in]  metric      Loại số liệu
 * @param[out] out_values  Nơi nhận PC_STATS_HISTORY số, cũ nhất đứng đầu. Chỗ chưa có số là PC_STATS_UNKNOWN
 */
void pc_stats_get_history(pc_metric_t metric, int32_t *out_values);

/**
 * @brief Lấy số đếm tăng lên mỗi khi có số mới, hết số hoặc đổi thông tin. Gọi được từ mọi task.
 *
 * @return Số đếm, khác lần trước thì cần đọc lại số liệu
 */
uint32_t pc_stats_get_revision(void);
