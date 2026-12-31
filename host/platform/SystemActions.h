#pragma once

#include <QFuture>
#include <QKeySequence>
#include <QString>

/**
 * Điều khiển PC thay người dùng: mở app, bấm phím, chạy lệnh. Chỉ gọi từ luồng giao diện.
 */
namespace SystemActions {

/**
 * Mở app, file hoặc địa chỉ web.
 *
 * @param target  Đường dẫn, hoặc chỉ tên nếu Windows tự tìm được, ví dụ "wt.exe"
 * @return true khi đã mở được
 */
QFuture<bool> openApp(const QString &target);

/**
 * Bấm rồi thả một tổ hợp phím.
 *
 * @param shortcut  Tổ hợp cần bấm, chỉ dùng tổ hợp đầu tiên
 * @return true nếu Windows đã nhận phím, false khi PC đang khóa. App chạy bằng quyền quản trị vẫn có thể bỏ qua phím
 */
bool pressShortcut(const QKeySequence &shortcut);

/**
 * Gõ một đoạn chữ vào ô đang nhập.
 *
 * @param text  Đoạn chữ, xuống dòng được gõ bằng phím Enter
 * @return true nếu Windows đã nhận đủ, false khi PC đang khóa. App chạy bằng quyền quản trị vẫn có thể bỏ qua chữ
 */
bool typeText(const QString &text);

/**
 * Chạy ngầm một lệnh PowerShell, bắt đầu ở thư mục của người dùng.
 *
 * @param command  Lệnh cần chạy
 * @return true nếu lệnh chạy xong không lỗi
 */
QFuture<bool> runCommand(const QString &command);

} // namespace SystemActions
