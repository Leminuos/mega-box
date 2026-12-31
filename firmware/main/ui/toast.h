#pragma once

#include <stdbool.h>

/**
 * @brief Hiện thông báo ngắn ở mép dưới màn hình rồi tự ẩn.
 *
 * Thông báo không chặn thao tác chạm vào phần nằm dưới.
 *
 * @note Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 *
 * @param[in] text      Nội dung, chỉ dùng trong lúc gọi
 * @param[in] is_error  true: dấu X đỏ, false: dấu tích xanh
 */
void toast_show(const char *text, bool is_error);
