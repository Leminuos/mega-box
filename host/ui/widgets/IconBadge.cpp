#include "IconBadge.h"

#include <QPainter>

#include "../Theme.h"

namespace {

constexpr int Size = 36;
constexpr int IconSize = 20;
constexpr int IconInset = (Size - IconSize) / 2;
constexpr int Radius = 11;
constexpr float BackgroundOpacity = 0.12f;

} // namespace

IconBadge::IconBadge(const QString &icon, const QColor &color, QWidget *parent)
    : QWidget(parent),
      m_icon(icon),
      m_color(color)
{
    setFixedSize(Size, Size);
}

void IconBadge::setIcon(const QString &icon)
{
    m_icon = icon;
    update();
}

void IconBadge::paintEvent(QPaintEvent *)
{
    QColor background = m_color;
    background.setAlphaF(BackgroundOpacity);
    const QRect iconRect(IconInset, IconInset, IconSize, IconSize);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(background);
    painter.drawRoundedRect(rect(), Radius, Radius);
    Theme::drawIcon(painter, m_icon, iconRect, m_color);
}
