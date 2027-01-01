#pragma once

#include <QTime>

#include "TextField.h"

/**
 * Ô nhập giờ và phút, dạng 22:00. Nhập sai thì trở về giờ cũ.
 */
class TimeField : public TextField
{
    Q_OBJECT

public:
    /**
     * Tạo ô nhập, ban đầu là 00:00.
     *
     * @param name  Tên cho trình đọc màn hình
     */
    explicit TimeField(const QString &name, QWidget *parent = nullptr);

    /**
     * Lấy giờ đang dùng, không tính phần đang gõ dở.
     *
     * @return Giờ hợp lệ gần nhất
     */
    QTime time() const;

    /**
     * Đổi giờ đang hiện. Không phát timeEdited().
     *
     * @param time  Giờ mới, trùng giờ đang dùng thì giữ nguyên phần đang gõ
     */
    void setTime(const QTime &time);

signals:
    /**
     * Báo người dùng vừa nhập giờ khác, khi nhấn Enter hoặc rời khỏi ô.
     *
     * @param time  Giờ mới
     */
    void timeEdited(const QTime &time);

private:
    void readText();
    void showTime();

    QTime m_time{0, 0};
};
