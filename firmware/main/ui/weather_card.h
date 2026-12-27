#pragma once

#include "lvgl.h"

/**
 * @brief Trạng thái thời tiết, mỗi trạng thái có màu và hình riêng
 */
typedef enum {
    WEATHER_SUNNY,    /**< Nắng */
    WEATHER_CLOUDY,   /**< Nhiều mây */
    WEATHER_RAIN,     /**< Mưa */
    WEATHER_STORM,    /**< Dông */
    WEATHER_NIGHT,    /**< Đêm quang mây */
    WEATHER_COUNT,    /**< Số trạng thái */
} weather_state_t;

/**
 * @brief Thời tiết hiện tại
 */
typedef struct {
    weather_state_t state;   /**< Trạng thái */
    int temp;                /**< Nhiệt độ hiện tại, độ C */
    int high;                /**< Nhiệt độ cao nhất trong ngày, độ C */
    int low;                 /**< Nhiệt độ thấp nhất trong ngày, độ C */
} weather_t;

/**
 * @brief Tạo khối giờ và thời tiết
 *
 * @param[in] parent  Đối tượng chứa khối
 *
 * @return Khối vừa tạo, gọi weather_card_set() để hiện nội dung
 */
lv_obj_t *weather_card_create(lv_obj_t *parent);

/**
 * @brief Vẽ lại khối theo thời tiết mới.
 *
 * @param[in] card     Khối từ weather_card_create()
 * @param[in] weather  Thời tiết cần hiện
 */
void weather_card_set(lv_obj_t *card, const weather_t *weather);
