#include "TextArea.h"

#include <QPainter>
#include <QScrollBar>

#include "../Theme.h"

namespace {

constexpr QMargins TextMargins{8, 6, 4, 6};
constexpr int FocusLineWidth = 2;

} // namespace

TextArea::TextArea(const QString &name, QWidget *parent) : QPlainTextEdit(parent)
{
    setAccessibleName(name);
    setFont(Theme::font(Theme::TextStyle::Body));
    setFrameShape(QFrame::NoFrame);
    setTabChangesFocus(true);
    setViewportMargins(TextMargins);
    viewport()->setAutoFillBackground(false);
    verticalScrollBar()->setAttribute(Qt::WA_OpaquePaintEvent, false);
}

bool TextArea::event(QEvent *event)
{
    // paintEvent() của lớp này chỉ vẽ phần chữ, nền bo góc phải vẽ ở khung bên ngoài
    if (event->type() == QEvent::Paint) {
        drawBackground();
        return true;
    }
    return QPlainTextEdit::event(event);
}

void TextArea::focusInEvent(QFocusEvent *event)
{
    QPlainTextEdit::focusInEvent(event);
    update();
}

void TextArea::focusOutEvent(QFocusEvent *event)
{
    QPlainTextEdit::focusOutEvent(event);
    update();
}

void TextArea::drawBackground()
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
}
