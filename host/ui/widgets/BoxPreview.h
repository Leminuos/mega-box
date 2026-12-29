#pragma once

#include <QWidget>

/**
 * Bản xem trước màn hình của box, nằm trong khung đen như thiết bị thật.
 */
class BoxPreview : public QWidget
{
    Q_OBJECT

public:
    explicit BoxPreview(QWidget *parent = nullptr);

    /**
     * Đổi độ phóng của màn box.
     *
     * @param scale  1.0 là 320x240 px
     */
    void setScale(qreal scale);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    qreal m_scale = 1;
};
