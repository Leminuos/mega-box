#pragma once

#include <QAbstractButton>

class FocusOutline;

/**
 * Công tắc bật tắt. Đọc và đổi trạng thái bằng isChecked(), setChecked() và signal toggled().
 */
class Switch : public QAbstractButton
{
    Q_OBJECT

public:
    /**
     * Tạo công tắc, ban đầu ở trạng thái tắt.
     *
     * @param name  Tên cho trình đọc màn hình, vì công tắc không có chữ
     */
    explicit Switch(const QString &name, QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void drawTrack(QPainter &painter) const;
    void drawKnob(QPainter &painter) const;

    FocusOutline *m_focusOutline;
};
