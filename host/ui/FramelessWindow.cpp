#include "FramelessWindow.h"

#include <QAbstractButton>
#include <QEvent>

#include <windows.h>
#include <windowsx.h>

static int resizeBorderHeight(HWND window)
{
    const UINT dpi = GetDpiForWindow(window);
    return GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
}

static void removeCaption(const MSG &message)
{
    RECT &area = reinterpret_cast<NCCALCSIZE_PARAMS *>(message.lParam)->rgrc[0];
    const LONG windowTop = area.top;
    DefWindowProcW(message.hwnd, message.message, message.wParam, message.lParam);
    area.top = windowTop;
}

FramelessWindow::FramelessWindow(QWidget *parent) : QWidget(parent)
{
    // Cửa sổ đã tạo xong trước khi nativeEvent() nhận được tin, nên phải yêu cầu tính lại khung
    const HWND window = reinterpret_cast<HWND>(winId());
    const UINT flags = SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE;
    SetWindowPos(window, nullptr, 0, 0, 0, 0, flags);
}

void FramelessWindow::setTitleBar(QWidget *titleBar)
{
    m_titleBar = titleBar;
}

void FramelessWindow::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange) updateTopMargin();
}

bool FramelessWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
    const MSG &msg = *static_cast<MSG *>(message);

    if (msg.message == WM_NCCALCSIZE && msg.wParam) {
        removeCaption(msg);
        *result = 0;
        return true;
    }
    if (msg.message == WM_NCHITTEST) {
        *result = hitTest(msg);
        return true;
    }
    return QWidget::nativeEvent(eventType, message, result);
}

void FramelessWindow::updateTopMargin()
{
    // Khi phóng to, Windows đặt mép trên của cửa sổ tràn ra ngoài màn hình
    const int borderHeight = resizeBorderHeight(reinterpret_cast<HWND>(winId()));
    const int topMargin = isMaximized() ? qRound(borderHeight / devicePixelRatioF()) : 0;
    setContentsMargins(0, topMargin, 0, 0);
}

qintptr FramelessWindow::hitTest(const MSG &message) const
{
    // Windows vẫn nhận đúng mép trái, phải và dưới
    const LRESULT area = DefWindowProcW(message.hwnd, message.message, message.wParam, message.lParam);
    if (area != HTCLIENT) return area;

    POINT point{GET_X_LPARAM(message.lParam), GET_Y_LPARAM(message.lParam)};
    ScreenToClient(message.hwnd, &point);

    const bool isTopEdge = point.y < resizeBorderHeight(message.hwnd);
    if (isTopEdge && !IsZoomed(message.hwnd)) return HTTOP;

    const QPoint position = QPoint(point.x, point.y) / devicePixelRatioF();
    return isTitleBarArea(position) ? HTCAPTION : HTCLIENT;
}

bool FramelessWindow::isTitleBarArea(const QPoint &position) const
{
    if (!m_titleBar) return false;

    const QPoint titleBarPosition = m_titleBar->mapFrom(this, position);
    if (!m_titleBar->rect().contains(titleBarPosition)) return false;

    const QWidget *child = m_titleBar->childAt(titleBarPosition);
    return !qobject_cast<const QAbstractButton *>(child);
}
