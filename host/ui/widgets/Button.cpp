#include "Button.h"

#include <QFocusEvent>
#include <QGraphicsDropShadowEffect>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr int Height = 36;
constexpr int HorizontalPadding = 14;
constexpr int IconSize = 16;
constexpr int IconGap = 8;
constexpr int EdgeHeight = 2;
constexpr int ShadowBlur = 5;
constexpr int ShadowOffsetY = 2;
constexpr float ShadowOpacity = 0.25f;
constexpr qreal DisabledOpacity = 0.5;

} // namespace

Button::Button(const QString &text, Variant variant, QWidget *parent)
    : QPushButton(text, parent),
      m_variant(variant),
      m_focusOutline(new FocusOutline(this))
{
    setFont(Theme::font(Theme::TextStyle::BodyBold));
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    if (variant == Variant::Primary) addShadow();
}

void Button::setIconName(const QString &name)
{
    m_iconName = name;
    updateGeometry();
    update();
}

QSize Button::sizeHint() const
{
    return {iconSpace() + textWidth() + 2 * HorizontalPadding, Height};
}

QSize Button::minimumSizeHint() const
{
    return sizeHint();
}

void Button::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        painter.setOpacity(DisabledOpacity);

    if (m_variant == Variant::Primary)
        drawPrimaryBackground(painter);
    else
        drawOutlinedBackground(painter);
    drawContent(painter);
}

void Button::focusInEvent(QFocusEvent *event)
{
    QPushButton::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void Button::focusOutEvent(QFocusEvent *event)
{
    QPushButton::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void Button::addShadow()
{
    QColor color = Theme::Accent;
    color.setAlphaF(ShadowOpacity);

    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(ShadowBlur);
    shadow->setOffset(0, ShadowOffsetY);
    shadow->setColor(color);
    setGraphicsEffect(shadow);
}

bool Button::isHovered() const
{
    return isEnabled() && underMouse();
}

bool Button::hasEdge() const
{
    // Khi nút mờ đi, cạnh nằm dưới sẽ lộ qua mặt nút làm màu bị đục
    return m_variant == Variant::Primary && isEnabled();
}

QRectF Button::faceRect() const
{
    if (!hasEdge()) return rect();
    return rect().adjusted(0, 0, 0, -EdgeHeight);
}

QColor Button::faceColor() const
{
    const bool isPrimary = m_variant == Variant::Primary;
    if (isDown()) return isPrimary ? Theme::AccentEdge : Theme::Line;
    if (isHovered()) return isPrimary ? Theme::AccentHover : Theme::SurfaceAlt;
    return isPrimary ? Theme::Accent : Theme::Surface;
}

QColor Button::borderColor() const
{
    return m_variant == Variant::Danger ? Theme::Danger : Theme::ControlBorder;
}

QColor Button::textColor() const
{
    switch (m_variant) {
    case Variant::Primary:   return Theme::OnAccent;
    case Variant::Secondary: return Theme::Text;
    case Variant::Danger:    return Theme::Danger;
    }
    Q_UNREACHABLE_RETURN({});
}

void Button::drawPrimaryBackground(QPainter &painter) const
{
    painter.setPen(Qt::NoPen);
    if (hasEdge()) {
        painter.setBrush(Theme::AccentEdge);
        painter.drawRoundedRect(rect(), Theme::ButtonRadius, Theme::ButtonRadius);
    }

    painter.setBrush(faceColor());
    painter.drawRoundedRect(faceRect(), Theme::ButtonRadius, Theme::ButtonRadius);
}

void Button::drawOutlinedBackground(QPainter &painter) const
{
    const QRectF frame = faceRect().adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = Theme::ButtonRadius - 0.5;

    painter.setPen(borderColor());
    painter.setBrush(faceColor());
    painter.drawRoundedRect(frame, radius, radius);
}

void Button::drawContent(QPainter &painter) const
{
    const QRectF face = faceRect();
    if (!m_iconName.isEmpty()) {
        const qreal iconLeft = (width() - iconSpace() - textWidth()) / 2.0;
        const qreal iconTop = (face.height() - IconSize) / 2;
        const QRectF iconRect(iconLeft, iconTop, IconSize, IconSize);
        Theme::drawIcon(painter, m_iconName, iconRect, textColor());
    }

    const QRectF textRect = face.adjusted(iconSpace(), 0, 0, 0);
    painter.setPen(textColor());
    painter.drawText(textRect, Qt::AlignCenter | Qt::TextShowMnemonic, text());
}

int Button::iconSpace() const
{
    return m_iconName.isEmpty() ? 0 : IconSize + IconGap;
}

int Button::textWidth() const
{
    return fontMetrics().size(Qt::TextShowMnemonic, text()).width();
}
