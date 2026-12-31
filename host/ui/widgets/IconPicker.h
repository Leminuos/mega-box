#pragma once

#include <QWidget>

#include "../../services/MacroIcon.h"

class IconButton;
class QHBoxLayout;

/**
 * Hàng icon hay dùng để chọn nhanh, kèm nút mở bảng chứa mọi icon.
 */
class IconPicker : public QWidget
{
    Q_OBJECT

public:
    explicit IconPicker(QWidget *parent = nullptr);

    /**
     * Đổi icon đang chọn. Icon không có trong hàng thì được thêm vào cuối hàng.
     *
     * @param icon  Icon đang chọn
     */
    void setMacroIcon(const MacroIcon &icon);

signals:
    /**
     * Báo người dùng vừa chọn một icon trong hàng.
     *
     * @param icon  Icon vừa chọn
     */
    void iconPicked(const MacroIcon &icon);

    /**
     * Báo người dùng muốn xem mọi icon.
     */
    void moreRequested();

private:
    void updateButtons();
    void pick(const MacroIcon &icon);

    QHBoxLayout *m_buttonLayout;
    QList<IconButton *> m_buttons;
    QList<MacroIcon> m_icons;
    MacroIcon m_current;
};
