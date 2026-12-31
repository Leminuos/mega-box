#pragma once

#include <QString>

#include <array>
#include <optional>

#include "MacroAction.h"

/**
 * Icon có sẵn trên box, giá trị là icon_id trong docs/protocol.md.
 */
enum class MacroIcon : quint8 {
    App = 1,          /* Mở app */
    Shortcut = 2,     /* Phím tắt */
    Text = 3,         /* Gõ chữ */
    Command = 4,      /* Chạy lệnh */
    Screenshot = 5,   /* Chụp màn hình */
    Lock = 6,         /* Khóa */
    Record = 7,       /* Ghi hình */
    Sleep = 8,        /* Ngủ */
};

/**
 * Lấy hình của icon trong app.
 *
 * @param icon  Icon cần lấy
 * @return Tên file trong assets/icons, không có đuôi .svg
 */
QString macroIconName(MacroIcon icon);

/**
 * Lấy icon mặc định của một loại hành động.
 *
 * @param type  Loại hành động
 * @return Icon tương ứng
 */
MacroIcon defaultMacroIcon(MacroAction::Type type);

/**
 * Một nút macro trên box.
 */
struct MacroKey {
    static constexpr int MaxNameLength = 12;   /* Số ký tự nhiều nhất của tên */

    quint16 id = 0;                    /* Mã nút, không trùng nhau trong một bộ */
    QString name;                      /* Tên hiện trên nút */
    MacroIcon icon = MacroIcon::App;   /* Icon hiện trên nút */
    MacroAction action;                /* Việc cần làm khi chạm nút */

    bool operator==(const MacroKey &other) const
    {
        return id == other.id
            && name == other.name
            && icon == other.icon
            && action == other.action;
    }
};

/**
 * Bộ nút macro của box, lưu trên PC.
 */
struct MacroLayout {
    static constexpr int SlotCount = 6;   /* Số ô trên lưới, từ trái sang phải rồi xuống dòng */

    std::array<std::optional<MacroKey>, SlotCount> keys;    /* Trống là ô không có nút */

    /**
     * Đọc bộ nút đã lưu.
     *
     * @return Bộ nút đã lưu, chưa lưu lần nào thì là bộ mẫu
     */
    static MacroLayout load();

    /**
     * Lưu bộ nút.
     */
    void save() const;

    /**
     * Tìm nút theo mã.
     *
     * @param id  Mã nút
     * @return Nút tìm được, trống nếu không có
     */
    std::optional<MacroKey> findKey(quint16 id) const;

    /**
     * Tạo mã cho nút mới.
     *
     * @return Mã chưa nút nào trong bộ dùng
     */
    quint16 nextId() const;

    /**
     * Tìm ô trống đầu tiên.
     *
     * @return Vị trí ô, trống nếu đã đủ nút
     */
    std::optional<int> firstEmptySlot() const;
};
