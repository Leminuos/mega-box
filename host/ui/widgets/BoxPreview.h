#pragma once

#include <QImage>
#include <QWidget>

/**
 * Bản xem trước màn hình của box, nằm trong khung đen như thiết bị thật.
 */
class BoxPreview : public QWidget
{
    Q_OBJECT

public:
    /**
     * Loại thông báo, quyết định màu icon.
     */
    enum class MessageType {
        Info,    /* Chưa có gì để xem, xám */
        Error,   /* Có lỗi, đỏ */
    };

    explicit BoxPreview(QWidget *parent = nullptr);

    /**
     * Đổi hình đang hiện.
     *
     * @param image  Hình màn hình của box, rỗng thì hiện màn tối
     */
    void setImage(const QImage &image);

    /**
     * Hiện thông báo thay cho màn của box.
     *
     * @param title   Dòng chính
     * @param detail  Dòng giải thích
     * @param type    Loại thông báo
     */
    void showMessage(const QString &title, const QString &detail, MessageType type);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void drawImage(QPainter &painter) const;
    void drawMessage(QPainter &painter) const;

    QImage m_image;
    QString m_messageTitle;
    QString m_messageDetail;
    MessageType m_messageType = MessageType::Info;
};
