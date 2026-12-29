#pragma once

#include <QAbstractButton>

class FocusOutline;

/**
 * Một ô trong lưới nút macro, gồm icon và tên. Bấm vào để sửa nút.
 */
class MacroButton : public QAbstractButton
{
    Q_OBJECT

public:
    /**
     * Kiểu ô, quyết định hình nền.
     */
    enum class Variant {
        Key,   /* Nút đã có, nền trắng nổi */
        Add,   /* Ô thêm nút, viền nét đứt */
    };

    /**
     * Tạo ô.
     *
     * @param icon     Tên file trong assets/icons, không có đuôi .svg
     * @param title    Tên nút
     * @param variant  Kiểu ô
     */
    explicit MacroButton(
        const QString &icon,
        const QString &title,
        Variant variant = Variant::Key,
        QWidget *parent = nullptr
    );

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void addShadow();
    void drawKeyBackground(QPainter &painter) const;
    void drawAddBackground(QPainter &painter) const;
    void drawContent(QPainter &painter) const;
    void drawIcon(QPainter &painter, const QRectF &badge) const;

    QString m_icon;
    QString m_title;
    Variant m_variant;
    FocusOutline *m_focusOutline;
};
