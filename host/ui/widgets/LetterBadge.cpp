#include "LetterBadge.h"

#include <QPainter>

#include "../Theme.h"

namespace {

constexpr int Size = 36;
constexpr int Radius = 11;
constexpr float BackgroundOpacity = 0.16f;

} // namespace

LetterBadge::LetterBadge(const QString &name, const QColor &color, QWidget *parent)
    : QWidget(parent),
      m_letter(name.left(1)),
      m_color(color)
{
    setFixedSize(Size, Size);
}

void LetterBadge::paintEvent(QPaintEvent *)
{
    QColor background = m_color;
    background.setAlphaF(BackgroundOpacity);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(background);
    painter.drawRoundedRect(rect(), Radius, Radius);
    painter.setPen(m_color);
    painter.setFont(Theme::font(Theme::TextStyle::CardTitle));
    painter.drawText(rect(), Qt::AlignCenter, m_letter);
}
