#include "Switch.h"

#include <QFocusEvent>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr int Width = 40;
constexpr int Height = 24;
constexpr int TrackRadius = Height / 2;
constexpr int KnobSize = 18;
constexpr int KnobMargin = (Height - KnobSize) / 2;
constexpr int KnobOffX = KnobMargin;
constexpr int KnobOnX = Width - KnobMargin - KnobSize;
constexpr qreal DisabledOpacity = 0.5;

} // namespace

Switch::Switch(const QString &name, QWidget *parent)
    : QAbstractButton(parent),
      m_focusOutline(new FocusOutline(this))
{
    setAccessibleName(name);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setFixedSize(Width, Height);
}

QSize Switch::sizeHint() const
{
    return {Width, Height};
}

void Switch::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled()) painter.setOpacity(DisabledOpacity);

    drawTrack(painter);
    drawKnob(painter);
}

void Switch::focusInEvent(QFocusEvent *event)
{
    QAbstractButton::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void Switch::focusOutEvent(QFocusEvent *event)
{
    QAbstractButton::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void Switch::drawTrack(QPainter &painter) const
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(isChecked() ? Theme::Accent : Theme::ControlBorder);
    painter.drawRoundedRect(rect(), TrackRadius, TrackRadius);
}

void Switch::drawKnob(QPainter &painter) const
{
    const int knobX = isChecked() ? KnobOnX : KnobOffX;
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::OnAccent);
    painter.drawEllipse(knobX, KnobMargin, KnobSize, KnobSize);
}
