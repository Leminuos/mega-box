#include "TextLabel.h"

TextLabel::TextLabel(
    const QString &text,
    Theme::TextStyle style,
    const QColor &color,
    QWidget *parent
) : QLabel(text, parent)
{
    QPalette textPalette = palette();
    textPalette.setColor(QPalette::WindowText, color);
    setPalette(textPalette);
    setFont(Theme::font(style));
}
