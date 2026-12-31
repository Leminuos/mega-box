#pragma once

#include <QList>
#include <QString>

#include <array>
#include <optional>

#include "MacroAction.h"
#include "MacroIcon.h"

/**
 * Một nút macro trên box.
 */
struct MacroKey {
    static constexpr int MaxNameLength = 12;   /* Số ký tự nhiều nhất của tên */

    quint16 id = 0;       /* Mã nút, không trùng nhau trong mọi hồ sơ */
    QString name;         /* Tên hiện trên nút */
    MacroIcon icon;       /* Icon hiện trên nút */
    MacroAction action;   /* Việc cần làm khi chạm nút */

    bool operator==(const MacroKey &other) const
    {
        return id == other.id
            && name == other.name
            && icon == other.icon
            && action == other.action;
    }
};

/**
 * Bộ nút macro, gồm một hoặc nhiều trang.
 */
struct MacroLayout {
    static constexpr int SlotCount = 6;   /* Số ô một trang, từ trái sang phải rồi xuống dòng */
    static constexpr int MaxPages = 8;    /* Số trang nhiều nhất */

    using Page = std::array<std::optional<MacroKey>, SlotCount>;   /* Trống là ô không có nút */

    QList<Page> pages{Page()};            /* Luôn có ít nhất một trang */

    bool operator==(const MacroLayout &other) const { return pages == other.pages; }

    /**
     * Tìm nút theo mã.
     *
     * @param id  Mã nút
     * @return Nút tìm được, trống nếu không có
     */
    std::optional<MacroKey> findKey(quint16 id) const;

    /**
     * Cho biết bộ nút chưa có nút nào.
     *
     * @return true nếu mọi ô đều trống
     */
    bool isEmpty() const;

    /**
     * Tìm ô trống đầu tiên của một trang.
     *
     * @param page  Trang cần tìm, tính từ 0
     * @return Vị trí ô, trống nếu trang đã đủ nút
     */
    std::optional<int> firstEmptySlot(int page) const;
};
