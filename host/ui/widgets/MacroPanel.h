#pragma once

#include <QList>
#include <QWidget>

#include "../../services/MacroLayout.h"

class MacroButton;
class QHBoxLayout;

/**
 * Hàng nút macro trên box, còn chỗ thì có thêm ô để thêm nút.
 */
class MacroPanel : public QWidget
{
    Q_OBJECT

public:
    explicit MacroPanel(QWidget *parent = nullptr);

    /**
     * Thay toàn bộ nút đang hiện.
     *
     * @param layout  Bộ nút đang dùng
     */
    void setMacroLayout(const MacroLayout &layout);

signals:
    /**
     * Báo người dùng muốn sửa hoặc thêm nút.
     *
     * Phát khi bấm vào một ô bất kỳ.
     */
    void editRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void addButton(MacroButton *button);

    QHBoxLayout *m_layout;
    QList<MacroButton *> m_buttons;
};
