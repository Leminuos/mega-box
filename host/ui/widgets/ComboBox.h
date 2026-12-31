#pragma once

#include <QComboBox>

class FocusOutline;

/**
 * Ô chọn một giá trị trong danh sách xổ xuống.
 */
class ComboBox : public QComboBox
{
    Q_OBJECT

public:
    /**
     * Tạo ô chọn.
     *
     * @param name   Tên cho trình đọc màn hình
     * @param items  Các giá trị để chọn, giá trị đầu được chọn sẵn
     */
    explicit ComboBox(const QString &name, const QStringList &items, QWidget *parent = nullptr);

    /**
     * Thay toàn bộ danh sách, giá trị đầu được chọn. Không phát signal activated().
     *
     * @param items  Các giá trị để chọn
     */
    void setItems(const QStringList &items);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void setUpPalette();
    int widestItem() const;

    FocusOutline *m_focusOutline;
};
