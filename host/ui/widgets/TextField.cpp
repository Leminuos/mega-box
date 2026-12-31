#include "TextField.h"

#include <QPainter>

#include "../Theme.h"

namespace {

constexpr int Height = 40;
constexpr int Width = 160;
constexpr int HorizontalPadding = 10;
constexpr int FocusLineWidth = 2;

} // namespace

TextField::TextField(const QString &name, QWidget *parent) : QLineEdit(parent)
{
    setAccessibleName(name);
    setFont(Theme::font(Theme::TextStyle::Body));
    setFrame(false);
    setTextMargins(HorizontalPadding, 0, HorizontalPadding, 0);
    setFixedHeight(Height);

    // Nền bo góc do paintEvent() vẽ
    QPalette fieldPalette = palette();
    fieldPalette.setColor(QPalette::Base, Qt::transparent);
    setPalette(fieldPalette);
}

QSize TextField::sizeHint() const
{
    return {Width, Height};
}

void TextField::paintEvent(QPaintEvent *event)
{
    const int lineWidth = hasFocus() ? FocusLineWidth : 1;
    const qreal inset = lineWidth / 2.0;
    const QRectF frame = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
    const qreal radius = Theme::ButtonRadius - inset;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(hasFocus() ? Theme::AccentText : Theme::ControlBorder, lineWidth));
    painter.setBrush(Theme::Surface);
    painter.drawRoundedRect(frame, radius, radius);
    painter.end();
    QLineEdit::paintEvent(event);
}
