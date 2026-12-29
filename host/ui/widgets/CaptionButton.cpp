#include "CaptionButton.h"

#include <QPainter>

#include "../Theme.h"

namespace {

constexpr int Width = 46;
constexpr int Height = 36;
constexpr int IconSize = 11;

struct Appearance {
    QString name;
    QString icon;
};

Appearance appearanceOf(CaptionButton::Action action)
{
    switch (action) {
    case CaptionButton::Action::Minimize: return {"Thu nhỏ", "window_minimize"};
    case CaptionButton::Action::Maximize: return {"Phóng to", "window_maximize"};
    case CaptionButton::Action::Restore:  return {"Khôi phục", "window_restore"};
    case CaptionButton::Action::Close:    return {"Đóng", "window_close"};
    }
    Q_UNREACHABLE_RETURN({});
}

} // namespace

CaptionButton::CaptionButton(Action action, QWidget *parent) : QAbstractButton(parent)
{
    setAttribute(Qt::WA_Hover);
    setFocusPolicy(Qt::NoFocus);
    setFixedSize(Width, Height);
    setAction(action);
}

void CaptionButton::setAction(Action action)
{
    m_action = action;
    setAccessibleName(appearanceOf(action).name);
    update();
}

QSize CaptionButton::sizeHint() const
{
    return {Width, Height};
}

void CaptionButton::paintEvent(QPaintEvent *)
{
    const int iconLeft = (Width - IconSize) / 2;
    const int iconTop = (Height - IconSize) / 2;
    const QRect iconRect(iconLeft, iconTop, IconSize, IconSize);

    QPainter painter(this);
    painter.fillRect(rect(), backgroundColor());
    painter.setRenderHint(QPainter::Antialiasing);
    Theme::drawIcon(painter, appearanceOf(m_action).icon, iconRect, iconColor());
}

QColor CaptionButton::backgroundColor() const
{
    if (!underMouse()) return Theme::FrameBackground;
    return m_action == Action::Close ? Theme::Danger : Theme::Line;
}

QColor CaptionButton::iconColor() const
{
    const bool isOnDanger = m_action == Action::Close && underMouse();
    return isOnDanger ? Theme::OnAccent : Theme::Text;
}
