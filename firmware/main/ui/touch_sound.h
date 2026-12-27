#pragma once

/**
 * @brief Bật tính năng phát tiếng khi bấm nút, theo cài đặt.
 *
 * Chạm vào nền hoặc kéo thanh trượt thì không có tiếng.
 *
 * @note Gọi một lần, sau ui_init() và settings_init(). Gọi từ task khác task LVGL thì phải giữ
 *       lvgl_port_lock().
 */
void touch_sound_start(void);
