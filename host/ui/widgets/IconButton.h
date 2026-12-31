#pragma once

#include <QAbstractButton>

#include "../../services/MacroIcon.h"

class FocusOutline;

/**
 * Ô vuông để chọn một icon macro.
 */
class IconButton : public QAbstractButton
{
    Q_OBJECT

public:
    /**
     * Tạo ô.
     *
     * @param icon  Icon trong ô
     */
    explicit IconButton(const MacroIcon &icon, QWidget *parent = nullptr);

    /**
     * Lấy icon trong ô.
     *
     * @return Icon đang hiện
     */
    const MacroIcon &macroIcon() const;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    MacroIcon m_icon;
    FocusOutline *m_focusOutline;
};
