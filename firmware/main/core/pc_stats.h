#pragma once

#include <stddef.h>
#include <stdint.h>

#define PC_STATS_UNKNOWN    INT32_MIN   /**< Không có số liệu */
#define PC_STATS_HISTORY    60          /**< Số lần đo gần nhất được giữ lại */
#define PC_DISKS_MAX        3           /**< Số ổ đĩa nhiều nhất */
#define PC_DISK_NAME_LEN    16          /**< Độ dài tối đa của tên ổ đĩa, byte */
#define PC_NAME_MAX_LEN     64          /**< Độ dài tối đa của một tên, byte */

/**
 * @brief Các thông số bật tắt được trong app, thứ tự theo bit của trường metrics trong PC_INFO
 */
typedef enum {
    PC_PART_CPU,       /**< CPU */
    PC_PART_GPU,       /**< GPU */
    PC_PART_MEMORY,    /**< Bộ nhớ */
    PC_PART_NETWORK,   /**< Mạng */
    PC_PART_COUNT,     /**< Số thông số */
} pc_part_t;

#define PC_PARTS_ALL        ((1 << PC_PART_COUNT) - 1)   /**< Bật mọi thông số */

/**
 * @brief Phần ít thay đổi của số liệu PC
 */
typedef struct {
    uint8_t parts;                        /**< Thông số đang bật, bit thứ n là pc_part_t thứ n */
    uint8_t interval_s;                   /**< Chu kỳ app gửi số liệu, giây. 0: chưa nhận được */
    uint8_t cpu_cores;                    /**< Số nhân CPU. 0: không biết */
    uint32_t uptime_s;                    /**< Thời gian PC đã chạy lúc gửi, giây. 0: không biết */
    uint32_t ram_total_mb;                /**< Dung lượng RAM, MB. 0: không biết */
    uint32_t vram_total_mb;               /**< Dung lượng VRAM, MB. 0: không có */
    uint32_t net_link_mbps;               /**< Tốc độ của card mạng, Mbps. 0: không biết */
    char cpu_name[PC_NAME_MAX_LEN + 1];   /**< Tên CPU, rỗng nếu không biết */
    char gpu_name[PC_NAME_MAX_LEN + 1];   /**< Tên GPU, rỗng nếu không có */
    char net_name[PC_NAME_MAX_LEN + 1];   /**< Tên card mạng, rỗng nếu không có mạng */
} pc_info_t;

/**
 * @brief Một ổ đĩa của PC
 */
typedef struct {
    uint32_t used_mb;                  /**< Dung lượng đã dùng, MB, không lớn hơn total_mb */
    uint32_t total_mb;                 /**< Tổng dung lượng, MB, luôn lớn hơn 0 */
    char name[PC_DISK_NAME_LEN + 1];   /**< Tên ổ, ví dụ "C" */
} pc_disk_t;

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
    int32_t uptime_s;       /**< Thời gian PC đã chạy, giây */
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
 * Đổi chu kỳ thì các số đo cũ bị bỏ, vì chúng cách nhau khác số mới.
 *
 * @param[in] info  Thông tin mới
 */
void pc_stats_set_info(const pc_info_t *info);

/**
 * @brief Lấy phần ít thay đổi. Gọi được từ mọi task.
 *
 * @param[out] out_info  Bản nhận gần nhất, khi chưa nhận được thì mọi thông số đều bật, trường khác là 0 hoặc rỗng
 */
void pc_stats_get_info(pc_info_t *out_info);

/**
 * @brief Lưu số liệu vừa nhận. Gọi được từ mọi task.
 *
 * @param[in] stats  Số liệu mới, bỏ qua uptime_s, ram_total_mb và net_down_peak
 */
void pc_stats_update(const pc_stats_t *stats);

/**
 * @brief Lưu các ổ đĩa. Gọi được từ mọi task.
 *
 * @param[in] disks  Các ổ đĩa
 * @param[in] count  Số ổ, tối đa PC_DISKS_MAX
 */
void pc_stats_set_disks(const pc_disk_t *disks, size_t count);

/**
 * @brief Lấy các ổ đĩa. Gọi được từ mọi task.
 *
 * @param[out] out_disks  Nơi nhận, đủ chỗ cho PC_DISKS_MAX ổ
 *
 * @return Số ổ, 0 khi chưa nhận được hoặc app đã ngừng gửi số liệu
 */
size_t pc_stats_get_disks(pc_disk_t *out_disks);

/**
 * @brief Bỏ số liệu đang có, dùng khi mất kết nối. Phần ít thay đổi và các ổ đĩa vẫn được giữ.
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
