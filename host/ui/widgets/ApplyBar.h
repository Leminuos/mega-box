#pragma once

#include <QWidget>

class Button;
class StatusDot;
class TextLabel;

/**
 * Thanh ở cuối trang, dùng để áp dụng hoặc bỏ các thay đổi chưa gửi sang box.
 */
class ApplyBar : public QWidget
{
    Q_OBJECT

public:
    explicit ApplyBar(QWidget *parent = nullptr);

    /**
     * Đổi nội dung thanh.
     *
     * @param changeCount  Số thay đổi chưa áp dụng, 0 thì hai nút mờ đi
     * @param idleText     Chữ hiện khi không có thay đổi
     */
    void setState(int changeCount, const QString &idleText);

signals:
    /**
     * Báo người dùng muốn áp dụng các thay đổi.
     */
    void applyRequested();

    /**
     * Báo người dùng muốn bỏ các thay đổi.
     */
    void discardRequested();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    StatusDot *m_dot;
    TextLabel *m_text;
    Button *m_discardButton;
    Button *m_applyButton;
};
