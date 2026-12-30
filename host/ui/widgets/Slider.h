#pragma once

#include <QSlider>

class FocusOutline;

/**
 * Thanh trượt ngang chọn giá trị từ 0 đến 100.
 */
class Slider : public QSlider
{
    Q_OBJECT

public:
    /**
     * Tạo thanh trượt, ban đầu ở giá trị 0.
     *
     * @param name  Tên cho trình đọc màn hình, vì thanh trượt không có chữ
     */
    explicit Slider(const QString &name, QWidget *parent = nullptr);

    /**
     * Hiện giá trị mới từ box. Người dùng đang kéo thì bỏ qua.
     *
     * @param value  Giá trị mới, 0 đến 100
     */
    void showValue(int value);

signals:
    /**
     * Báo người dùng vừa chọn xong giá trị, khi thả chuột hoặc bấm phím.
     *
     * @param value  Giá trị vừa chọn
     */
    void valueEdited(int value);

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void handleAction(int action);
    QRectF knobRect() const;
    void drawTrack(QPainter &painter) const;
    void drawKnob(QPainter &painter) const;

    FocusOutline *m_focusOutline;
};
