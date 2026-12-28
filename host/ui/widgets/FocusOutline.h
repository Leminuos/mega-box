#pragma once

#include <QFocusFrame>

/**
 * Viền focus nằm ngoài một widget, chỉ hiện khi focus tới bằng bàn phím.
 */
class FocusOutline : public QFocusFrame
{
    Q_OBJECT

public:
    /**
     * Tạo viền cho một widget, ban đầu chưa hiện.
     *
     * @param target  Widget cần viền, cũng là parent của viền
     */
    explicit FocusOutline(QWidget *target);

    /**
     * Hiện viền nếu focus tới bằng bàn phím.
     *
     * Gọi trong focusInEvent() của target.
     *
     * @param reason  Lý do nhận focus, lấy từ QFocusEvent
     */
    void focusIn(Qt::FocusReason reason);

    /**
     * Ẩn viền.
     *
     * Gọi trong focusOutEvent() của target.
     */
    void focusOut();

private:
    QWidget *m_target;
};
