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
    QString value;   /* Đường dẫn, tổ hợp phím như "Ctrl+Shift+B", đoạn chữ hoặc lệnh */
};
