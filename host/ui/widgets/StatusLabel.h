#pragma once

#include <QWidget>

/**
 * Nhãn cho biết trạng thái của box, gồm icon và chữ trên nền màu.
 */
class StatusLabel : public QWidget
{
    Q_OBJECT

public:
    /**
     * Trạng thái của box, quyết định chữ, icon và màu.
     */
    enum class State {
        Connected,      /* Đã kết nối, xanh lá */
        Connecting,     /* Đang kết nối, vàng */
        Disconnected,   /* Chưa kết nối, xám */
        Error,          /* Lỗi, đỏ */
        Updating,       /* Đang cập nhật, cam */
    };

    /**
     * Tạo nhãn.
     *
     * @param state  Trạng thái ban đầu
     */
    explicit StatusLabel(State state, QWidget *parent = nullptr);

    /**
     * Đổi trạng thái đang hiện. Bề rộng của nhãn đổi theo chữ.
     *
     * @param state  Trạng thái mới
     */
    void setState(State state);

    /**
     * Đổi chữ trên nhãn, dùng khi cần nói rõ hơn chữ mặc định của trạng thái.
     *
     * @param text  Chữ mới, rỗng để dùng lại chữ mặc định
     */
    void setText(const QString &text);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString text() const;
    void drawBackground(QPainter &painter) const;
    void drawIcon(QPainter &painter) const;
    void drawText(QPainter &painter) const;

    State m_state;
    QString m_text;
};
