#pragma once

#include <QLabel>

#include "../Theme.h"

/**
 * Nhãn chữ dùng kiểu chữ và màu của Theme.
 */
class TextLabel : public QLabel
{
    Q_OBJECT

public:
    /**
     * Tạo nhãn.
     *
     * @param text   Nội dung
     * @param style  Kiểu chữ
     * @param color  Màu chữ
     */
    explicit TextLabel(
        const QString &text,
        Theme::TextStyle style = Theme::TextStyle::Body,
        const QColor &color = Theme::Text,
        QWidget *parent = nullptr
    );

    /**
     * Đổi màu chữ.
     *
     * @param color  Màu mới
     */
    void setColor(const QColor &color);
};
