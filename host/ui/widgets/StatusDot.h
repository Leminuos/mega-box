#pragma once

#include <QColor>
#include <QWidget>

/**
 * Chấm tròn nhỏ báo trạng thái, đặt trước chữ.
 */
class StatusDot : public QWidget
{
    Q_OBJECT

public:
    /**
     * Tạo chấm.
     *
     * @param color  Màu của trạng thái
     */
    explicit StatusDot(const QColor &color, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor m_color;
};
