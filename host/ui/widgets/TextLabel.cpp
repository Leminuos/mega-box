#include "TextLabel.h"

TextLabel::TextLabel(
    const QString &text,
    Theme::TextStyle style,
    const QColor &color,
    QWidget *parent
) : QLabel(text, parent)
{
    setColor(color);
    setFont(Theme::font(style));
}

void TextLabel::setColor(const QColor &color)
{
    QPalette textPalette = palette();
    textPalette.setColor(QPalette::WindowText, color);
    setPalette(textPalette);
}
