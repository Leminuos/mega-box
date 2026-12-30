#include "LogView.h"

#include <QFocusEvent>
#include <QPainter>
#include <QScrollBar>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr QMargins TextMargins{16, 12, 4, 12};
constexpr int MaxLineCount = 1000;

} // namespace

LogView::LogView(QWidget *parent)
    : QPlainTextEdit(parent),
      m_focusOutline(new FocusOutline(this))
{
    setAccessibleName("Log");
    setFont(Theme::font(Theme::TextStyle::Code));
    setFrameShape(QFrame::NoFrame);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setMaximumBlockCount(MaxLineCount);
    setReadOnly(true);
    setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    setViewportMargins(TextMargins);
    setUpColors();
}

bool LogView::event(QEvent *event)
{
    // paintEvent() của lớp này chỉ vẽ phần chữ, nền bo góc phải vẽ ở khung bên ngoài
    if (event->type() == QEvent::Paint) {
        drawBackground();
        return true;
    }
    return QPlainTextEdit::event(event);
}

void LogView::focusInEvent(QFocusEvent *event)
{
    QPlainTextEdit::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void LogView::focusOutEvent(QFocusEvent *event)
{
    QPlainTextEdit::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void LogView::setUpColors()
{
    QPalette logPalette = palette();
    logPalette.setColor(QPalette::Window, Theme::LogBackground);
    logPalette.setColor(QPalette::Base, Theme::LogBackground);
    logPalette.setColor(QPalette::Text, Theme::LogText);
    setPalette(logPalette);
    viewport()->setAutoFillBackground(false);

    // Để nền bo góc hiện ra phía sau thanh cuộn
    verticalScrollBar()->setAttribute(Qt::WA_OpaquePaintEvent, false);
    horizontalScrollBar()->setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void LogView::drawBackground()
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::LogBackground);
    painter.drawRoundedRect(rect(), Theme::CardRadius, Theme::CardRadius);
}
