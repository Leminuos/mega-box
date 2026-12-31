#pragma once

#include <QAbstractButton>

class FocusOutline;

/**
 * Ô đánh dấu có chữ đứng sau.
 *
 * Đọc và đổi trạng thái bằng isChecked(), setChecked() và signal toggled().
 */
class CheckBox : public QAbstractButton
{
    Q_OBJECT

public:
    /**
     * Tạo ô, ban đầu chưa đánh dấu.
     *
     * @param text  Chữ đứng sau ô
     */
    explicit CheckBox(const QString &text, QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void drawBox(QPainter &painter) const;
    void drawText(QPainter &painter) const;

    FocusOutline *m_focusOutline;
};
