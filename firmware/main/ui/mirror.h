#pragma once

/**
 * @brief Bắt đầu chép màn hình để gửi cho app. Gọi lại khi đang chép thì gửi lại cả hình.
 *
 * @note Gọi sau ui_init(). Gọi từ task khác task LVGL thì phải giữ lvgl_port_lock().
 */
void mirror_start(void);

/**
 * @brief Ngừng chép màn hình. Gọi được từ mọi task.
 */
void mirror_stop(void);

/**
 * @brief Gửi cho app các dòng đã đổi từ lần gửi trước, không có gì đổi thì không gửi.
 *
 * @note Chỉ gọi từ một task và không giữ lvgl_port_lock(), vì hàm chờ USB gửi xong.
 */
void mirror_send_changes(void);
