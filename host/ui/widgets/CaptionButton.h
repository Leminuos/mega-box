#pragma once

#include <QAbstractButton>

/**
 * Nút thu nhỏ hoặc đóng cửa sổ trên thanh tiêu đề.
 *
 * Không nhận focus vì bàn phím đã có phím tắt của Windows: Alt+Space, Win+mũi tên, Alt+F4.
 */
class CaptionButton : public QAbstractButton
{
    Q_OBJECT

public:
    /**
     * Việc nút thực hiện, quyết định icon và màu khi rê chuột.
     */
    enum class Action {
        Minimize,   /* Thu nhỏ xuống thanh taskbar */
        Close,      /* Đóng cửa sổ, nền đỏ khi rê chuột */
    };

    /**
     * Tạo nút.
     *
     * @param action  Việc nút thực hiện
     */
    explicit CaptionButton(Action action, QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor backgroundColor() const;
    QColor iconColor() const;

    Action m_action;
};
