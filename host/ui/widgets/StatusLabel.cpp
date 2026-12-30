#include "StatusLabel.h"

#include <QPainter>

#include "../Theme.h"

namespace {

constexpr int Height = 30;
constexpr int Radius = 14;
constexpr int HorizontalPadding = 12;
constexpr int IconSize = 16;
constexpr int IconGap = 7;
constexpr int TextLeft = HorizontalPadding + IconSize + IconGap;

struct Appearance {
    QString text;
    QString icon;
    QColor foreground;
    QColor background;
};

Appearance appearanceOf(StatusLabel::State state)
{
    switch (state) {
    case StatusLabel::State::Connected:
        return {"Đã kết nối", "status_connected", Theme::Good, Theme::GoodSoft};
    case StatusLabel::State::Connecting:
        return {"Đang kết nối", "status_connecting", Theme::Warning, Theme::WarningSoft};
    case StatusLabel::State::Disconnected:
        return {"Chưa kết nối", "status_disconnected", Theme::Text, Theme::Line};
    case StatusLabel::State::Error:
        return {"Lỗi", "status_error", Theme::Danger, Theme::DangerSoft};
    case StatusLabel::State::Updating:
        return {"Đang cập nhật", "status_updating", Theme::AccentText, Theme::AccentSoft};
    }
    Q_UNREACHABLE_RETURN({});
}

} // namespace

StatusLabel::StatusLabel(State state, QWidget *parent) : QWidget(parent)
{
    QFont font = Theme::font(Theme::TextStyle::Body);
    font.setWeight(QFont::ExtraBold);
    setFont(font);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setState(state);
}

void StatusLabel::setState(State state)
{
    m_state = state;
    setAccessibleName(text());
    updateGeometry();
    update();
}

void StatusLabel::setText(const QString &text)
{
    m_text = text;
    setState(m_state);
}

QSize StatusLabel::sizeHint() const
{
    const int textWidth = fontMetrics().horizontalAdvance(text());
    return {TextLeft + textWidth + HorizontalPadding, Height};
}

void StatusLabel::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    drawBackground(painter);
    drawIcon(painter);
    drawText(painter);
}

QString StatusLabel::text() const
{
    return m_text.isEmpty() ? appearanceOf(m_state).text : m_text;
}

void StatusLabel::drawBackground(QPainter &painter) const
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(appearanceOf(m_state).background);
    painter.drawRoundedRect(rect(), Radius, Radius);
}

void StatusLabel::drawIcon(QPainter &painter) const
{
    const Appearance appearance = appearanceOf(m_state);
    const qreal iconTop = (height() - IconSize) / 2.0;
    const QRectF iconRect(HorizontalPadding, iconTop, IconSize, IconSize);
    Theme::drawIcon(painter, appearance.icon, iconRect, appearance.foreground);
}

void StatusLabel::drawText(QPainter &painter) const
{
    const QRect textRect = rect().adjusted(TextLeft, 0, 0, 0);
    painter.setPen(appearanceOf(m_state).foreground);
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, text());
}
