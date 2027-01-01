#pragma once

#include <stdint.h>

#define WEATHER_CITY_MAX_LEN   48   /**< Độ dài tối đa của tên thành phố, byte */

/**
 * @brief Trạng thái thời tiết. Giá trị của năm trạng thái đầu là mã trong docs/protocol.md.
 */
typedef enum {
    WEATHER_SUNNY,    /**< Nắng */
    WEATHER_CLOUDY,   /**< Nhiều mây */
    WEATHER_RAIN,     /**< Mưa */
    WEATHER_STORM,    /**< Dông */
    WEATHER_NIGHT,    /**< Đêm quang mây */
    WEATHER_NONE,     /**< Chưa có dữ liệu, khi đó bỏ qua các trường khác của weather_t */
    WEATHER_COUNT,    /**< Số trạng thái */
} weather_state_t;

/**
 * @brief Thời tiết hiện tại, nhiệt độ theo đơn vị người dùng chọn trong app
 */
typedef struct {
    weather_state_t state;   /**< Trạng thái */
    int16_t temp;            /**< Nhiệt độ hiện tại */
    int16_t high;            /**< Nhiệt độ cao nhất trong ngày */
    int16_t low;             /**< Nhiệt độ thấp nhất trong ngày */
    char city[WEATHER_CITY_MAX_LEN + 1];   /**< Tên thành phố */
} weather_t;

/**
 * @brief Lưu thời tiết vừa nhận. Gọi được từ mọi task.
 *
 * @param[in] weather  Thời tiết mới
 */
void weather_set(const weather_t *weather);

/**
 * @brief Lấy thời tiết. Gọi được từ mọi task.
 *
 * Vẫn giữ khi mất PC, quá 1 giờ không nhận được bản mới thì thành WEATHER_NONE.
 *
 * @return Bản nhận gần nhất
 */
weather_t weather_get(void);

/**
 * @brief Lấy số đếm tăng lên mỗi khi thời tiết thay đổi, kể cả khi hết hạn. Gọi được từ mọi task.
 *
 * @return Số đếm, khác lần trước là có thay đổi
 */
uint32_t weather_get_revision(void);
