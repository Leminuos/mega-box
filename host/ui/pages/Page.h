#pragma once

#include <QWidget>

class QHBoxLayout;
class QVBoxLayout;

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

protected:
    static constexpr int HorizontalMargin = 28;   /* Lề trái và phải của trang, px */
    static constexpr int VerticalMargin = 24;     /* Lề trên và dưới của trang, px */
    static constexpr int ContentGap = 20;         /* Khoảng cách giữa các phần trong trang, px */

    /**
     * Thêm widget vào bên phải tiêu đề.
     *
     * @param widget  Widget cần thêm, trang giữ quyền xóa
     */
    void addHeaderWidget(QWidget *widget);

    /**
     * Lấy layout của vùng nội dung bên dưới tiêu đề, đã có lề của trang.
     *
     * @return Layout còn trống, trang kế thừa tự thêm nội dung
     */
    QVBoxLayout *contentLayout() const;

private:
    QString m_title;
    QHBoxLayout *m_headerLayout;
    QVBoxLayout *m_contentLayout;
};
