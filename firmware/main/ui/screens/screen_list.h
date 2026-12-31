#pragma once

#include <stdint.h>

#include "lvgl.h"

/**
 * @file
 * @brief Hàm tạo của từng màn, mỗi màn nằm trong một file screen_*.c.
 *
 * Chỉ ui/screens.c gọi các hàm tạo màn, nơi khác mở màn bằng screens_show().
 */

/**
 * @brief Tạo màn base để thêm nội dung vào.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_create_base(void);

/**
 * @brief Tạo màn trống có tên ở giữa, dùng cho màn chưa có nội dung.
 *
 * @param[in] name  Tên hiện giữa màn
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_create_blank(const char *name);

/**
 * @brief Tạo màn Trang chính.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_home_create(void);

/**
 * @brief Tạo màn Theo dõi PC.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_monitor_create(void);

/**
 * @brief Tạo màn Macro.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_macro_create(void);

/**
 * @brief Lấy tên phím macro. Gọi được từ mọi task.
 *
 * @param[in] key_id  Mã phím
 *
 * @return Tên phím, hoặc "Phím macro" nếu không có phím này
 */
const char *screen_macro_get_key_name(uint16_t key_id);

/**
 * @brief Tạo màn Media.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_media_create(void);

/**
 * @brief Tạo màn Tập trung.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_focus_create(void);

/**
 * @brief Tạo màn Tất cả chế độ.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_all_modes_create(void);

/**
 * @brief Tạo màn Cài đặt.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_settings_create(void);

/**
 * @brief Tạo màn Thông báo.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_notifications_create(void);

/**
 * @brief Tạo màn Âm thanh.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_audio_create(void);

/**
 * @brief Tạo màn Nguồn.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_power_create(void);

/**
 * @brief Tạo màn Chờ PC, có nút dùng ngoại tuyến để vào Trang chính.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_waiting_create(void);

/**
 * @brief Tạo màn Cài đặt, nhóm Hiển thị.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_settings_display_create(void);

/**
 * @brief Tạo màn Cài đặt, nhóm Âm thanh.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_settings_sound_create(void);

/**
 * @brief Tạo màn Cài đặt, nhóm Biểu tượng trên dock.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_settings_dock_create(void);

/**
 * @brief Tạo màn Cài đặt, nhóm Kết nối.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_settings_connection_create(void);

/**
 * @brief Tạo màn Cài đặt, nhóm Thiết bị.
 *
 * @return Màn vừa tạo, chưa được mở
 */
lv_obj_t *screen_settings_device_create(void);
