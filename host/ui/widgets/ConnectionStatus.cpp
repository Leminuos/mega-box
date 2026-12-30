#include "ConnectionStatus.h"

#include <QPainter>

#include "../Theme.h"

namespace {

constexpr int Height = 52;
constexpr int HorizontalPadding = 12;
constexpr int BadgeSize = 22;
constexpr int BadgeGap = 10;
constexpr int RoundBadgeRadius = BadgeSize / 2;
constexpr int SquareBadgeRadius = 6;
constexpr int IconSize = 13;
constexpr int LineHeight = 17;
constexpr int TextTop = (Height - 2 * LineHeight) / 2;
constexpr int TextLeft = HorizontalPadding + BadgeSize + BadgeGap;

} // namespace

ConnectionStatus::ConnectionStatus(QWidget *parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setConnection(Device::State::Disconnected, {});
}

void ConnectionStatus::setConnection(Device::State state, const QString &portName)
{
    m_badgeRadius = SquareBadgeRadius;

    switch (state) {
    case Device::State::Connected:
        m_wasConnected = true;
        m_badgeRadius = RoundBadgeRadius;
        m_icon = "status_connected";
        m_iconColor = Theme::Good;
        m_title = "Đã kết nối";
        m_detail = "USB · " + portName;
        break;
    case Device::State::Connecting:
        m_badgeRadius = RoundBadgeRadius;
        m_icon = "status_connecting";
        m_iconColor = Theme::Warning;
        m_title = "Đang kết nối";
        m_detail = "USB · " + portName;
        break;
    case Device::State::Disconnected:
        m_icon = "status_disconnected";
        m_iconColor = m_wasConnected ? Theme::Danger : Theme::TextMuted;
        m_title = m_wasConnected ? "Mất kết nối" : "Chưa kết nối";
        m_detail = m_wasConnected ? "Đang tìm lại box" : "Cắm cáp USB";
        break;
    case Device::State::PortBusy:
        m_icon = "status_error";
        m_iconColor = Theme::Danger;
        m_title = "Lỗi kết nối";
        m_detail = portName + " đang bận";
        break;
    case Device::State::Incompatible:
        m_icon = "status_error";
        m_iconColor = Theme::Danger;
        m_title = "Lỗi kết nối";
        m_detail = "Khác phiên bản";
        break;
    }

    setAccessibleName(m_title);
    setAccessibleDescription(m_detail);
    updateToolTip();
    update();
}

void ConnectionStatus::setCompact(bool isCompact)
{
    if (m_isCompact == isCompact) return;

    m_isCompact = isCompact;
    updateToolTip();
    updateGeometry();
    update();
}

QSize ConnectionStatus::sizeHint() const
{
    return {BadgeSize + 2 * HorizontalPadding, Height};
}

void ConnectionStatus::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    drawBackground(painter);
    drawIcon(painter);
    if (!m_isCompact) drawText(painter);
}

void ConnectionStatus::updateToolTip()
{
    setToolTip(m_isCompact ? m_title + "\n" + m_detail : QString());
}

void ConnectionStatus::drawBackground(QPainter &painter) const
{
    const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = Theme::CardRadius - 0.5;
    painter.setPen(Theme::Line);
    painter.setBrush(Theme::Surface);
    painter.drawRoundedRect(frame, radius, radius);
}

void ConnectionStatus::drawIcon(QPainter &painter) const
{
    const qreal left = m_isCompact ? (width() - BadgeSize) / 2.0 : HorizontalPadding;
    const QRectF badge(left, (height() - BadgeSize) / 2.0, BadgeSize, BadgeSize);
    QRectF iconRect(0, 0, IconSize, IconSize);
    iconRect.moveCenter(badge.center());

    painter.setPen(Qt::NoPen);
    painter.setBrush(m_iconColor);
    painter.drawRoundedRect(badge, m_badgeRadius, m_badgeRadius);
    Theme::drawIcon(painter, m_icon, iconRect, Theme::Surface);
}

void ConnectionStatus::drawText(QPainter &painter) const
{
    const int textWidth = width() - TextLeft - HorizontalPadding;
    const QRect titleRect(TextLeft, TextTop, textWidth, LineHeight);
    QFont titleFont = Theme::font(Theme::TextStyle::Note);
    titleFont.setWeight(QFont::ExtraBold);
    painter.setFont(titleFont);
    painter.setPen(Theme::Text);
    painter.drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, m_title);

    QFont detailFont = Theme::font(Theme::TextStyle::Small);
    detailFont.setWeight(QFont::DemiBold);
    painter.setFont(detailFont);
    painter.setPen(Theme::TextMuted);
    painter.drawText(
        titleRect.translated(0, LineHeight),
        Qt::AlignLeft | Qt::AlignVCenter,
        m_detail
    );
}
