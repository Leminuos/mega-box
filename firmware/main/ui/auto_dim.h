#pragma once

/**
 * @brief Bật tính năng tự giảm sáng theo cài đặt, chạm vào thì màn sáng lại.
 *
 * Lần chạm đánh thức màn không được tính là bấm nút.
 */
void auto_dim_start(void);

/**
 * @brief Làm màn sáng lại và tính lại thời gian không chạm.
 *
 * @note Gọi trong task LVGL.
 */
void auto_dim_wake(void);
