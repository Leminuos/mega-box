#include "IconButton.h"

#include <QFocusEvent>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr int Size = 40;
constexpr int IconSize = 20;
constexpr int IconInset = (Size - IconSize) / 2;
constexpr int SelectedLineWidth = 2;

} // namespace

IconButton::IconButton(const MacroIcon &icon, QWidget *parent)
    : QAbstractButton(parent),
      m_icon(icon),
      m_focusOutline(new FocusOutline(this))
{
    setAccessibleName("Icon " + icon.label());
    setToolTip(icon.label());
    setAttribute(Qt::WA_Hover);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(Size, Size);
    setFocusPolicy(Qt::StrongFocus);
}

const MacroIcon &IconButton::macroIcon() const
{
    return m_icon;
}

void IconButton::paintEvent(QPaintEvent *)
{
    const int lineWidth = isChecked() ? SelectedLineWidth : 1;
    const qreal inset = lineWidth / 2.0;
    const QRectF frame = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
    const qreal radius = Theme::ButtonRadius - inset;
    const QRect iconRect(IconInset, IconInset, IconSize, IconSize);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(isChecked() ? Theme::AccentText : Theme::Line, lineWidth));
    painter.setBrush(underMouse() ? Theme::SurfaceAlt : Theme::Surface);
    painter.drawRoundedRect(frame, radius, radius);
    Theme::drawIcon(painter, m_icon.source(), iconRect, Theme::Text);
}

void IconButton::focusInEvent(QFocusEvent *event)
{
    QAbstractButton::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void IconButton::focusOutEvent(QFocusEvent *event)
{
    QAbstractButton::focusOutEvent(event);
    m_focusOutline->focusOut();
}
