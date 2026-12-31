#pragma once

#include <QStringList>
#include <QWidget>

class FocusOutline;

/**
 * Hàng lựa chọn nằm cạnh nhau, luôn có đúng một lựa chọn đang bật.
 */
class SegmentedControl : public QWidget
{
    Q_OBJECT

public:
    /**
     * Tạo hàng lựa chọn.
     *
     * @param name   Tên cho trình đọc màn hình
     * @param items  Các lựa chọn từ trái sang phải, lựa chọn đầu được bật sẵn
     */
    explicit SegmentedControl(
        const QString &name,
        const QStringList &items,
        QWidget *parent = nullptr
    );

    /**
     * Thay các lựa chọn. Không phát currentIndexChanged().
     *
     * @param items    Các lựa chọn từ trái sang phải
     * @param current  Vị trí lựa chọn được bật, tính từ 0
     */
    void setItems(const QStringList &items, int current);

    /**
     * Lấy lựa chọn đang bật.
     *
     * @return Vị trí trong danh sách, tính từ 0
     */
    int currentIndex() const;

    /**
     * Đổi lựa chọn đang bật.
     *
     * @param index  Vị trí trong danh sách, ngoài khoảng thì bỏ qua
     */
    void setCurrentIndex(int index);

    QSize sizeHint() const override;

signals:
    /**
     * Báo lựa chọn đang bật đã đổi.
     *
     * @param index  Vị trí mới, tính từ 0
     */
    void currentIndexChanged(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    int segmentWidth(int index) const;
    QRect segmentRect(int index) const;
    void drawBackground(QPainter &painter) const;
    void drawSegment(QPainter &painter, int index) const;

    QStringList m_items;
    int m_currentIndex = 0;
    FocusOutline *m_focusOutline;
};
