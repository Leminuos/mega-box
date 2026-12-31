#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

#include <optional>

#include "MacroAction.h"

/**
 * Icon của một nút macro: icon có sẵn trong app hoặc ảnh người dùng thêm.
 */
class MacroIcon
{
public:
    /**
     * Tạo icon mặc định, dùng cho nút mở app.
     */
    MacroIcon();

    /**
     * Lấy icon đi kèm một loại hành động.
     *
     * @param type  Loại hành động
     * @return Icon tương ứng
     */
    static MacroIcon forAction(MacroAction::Type type);

    /**
     * Lấy mọi icon có sẵn trong app.
     *
     * @return Danh sách theo thứ tự nên hiện
     */
    static QList<MacroIcon> library();

    /**
     * Lấy các icon người dùng đã thêm.
     *
     * @return Danh sách, icon thêm gần đây nhất đứng đầu
     */
    static QList<MacroIcon> imported();

    /**
     * Thêm icon từ file ảnh. Chỉ giữ hình dáng của ảnh, bỏ màu.
     *
     * @param path   File SVG hoặc PNG có nền trong suốt
     * @param error  Nơi nhận lý do khi không dùng được ảnh
     * @return Icon vừa thêm, trống nếu không dùng được ảnh
     */
    static std::optional<MacroIcon> importFile(const QString &path, QString *error);

    /**
     * Tạo lại icon từ tên đã lưu.
     *
     * @param name  Giá trị lấy từ name()
     * @return Icon tương ứng, trống nếu không còn icon này
     */
    static std::optional<MacroIcon> fromName(const QString &name);

    /**
     * Lấy tên để lưu lại.
     *
     * @return Tên không trùng giữa các icon
     */
    QString name() const;

    /**
     * Lấy tên dễ đọc của icon.
     *
     * @return Tên tiếng Việt
     */
    QString label() const;

    /**
     * Lấy nguồn hình để vẽ bằng Theme::drawIcon().
     *
     * @return Tên icon trong assets/icons, hoặc đường dẫn đầy đủ của ảnh đã thêm
     */
    QString source() const;

    /**
     * Lấy mã icon gửi cho box.
     *
     * @return icon_id trong docs/protocol.md
     */
    quint32 id() const;

    /**
     * Lấy hình gửi cho box khi box chưa có icon này.
     *
     * @return 24x24 pixel, mỗi pixel 1 byte độ đậm
     */
    QByteArray pixels() const;

    bool operator==(const MacroIcon &other) const { return m_name == other.m_name; }

private:
    explicit MacroIcon(const QString &name);
    bool isImported() const;

    QString m_name;
};
