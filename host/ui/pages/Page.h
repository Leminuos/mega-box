#pragma once

#include <QWidget>

/**
 * Khung chung của mọi trang: tiêu đề ở trên, nội dung ở dưới.
 */
class Page : public QWidget
{
    Q_OBJECT

public:
    /**
     * Tạo trang chưa có nội dung.
     *
     * @param title  Tên trang, dùng cho tiêu đề và mục trong menu
     */
    explicit Page(const QString &title, QWidget *parent = nullptr);

    /**
     * Lấy tên trang.
     *
     * @return Tên đã đưa vào hàm khởi tạo
     */
    QString title() const;

private:
    QString m_title;
};
