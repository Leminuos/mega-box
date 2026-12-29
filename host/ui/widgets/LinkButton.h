#pragma once

#include <QAbstractButton>

class FocusOutline;

/**
 * Nút dạng chữ cam không có nền, dùng để mở trang khác.
 */
class LinkButton : public QAbstractButton
{
    Q_OBJECT

public:
    /**
     * Tạo nút.
     *
     * @param text  Chữ trên nút
     */
    explicit LinkButton(const QString &text, QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    FocusOutline *m_focusOutline;
};
