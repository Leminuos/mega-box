#pragma once

#include <QWidget>

/**
 * Chữ cái đầu của tên trên nền bo góc nhạt cùng màu, thay cho icon khi không có icon.
 */
class LetterBadge : public QWidget
{
    Q_OBJECT

public:
    /**
     * Tạo ô chữ.
     *
     * @param name   Tên để lấy chữ cái đầu
     * @param color  Màu chữ, nền là màu này làm nhạt đi
     */
    explicit LetterBadge(const QString &name, const QColor &color, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_letter;
    QColor m_color;
};
