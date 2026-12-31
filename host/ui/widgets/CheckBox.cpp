#include "CheckBox.h"

#include <QFocusEvent>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr int Height = 24;
constexpr int BoxSize = 18;
constexpr int BoxRadius = 5;
constexpr int BoxTop = (Height - BoxSize) / 2;
constexpr int BoxMargin = 3;
constexpr int IconMargin = 2;
constexpr int TextGap = 8;
constexpr int TextLeft = BoxMargin + BoxSize + TextGap;
constexpr int RightMargin = 4;
constexpr qreal DisabledOpacity = 0.5;

} // namespace

CheckBox::CheckBox(const QString &text, QWidget *parent)
    : QAbstractButton(parent),
      m_focusOutline(new FocusOutline(this))
{
    setText(text);
    setFont(Theme::font(Theme::TextStyle::BodyBold));
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize CheckBox::sizeHint() const
{
    return {TextLeft + fontMetrics().horizontalAdvance(text()) + RightMargin, Height};
}

void CheckBox::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled()) painter.setOpacity(DisabledOpacity);

    drawBox(painter);
    drawText(painter);
}

void CheckBox::focusInEvent(QFocusEvent *event)
{
    QAbstractButton::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void CheckBox::focusOutEvent(QFocusEvent *event)
{
    QAbstractButton::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void CheckBox::drawBox(QPainter &painter) const
{
    const QRectF box(BoxMargin, BoxTop, BoxSize, BoxSize);
    if (!isChecked()) {
        painter.setPen(Theme::ControlBorder);
        painter.setBrush(Theme::Surface);
        painter.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), BoxRadius, BoxRadius);
        return;
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::Accent);
    painter.drawRoundedRect(box, BoxRadius, BoxRadius);
    const QRectF icon = box.adjusted(IconMargin, IconMargin, -IconMargin, -IconMargin);
    Theme::drawIcon(painter, "status_connected", icon, Theme::OnAccent);
}

void CheckBox::drawText(QPainter &painter) const
{
    painter.setPen(Theme::Text);
    painter.drawText(rect().adjusted(TextLeft, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, text());
}
