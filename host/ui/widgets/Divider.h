#pragma once

#include <QWidget>

/**
 * Đường kẻ mảnh ngăn các phần trên trang.
 */
class Divider : public QWidget
{
    Q_OBJECT

public:
    /**
     * Tạo đường kẻ.
     *
     * @param orientation  Hướng của đường kẻ
     */
    explicit Divider(Qt::Orientation orientation, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};
