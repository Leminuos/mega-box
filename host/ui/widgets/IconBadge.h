#pragma once

#include <QWidget>

/**
 * Icon trên nền bo góc nhạt cùng màu, đứng đầu một dòng.
 */
class IconBadge : public QWidget
{
    Q_OBJECT

public:
    /**
     * Tạo icon.
     *
     * @param icon   Tên file trong assets/icons, không có đuôi .svg
     * @param color  Màu của icon, nền là màu này làm nhạt đi
     */
    explicit IconBadge(const QString &icon, const QColor &color, QWidget *parent = nullptr);

    /**
     * Đổi icon, giữ nguyên màu.
     *
     * @param icon  Tên file trong assets/icons, không có đuôi .svg
     */
    void setIcon(const QString &icon);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_icon;
    QColor m_color;
};
