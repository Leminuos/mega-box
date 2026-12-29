#include "StatusDot.h"

#include <QPainter>

static constexpr int Size = 8;

StatusDot::StatusDot(const QColor &color, QWidget *parent) : QWidget(parent), m_color(color)
{
    setFixedSize(Size, Size);
}

void StatusDot::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_color);
    painter.drawEllipse(rect());
}
