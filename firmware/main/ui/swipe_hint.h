#pragma once

/**
 * @brief Hiện gợi ý vuốt mà người dùng chưa làm lần nào, không còn gợi ý nào thì không hiện gì.
 * Ở màn Chờ PC cũng không hiện, để không che nội dung.
 *
 * Lần lượt là "Vuốt lên để mở menu" rồi "Vuốt xuống để mở bảng nhanh". Mỗi gợi ý ở lại tới khi
 * người dùng làm theo, sau đó không hiện lại kể cả khi tắt box.
 *
 * @note Gọi sau ui_init() và settings_init(). Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 */
void swipe_hint_show(void);

/**
 * @brief Báo người dùng đã mở dock, chuyển sang gợi ý tiếp theo.
 *
 * @note Chỉ gọi từ task LVGL.
 */
void swipe_hint_dock_used(void);

/**
 * @brief Báo người dùng đã mở bảng nhanh, chuyển sang gợi ý tiếp theo.
 *
 * @note Chỉ gọi từ task LVGL.
 */
void swipe_hint_panel_used(void);
