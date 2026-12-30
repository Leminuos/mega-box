#include "FramelessWindow.h"

#include <QAbstractButton>

#include <windows.h>
#include <windowsx.h>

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

qintptr FramelessWindow::hitTest(const MSG &message) const
{
    // Đổi vùng mép thành HTBORDER để Windows không cho kéo đổi cỡ
    const LRESULT area = DefWindowProcW(message.hwnd, message.message, message.wParam, message.lParam);
    if (area != HTCLIENT) return HTBORDER;

    POINT point{GET_X_LPARAM(message.lParam), GET_Y_LPARAM(message.lParam)};
    ScreenToClient(message.hwnd, &point);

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
