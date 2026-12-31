#pragma once

#include <stdbool.h>

/**
 * @brief Hiện thông báo ngắn ở mép dưới màn hình rồi tự ẩn.
 *
 * Thông báo không chặn thao tác chạm vào phần nằm dưới.
 *
 * @note Chỉ gọi từ task LVGL.
 *
 * @param[in] text      Nội dung, chỉ dùng trong lúc gọi
 * @param[in] is_error  true: màu báo lỗi
 */
void toast_show(const char *text, bool is_error);
