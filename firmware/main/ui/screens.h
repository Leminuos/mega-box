#pragma once

#include <stdint.h>

/**
 * @brief Các màn của box
 */
typedef enum {
    SCREEN_HOME,                /**< Trang chính */
    SCREEN_MONITOR,             /**< Theo dõi PC */
    SCREEN_MACRO,               /**< Phím macro */
    SCREEN_MEDIA,               /**< Điều khiển nhạc */
    SCREEN_FOCUS,               /**< Tập trung */
    SCREEN_ALL_MODES,           /**< Tất cả chế độ */
    SCREEN_SETTINGS,            /**< Cài đặt */
    SCREEN_NOTIFICATIONS,       /**< Thông báo */
    SCREEN_AUDIO,               /**< Âm thanh của PC */
    SCREEN_POWER,               /**< Nguồn của PC */
    SCREEN_WAITING,             /**< Chờ PC, chỉ hiện sau splash khi chưa thấy PC */
    SCREEN_SETTINGS_DISPLAY,    /**< Cài đặt: Hiển thị */
    SCREEN_SETTINGS_SOUND,      /**< Cài đặt: Âm thanh */
    SCREEN_SETTINGS_DOCK,       /**< Cài đặt: Biểu tượng trên dock */
    SCREEN_SETTINGS_CONNECTION, /**< Cài đặt: Kết nối */
    SCREEN_SETTINGS_DEVICE,     /**< Cài đặt: Thiết bị */
    SCREEN_COUNT,               /**< Số màn */
} screen_id_t;

/**
 * @brief Callback báo vừa đổi màn, chạy trong task LVGL.
 */
typedef void (*screens_changed_cb_t)(void);

/**
 * @brief Đăng ký callback khi đổi màn.
 *
 * @param[in] on_changed  Callback, NULL thì ngừng báo
 */
void screens_set_on_changed(screens_changed_cb_t on_changed);

/**
 * @brief Mở một màn và đổi tên trên thanh trạng thái.
 *
 * @param[in] id       Màn cần mở
 * @param[in] fade_ms  Thời gian hiện dần, ms. 0: đổi ngay
 */
void screens_show(screen_id_t id, uint32_t fade_ms);

/**
 * @brief Hiện lại tên màn đang mở trên thanh trạng thái, sau khi bảng khác đã đổi tên đó.
 */
void screens_show_title(void);

/**
 * @brief Lấy màn đang mở.
 *
 * @return Màn của lần gọi screens_show() gần nhất
 */
screen_id_t screens_get_current(void);

/**
 * @brief Lấy chế độ mở gần nhất, không tính Tất cả chế độ. Các nhóm cài đặt tính là Cài đặt.
 *
 * @return Màn người dùng đang dùng trước khi mở Tất cả chế độ
 */
screen_id_t screens_get_last_mode(void);

/**
 * @brief Lấy tên của một màn.
 *
 * @param[in] id  Màn cần lấy tên
 *
 * @return Tên tiếng Việt, không cần giải phóng
 */
const char *screens_get_name(screen_id_t id);

/**
 * @brief Lấy chế độ chứa một màn, ví dụ các nhóm cài đặt đều thuộc Cài đặt.
 *
 * @param[in] id  Màn cần xem
 *
 * @return Màn chính của chế độ, là chính id nếu màn không nằm trong màn khác
 */
screen_id_t screens_get_mode(screen_id_t id);
