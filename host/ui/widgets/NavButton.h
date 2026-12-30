#pragma once

#include <QAbstractButton>

class FocusOutline;

/**
 * Một mục trong menu, gồm icon và tên
 */
class NavButton : public QAbstractButton
{
    Q_OBJECT

public:
    /**
     * Tạo mục menu.
     *
     * @param icon   Tên file trong assets/icons, không có đuôi .svg
     * @param title  Tên mục
     */
    explicit NavButton(const QString &icon, const QString &title, QWidget *parent = nullptr);

    /**
     * Hiện chấm cam ở cuối mục để báo có việc cần xem.
     *
     * @param notice  Nội dung báo cho trình đọc màn hình, để trống thì ẩn chấm
     */
    void setNotice(const QString &notice);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void updateFocusPolicy();
    QRect iconRect() const;
    QColor backgroundColor() const;
    QColor contentColor() const;
    void drawBackground(QPainter &painter) const;
    void drawTitle(QPainter &painter) const;
    void drawNotice(QPainter &painter) const;

    QString m_icon;
    QString m_title;
    QString m_notice;
    FocusOutline *m_focusOutline;
};
