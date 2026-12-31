#pragma once

#include <QStringList>

/**
 * Xem người dùng đang mở app nào. Mỗi app là tên file, ví dụ "Code.exe".
 */
namespace RunningApps {

/**
 * Lấy app mà người dùng đang làm việc.
 *
 * @return Tên file của app. Rỗng khi chưa biết, khi đang ở Mega Box Studio, hoặc khi đang
 *         chuyển cửa sổ bằng thanh taskbar hay Alt + Tab
 */
QString foreground();

/**
 * Lấy các app đang có cửa sổ, trừ Mega Box Studio.
 *
 * @return Tên file theo thứ tự chữ cái, không trùng nhau
 */
QStringList withWindow();

} // namespace RunningApps
