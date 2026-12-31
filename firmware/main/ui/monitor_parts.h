#pragma once

#include <stdint.h>

#include "core/pc_stats.h"
#include "lvgl.h"

#define MONITOR_MARGIN      12   /**< Lề trái và phải của phần chữ trong trang chi tiết, pixel */
#define MONITOR_TEXT_SIZE   24   /**< Số byte cần cho chuỗi của các hàm monitor_format_ */

/**
 * @brief Phần giống nhau của trang CPU và GPU
 */
typedef struct {
    lv_obj_t *name;            /**< Tên phần cứng */
    lv_obj_t *percent;         /**< Tải, số lớn */
    lv_obj_t *summary;         /**< Dòng chữ dưới số lớn */
    lv_obj_t *chips;           /**< Hàng nhãn bên phải, thêm nhãn bằng monitor_chip_create() */
    lv_obj_t *chart;           /**< Thẻ biểu đồ */
    lv_chart_series_t *line;   /**< Đường tải trên biểu đồ */
} monitor_load_t;

/**
 * @brief Tạo khung trang tải: tiêu đề, số phần trăm lớn, hàng nhãn và biểu đồ.
 *
 * @param[in] page   Trang chứa nội dung, rộng bằng màn hình
 * @param[in] title  Tên thông số
 * @param[in] color  Màu của thông số
 *
 * @return Các phần vừa tạo
 */
monitor_load_t monitor_load_create(lv_obj_t *page, const char *title, lv_color_t color);

/**
 * @brief Hiện tải hiện tại và biểu đồ.
 *
 * @param[in] load        Khung từ monitor_load_create()
 * @param[in] percent     Tải hiện tại hoặc PC_STATS_UNKNOWN
 * @param[in] interval_s  Khoảng cách giữa hai số đo, giây
 * @param[in] history     PC_STATS_HISTORY số, lấy từ pc_stats_get_history()
 */
void monitor_load_show(const monitor_load_t *load, int32_t percent, uint8_t interval_s, const int32_t *history);

/**
 * @brief Tạo dòng đầu trang: tên thông số bên trái, tên phần cứng bên phải.
 *
 * @param[in] page   Trang chứa nội dung
 * @param[in] title  Tên thông số
 * @param[in] color  Màu của thông số
 *
 * @return Nhãn tên phần cứng, dài quá thì tự cắt bớt
 */
lv_obj_t *monitor_header_create(lv_obj_t *page, const char *title, lv_color_t color);

/**
 * @brief Tạo khung xếp các nhãn ở góc phải, dưới dòng đầu trang.
 *
 * @param[in] page  Trang chứa nội dung
 * @param[in] flow  Xếp ngang hoặc dọc
 *
 * @return Khung vừa tạo
 */
lv_obj_t *monitor_chips_create(lv_obj_t *page, lv_flex_flow_t flow);

/**
 * @brief Tạo một nhãn nền trắng bo góc.
 *
 * @param[in] chips  Khung từ monitor_chips_create()
 *
 * @return Nhãn vừa tạo, chưa có chữ
 */
lv_obj_t *monitor_chip_create(lv_obj_t *chips);

/**
 * @brief Tạo biểu đồ ở nửa dưới của trang.
 *
 * @param[in] page  Trang chứa nội dung
 *
 * @return Thẻ biểu đồ, xem ui/history_chart.h
 */
lv_obj_t *monitor_chart_create(lv_obj_t *page);

/**
 * @brief Hiện số kèm đơn vị, không có số liệu thì hiện "--".
 *
 * @param[in] label  Nhãn cần đổi chữ
 * @param[in] value  Số cần hiện hoặc PC_STATS_UNKNOWN
 * @param[in] unit   Phần chữ đứng ngay sau số
 */
void monitor_show_value(lv_obj_t *label, int32_t value, const char *unit);

/**
 * @brief Đổi tốc độ mạng thành chữ.
 *
 * @param[in]  bytes     Tốc độ, byte mỗi giây, hoặc PC_STATS_UNKNOWN
 * @param[out] out_text  Nơi nhận phần số, MONITOR_TEXT_SIZE byte
 *
 * @return Đơn vị của số
 */
const char *monitor_format_speed(int32_t bytes, char *out_text);

/**
 * @brief Đổi dung lượng bộ nhớ thành chữ, ví dụ "5,8 / 16 GB".
 *
 * @param[in]  used_mb   Dung lượng đang dùng, MB, hoặc PC_STATS_UNKNOWN
 * @param[in]  total_mb  Tổng dung lượng, MB. 0: không biết
 * @param[out] out_text  Nơi nhận chữ, MONITOR_TEXT_SIZE byte. Không có số liệu thì là "-- GB"
 */
void monitor_format_memory(int32_t used_mb, uint32_t total_mb, char *out_text);
