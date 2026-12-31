#pragma once

#include <stdbool.h>

#define QUICK_PANEL_EDGE_HEIGHT   40   /**< Chiều cao vùng bắt đầu vuốt xuống ở mép trên, pixel */

/**
 * @brief Tạo bảng nhanh, vuốt từ thanh trạng thái xuống để mở, vuốt lên để đóng.
 *
 * @note Gọi một lần, sau dock_create() để nằm trên dock và trước status_bar_create() để nằm dưới thanh
 *       trạng thái. Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 */
void quick_panel_create(void);

/**
 * @brief Xem bảng nhanh có đang mở không.
 *
 * @return true nếu đang mở
 */
bool quick_panel_is_open(void);

/**
 * @brief Hiện lại cài đặt hiện tại trên bảng nhanh, dùng khi cài đặt đổi từ nơi khác.
 *
 * @note Gọi trong task LVGL.
 */
void quick_panel_refresh(void);

/**
 * @brief Đóng bảng nhanh nếu đang mở.
 *
 * @note Gọi trong task LVGL.
 */
void quick_panel_close(void);
