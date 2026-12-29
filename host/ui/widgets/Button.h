#pragma once

#include <QPushButton>

class FocusOutline;

/**
 * Nút bấm có chữ, kích thước vừa theo chữ.
 */
class Button : public QPushButton
{
    Q_OBJECT

public:
    /**
     * Kiểu nút, quyết định màu sắc.
     */
    enum class Variant {
        Primary,     /* Việc chính của trang, nền cam */
        Secondary,   /* Việc phụ, nền trắng */
        Danger,      /* Việc khó hoàn tác, chữ và viền đỏ */
    };

    /**
     * Tạo nút.
     *
     * @param text     Chữ trên nút, dấu & đứng trước ký tự làm phím tắt
     * @param variant  Kiểu nút
     */
    explicit Button(
        const QString &text,
        Variant variant = Variant::Secondary,
        QWidget *parent = nullptr
    );

    /**
     * Thêm icon đứng trước chữ.
     *
     * @param name  Tên file trong assets/icons, không có đuôi .svg
     */
    void setIconName(const QString &name);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void addShadow();
    bool isHovered() const;
    bool hasEdge() const;
    QRectF faceRect() const;
    QColor faceColor() const;
    QColor borderColor() const;
    QColor textColor() const;
    void drawPrimaryBackground(QPainter &painter) const;
    void drawOutlinedBackground(QPainter &painter) const;
    void drawContent(QPainter &painter) const;
    int iconSpace() const;
    int textWidth() const;

    Variant m_variant;
    QString m_iconName;
    FocusOutline *m_focusOutline;
};
