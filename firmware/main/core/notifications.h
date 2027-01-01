#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#define NOTIFICATION_MAX            20    /**< Số thông báo box giữ nhiều nhất */
#define NOTIFICATION_TEXT_MAX_LEN   255   /**< Độ dài tối đa của mỗi chuỗi, byte */
#define NOTIFICATION_ALL            0     /**< Thay cho mã thông báo khi muốn xóa tất cả */

/**
 * @brief Một thông báo của PC
 */
typedef struct {
    uint32_t id;      /**< Mã do app đặt, khác 0 */
    uint32_t utc_s;   /**< Thời điểm nhận, số giây từ 1/1/1970 giờ UTC */
    uint32_t color;   /**< Màu đại diện của app, dạng 0x00RRGGBB */
    char app[NOTIFICATION_TEXT_MAX_LEN + 1];     /**< Tên app */
    char title[NOTIFICATION_TEXT_MAX_LEN + 1];   /**< Tiêu đề hoặc người gửi */
    char body[NOTIFICATION_TEXT_MAX_LEN + 1];    /**< Nội dung, có thể rỗng */
} notification_t;

/**
 * @brief Cấp bộ nhớ. Gọi một lần, trước khi mở kênh nối PC.
 *
 * @return
 *      - ESP_OK: thành công
 *      - ESP_ERR_NO_MEM: thiếu PSRAM, khi đó danh sách luôn trống
 */
esp_err_t notifications_init(void);

/**
 * @brief Thêm thông báo, hoặc thay nội dung nếu đã có mã này. Đầy thì bỏ cái cũ nhất. Gọi được từ mọi task.
 *
 * @param[in] notification  Thông báo cần lưu
 */
void notifications_set(const notification_t *notification);

/**
 * @brief Xóa thông báo. Gọi được từ mọi task.
 *
 * @param[in] id  Mã thông báo, NOTIFICATION_ALL để xóa tất cả
 */
void notifications_remove(uint32_t id);

/**
 * @brief Lấy một thông báo. Gọi được từ mọi task.
 *
 * @param[in]  index             Thứ tự, 0 là mới nhất
 * @param[out] out_notification  Nơi nhận, chỉ hợp lệ khi hàm trả về true
 *
 * @return false nếu không có thông báo ở vị trí này
 */
bool notifications_get(size_t index, notification_t *out_notification);

/**
 * @brief Đếm các thông báo nhận sau một thời điểm. Gọi được từ mọi task.
 *
 * @param[in] utc_s  Thời điểm, số giây từ 1/1/1970 giờ UTC. 0 để đếm tất cả
 *
 * @return Số thông báo
 */
size_t notifications_count_after(uint32_t utc_s);

/**
 * @brief Đánh dấu mọi thông báo đang có là đã đọc. Gọi được từ mọi task.
 */
void notifications_mark_read(void);

/**
 * @brief Lấy mốc đã đọc, thông báo nhận sau mốc này là chưa đọc. Gọi được từ mọi task.
 *
 * Vẫn giữ khi app xóa rồi gửi lại danh sách, nên kết nối lại không làm thông báo cũ thành chưa đọc.
 *
 * @return Số giây từ 1/1/1970 giờ UTC, 0 khi chưa đọc lần nào từ lúc khởi động
 */
uint32_t notifications_get_read_time(void);

/**
 * @brief Lấy số đếm tăng lên mỗi khi danh sách hoặc mốc đã đọc thay đổi. Gọi được từ mọi task.
 *
 * @return Số đếm, khác lần trước là có thay đổi
 */
uint32_t notifications_get_revision(void);
