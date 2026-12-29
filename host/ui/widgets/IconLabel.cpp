#include "IconLabel.h"

#include <QPainter>

#include "../Theme.h"

namespace {

constexpr int Height = 20;
constexpr int IconSize = 16;
constexpr int IconGap = 6;
constexpr int TextLeft = IconSize + IconGap;

} // namespace

IconLabel::IconLabel(
    const QString &icon,
    const QString &text,
    const QColor &color,
    QWidget *parent
)
    : QWidget(parent),
      m_icon(icon),
      m_text(text),
      m_color(color)
{
    QFont textFont = Theme::font(Theme::TextStyle::Note);
    textFont.setWeight(QFont::Bold);
    setFont(textFont);
    setAccessibleName(text);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize IconLabel::sizeHint() const
{
    return {TextLeft + fontMetrics().horizontalAdvance(m_text), Height};
}

void IconLabel::paintEvent(QPaintEvent *)
{
    const QRect iconRect(0, (height() - IconSize) / 2, IconSize, IconSize);
    const QRect textRect = rect().adjusted(TextLeft, 0, 0, 0);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    Theme::drawIcon(painter, m_icon, iconRect, m_color);
    painter.setPen(m_color);
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, m_text);
}
