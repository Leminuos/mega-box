#include "Card.h"

#include <QPainter>

#include "../Theme.h"

Card::Card(QWidget *parent) : QWidget(parent)
{
}

void Card::paintEvent(QPaintEvent *)
{
    const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = Theme::CardRadius - 0.5;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Theme::Line);
    painter.setBrush(Theme::Surface);
    painter.drawRoundedRect(frame, radius, radius);
}
