#pragma once

#include <QAbstractButton>

/**
 * Nút thu nhỏ, phóng to hoặc đóng cửa sổ trên thanh tiêu đề.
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
        Maximize,   /* Phóng to cửa sổ */
        Restore,    /* Trả cửa sổ về kích thước cũ */
        Close,      /* Đóng cửa sổ, nền đỏ khi rê chuột */
    };

    /**
     * Tạo nút.
     *
     * @param action  Việc nút thực hiện
     */
    explicit CaptionButton(Action action, QWidget *parent = nullptr);

    /**
     * Đổi việc của nút, dùng khi cửa sổ chuyển giữa phóng to và bình thường.
     *
     * Chỉ đổi icon và tên. Nơi nhận signal clicked() tự thực hiện việc tương ứng.
     *
     * @param action  Việc mới
     */
    void setAction(Action action);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor backgroundColor() const;
    QColor iconColor() const;

    Action m_action;
};
