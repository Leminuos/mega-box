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
 * @param target     Đường dẫn, hoặc chỉ tên nếu Windows tự tìm được, ví dụ "wt.exe"
 * @param arguments  Tham số đưa cho app, rỗng nếu không cần
 * @return true khi đã mở được
 */
QFuture<bool> openApp(const QString &target, const QString &arguments);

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
 * Chạy ngầm một lệnh PowerShell.
 *
 * @param command  Lệnh cần chạy
 * @param folder   Thư mục bắt đầu, rỗng thì là thư mục của người dùng
 * @return true nếu lệnh chạy xong không lỗi
 */
QFuture<bool> runCommand(const QString &command, const QString &folder);

} // namespace SystemActions
