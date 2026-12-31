#include "Overlay.h"

#include <QApplication>
#include <QKeyEvent>
#include <QPainter>
#include <QVBoxLayout>

#include "../Theme.h"

namespace {

constexpr int PanelRadius = 20;
constexpr QColor Backdrop{20, 17, 13, 140};

} // namespace

Overlay::Overlay(QWidget *parent) : QWidget(parent)
{
    new QVBoxLayout(this);
    hide();
}

void Overlay::cancel()
{
    if (isHidden()) return;

    hide();
    if (m_previousFocus) m_previousFocus->setFocus();
}

void Overlay::setPanel(QWidget *panel)
{
    m_panel = panel;
    static_cast<QVBoxLayout *>(layout())->addWidget(panel, 0, Qt::AlignCenter);
}

void Overlay::openWithFocus(QWidget *firstFocus)
{
    m_previousFocus = QApplication::focusWidget();
    raise();
    show();
    firstFocus->setFocus(Qt::TabFocusReason);
}

void Overlay::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Backdrop);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::Surface);
    painter.drawRoundedRect(m_panel->geometry(), PanelRadius, PanelRadius);
}

void Overlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) cancel();
    else QWidget::keyPressEvent(event);
}

bool Overlay::focusNextPrevChild(bool next)
{
    // Chỉ chuyển trong hộp, không để focus ra phần cửa sổ phía sau
    QWidget *current = QApplication::focusWidget();
    if (!current || !isAncestorOf(current)) current = this;

    QWidget *target = current;
    do {
        target = next ? target->nextInFocusChain() : target->previousInFocusChain();
    } while (target != current && !canTakeFocus(target));
    target->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
    return true;
}

bool Overlay::canTakeFocus(const QWidget *widget) const
{
    return isAncestorOf(widget)
        && (widget->focusPolicy() & Qt::TabFocus)
        && widget->isVisible()
        && widget->isEnabled();
}
