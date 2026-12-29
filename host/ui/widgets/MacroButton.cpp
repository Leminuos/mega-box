#include "MacroButton.h"

#include <QFocusEvent>
#include <QGraphicsDropShadowEffect>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr int EdgeHeight = 2;
constexpr int TextHeight = 20;
constexpr int TextMargin = 6;
constexpr int DashWidth = 2;

constexpr int FullBadgeSize = 52;
constexpr int FullGap = 10;
constexpr int FullMinHeight = 96;
constexpr int CompactBadgeSize = 32;
constexpr int CompactGap = 4;
constexpr int CompactMinHeight = 62;

constexpr qreal BadgeRadiusRatio = 16.0 / 52;
constexpr qreal IconRatio = 28.0 / 52;

constexpr int ShadowBlur = 6;
constexpr int ShadowOffsetY = 3;
constexpr float ShadowOpacity = 0.1f;

} // namespace

MacroButton::MacroButton(
    const QString &icon,
    const QString &title,
    Variant variant,
    QWidget *parent
)
    : QAbstractButton(parent),
      m_icon(icon),
      m_title(title),
      m_variant(variant),
      m_focusOutline(new FocusOutline(this))
{
    // Không dùng setText() vì dấu '&' trong tên sẽ bị hiểu là phím tắt
    setAccessibleName(variant == Variant::Key ? "Sửa nút " + title : title);
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

    if (variant == Variant::Key) addShadow();
}

QSize MacroButton::sizeHint() const
{
    return {FullMinHeight, FullMinHeight};
}

QSize MacroButton::minimumSizeHint() const
{
    return {CompactMinHeight, CompactMinHeight};
}

void MacroButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (m_variant == Variant::Key) drawKeyBackground(painter);
    else drawAddBackground(painter);
    drawContent(painter);
}

void MacroButton::focusInEvent(QFocusEvent *event)
{
    QAbstractButton::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void MacroButton::focusOutEvent(QFocusEvent *event)
{
    QAbstractButton::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void MacroButton::addShadow()
{
    QColor color = Theme::Text;
    color.setAlphaF(ShadowOpacity);

    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(ShadowBlur);
    shadow->setOffset(0, ShadowOffsetY);
    shadow->setColor(color);
    setGraphicsEffect(shadow);
}

void MacroButton::drawKeyBackground(QPainter &painter) const
{
    const bool isHovered = underMouse() || isDown();
    const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const QRectF face = QRectF(rect()).adjusted(1, 1, -1, -1 - EdgeHeight);

    painter.setPen(Theme::Line);
    painter.setBrush(Theme::SurfaceEdge);
    painter.drawRoundedRect(frame, Theme::CardRadius, Theme::CardRadius);

    painter.setPen(Qt::NoPen);
    painter.setBrush(isHovered ? Theme::SurfaceAlt : Theme::Surface);
    painter.drawRoundedRect(face, Theme::CardRadius - 1, Theme::CardRadius - 1);
}

void MacroButton::drawAddBackground(QPainter &painter) const
{
    const qreal inset = DashWidth / 2.0;
    const QRectF frame = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
    const qreal radius = Theme::CardRadius - inset;

    painter.setPen(QPen(Theme::ControlBorder, DashWidth, Qt::DashLine));
    painter.setBrush(underMouse() ? QBrush(Theme::SurfaceAlt) : Qt::NoBrush);
    painter.drawRoundedRect(frame, radius, radius);
}

void MacroButton::drawContent(QPainter &painter) const
{
    const bool isTall = height() >= FullMinHeight;
    const int badgeSize = isTall ? FullBadgeSize : CompactBadgeSize;
    const int gap = isTall ? FullGap : CompactGap;
    const int pressOffset = isDown() ? 1 : 0;
    const int faceHeight = height() - EdgeHeight;
    const int badgeTop = (faceHeight - badgeSize - gap - TextHeight) / 2 + pressOffset;
    drawIcon(painter, QRectF((width() - badgeSize) / 2.0, badgeTop, badgeSize, badgeSize));

    const int textTop = badgeTop + badgeSize + gap;
    const QRect textRect(TextMargin, textTop, width() - 2 * TextMargin, TextHeight);
    painter.setFont(Theme::font(Theme::TextStyle::BodyBold));
    painter.setPen(m_variant == Variant::Key ? Theme::Text : Theme::TextMuted);

    const QString visibleTitle =
        painter.fontMetrics().elidedText(m_title, Qt::ElideRight, textRect.width());
    painter.drawText(textRect, Qt::AlignCenter, visibleTitle);
}

void MacroButton::drawIcon(QPainter &painter, const QRectF &badge) const
{
    const bool isKey = m_variant == Variant::Key;
    if (isKey) {
        const qreal radius = badge.width() * BadgeRadiusRatio;
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::AccentSoft);
        painter.drawRoundedRect(badge, radius, radius);
    }

    QRectF iconRect(QPointF(0, 0), badge.size() * IconRatio);
    iconRect.moveCenter(badge.center());
    Theme::drawIcon(painter, m_icon, iconRect, isKey ? Theme::AccentText : Theme::TextMuted);
}
