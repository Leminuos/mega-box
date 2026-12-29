#include "NavButton.h"

#include <QFocusEvent>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr int Height = 40;
constexpr int HorizontalPadding = 12;
constexpr int IconSize = 20;
constexpr int IconGap = 12;
constexpr int TitleLeft = HorizontalPadding + IconSize + IconGap;
constexpr int DotSize = 8;

} // namespace

NavButton::NavButton(const QString &icon, const QString &title, QWidget *parent)
    : QAbstractButton(parent),
      m_icon(icon),
      m_title(title),
      m_focusOutline(new FocusOutline(this))
{
    // Không dùng setText() vì dấu '&' trong tên sẽ bị hiểu là phím tắt
    setAccessibleName(title);
    setAttribute(Qt::WA_Hover);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    updateFocusPolicy();
    connect(this, &NavButton::toggled, this, &NavButton::updateFocusPolicy);
}

void NavButton::setCompact(bool isCompact)
{
    if (m_isCompact == isCompact) return;

    m_isCompact = isCompact;
    setToolTip(isCompact ? m_title : QString());
    updateGeometry();
    update();
}

void NavButton::setNotice(const QString &notice)
{
    m_notice = notice;
    setAccessibleDescription(notice);
    update();
}

QSize NavButton::sizeHint() const
{
    if (m_isCompact) return {Height, Height};

    const int titleWidth = fontMetrics().horizontalAdvance(m_title);
    return {TitleLeft + titleWidth + HorizontalPadding, Height};
}

void NavButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    drawBackground(painter);
    Theme::drawIcon(painter, m_icon, iconRect(), contentColor());
    if (m_isCompact) return;

    drawTitle(painter);
    if (!m_notice.isEmpty()) drawNotice(painter);
}

void NavButton::focusInEvent(QFocusEvent *event)
{
    QAbstractButton::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void NavButton::focusOutEvent(QFocusEvent *event)
{
    QAbstractButton::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void NavButton::updateFocusPolicy()
{
    // Phím Tab chỉ dừng ở mục đang chọn, đổi mục bằng phím mũi tên
    setFocusPolicy(isChecked() ? Qt::StrongFocus : Qt::ClickFocus);
}

QRect NavButton::iconRect() const
{
    const int left = m_isCompact ? (width() - IconSize) / 2 : HorizontalPadding;
    const int top = (height() - IconSize) / 2;
    return {left, top, IconSize, IconSize};
}

QColor NavButton::backgroundColor() const
{
    if (isChecked()) return Theme::AccentSoft;
    if (underMouse()) return Theme::SurfaceAlt;
    return Qt::transparent;
}

QColor NavButton::contentColor() const
{
    if (isChecked()) return Theme::AccentText;
    if (underMouse()) return Theme::Text;
    return Theme::TextMuted;
}

void NavButton::drawBackground(QPainter &painter) const
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(backgroundColor());
    painter.drawRoundedRect(rect(), Theme::ButtonRadius, Theme::ButtonRadius);
}

void NavButton::drawTitle(QPainter &painter) const
{
    QFont font = Theme::font(Theme::TextStyle::Body);
    if (isChecked()) font.setWeight(QFont::ExtraBold);

    const QRect titleRect = rect().adjusted(TitleLeft, 0, 0, 0);
    painter.setFont(font);
    painter.setPen(contentColor());
    painter.drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, m_title);
}

void NavButton::drawNotice(QPainter &painter) const
{
    const int left = width() - HorizontalPadding - DotSize;
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::Accent);
    painter.drawEllipse(left, (height() - DotSize) / 2, DotSize, DotSize);
}
