#pragma once

#include <QWidget>

/**
 * Icon và dòng chữ nhỏ cùng màu, dùng để báo kết quả.
 */
class IconLabel : public QWidget
{
    Q_OBJECT

public:
    /**
     * Tạo nhãn.
     *
     * @param icon   Tên file trong assets/icons, không có đuôi .svg
     * @param text   Nội dung
     * @param color  Màu của icon và chữ
     */
    explicit IconLabel(
        const QString &icon,
        const QString &text,
        const QColor &color,
        QWidget *parent = nullptr
    );

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_icon;
    QString m_text;
    QColor m_color;
};
