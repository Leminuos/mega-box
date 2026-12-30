#include "TextLabel.h"

namespace {

constexpr float DisabledOpacity = 0.5f;

} // namespace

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
    QColor disabledColor = color;
    disabledColor.setAlphaF(DisabledOpacity);

    QPalette textPalette = palette();
    textPalette.setColor(QPalette::WindowText, color);
    textPalette.setColor(QPalette::Disabled, QPalette::WindowText, disabledColor);
    setPalette(textPalette);
}
