#include "FocusOutline.h"

static bool isKeyboardReason(Qt::FocusReason reason)
{
    switch (reason) {
    case Qt::TabFocusReason:
    case Qt::BacktabFocusReason:
    case Qt::ShortcutFocusReason:
        return true;
    default:
        return false;
    }
}

FocusOutline::FocusOutline(QWidget *target) : QFocusFrame(target), m_target(target)
{
}

void FocusOutline::focusIn(Qt::FocusReason reason)
{
    if (isKeyboardReason(reason)) {
        setWidget(m_target);
    }
}

void FocusOutline::focusOut()
{
    setWidget(nullptr);
}
