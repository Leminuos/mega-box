#pragma once

#include <QString>

/**
 * Việc PC làm khi người dùng chạm một phím macro trên box.
 */
struct MacroAction {
    enum class Type {
        OpenApp,    /* Mở app, file hoặc địa chỉ web */
        Shortcut,   /* Bấm một tổ hợp phím */
        Text,       /* Gõ một đoạn chữ */
        Command,    /* Chạy một lệnh PowerShell */
    };

    Type type = Type::OpenApp;
    QString value;       /* Đường dẫn, tổ hợp phím như "Ctrl+Shift+B", đoạn chữ hoặc lệnh */
    QString arguments;   /* Tham số khi mở app, có thể rỗng */
    QString folder;      /* Thư mục chạy lệnh, rỗng thì là thư mục của người dùng */

    bool operator==(const MacroAction &other) const
    {
        return type == other.type
            && value == other.value
            && arguments == other.arguments
            && folder == other.folder;
    }
};
