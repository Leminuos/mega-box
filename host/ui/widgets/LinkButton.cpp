#include "LinkButton.h"

#include <QFocusEvent>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

LinkButton::LinkButton(const QString &text, QWidget *parent)
    : QAbstractButton(parent),
      m_focusOutline(new FocusOutline(this))
{
    QFont font = Theme::font(Theme::TextStyle::Body);
    font.setWeight(QFont::ExtraBold);
    setFont(font);
    setText(text);
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize LinkButton::sizeHint() const
{
    return fontMetrics().size(Qt::TextShowMnemonic, text());
}

void LinkButton::paintEvent(QPaintEvent *)
{
    QFont textFont = font();
    textFont.setUnderline(underMouse());

    QPainter painter(this);
    painter.setFont(textFont);
    painter.setPen(isDown() ? Theme::AccentEdge : Theme::AccentText);
    painter.drawText(rect(), Qt::AlignCenter | Qt::TextShowMnemonic, text());
}

void LinkButton::focusInEvent(QFocusEvent *event)
{
    QAbstractButton::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void LinkButton::focusOutEvent(QFocusEvent *event)
{
    QAbstractButton::focusOutEvent(event);
    m_focusOutline->focusOut();
}
