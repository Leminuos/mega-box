#include "ComboBox.h"

#include <QAbstractItemView>
#include <QFocusEvent>
#include <QPainter>
#include <QWheelEvent>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr int Height = 36;
constexpr int HorizontalPadding = 10;
constexpr int IconSize = 16;
constexpr int IconGap = 8;
constexpr int ListItemHeight = 32;
constexpr qreal DisabledOpacity = 0.5;

} // namespace

ComboBox::ComboBox(const QString &name, const QStringList &items, QWidget *parent)
    : QComboBox(parent),
      m_focusOutline(new FocusOutline(this))
{
    setAccessibleName(name);
    setFont(Theme::font(Theme::TextStyle::BodyBold));
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setUpPalette();
    setItems(items);
}

void ComboBox::setItems(const QStringList &items)
{
    clear();
    addItems(items);
    for (int i = 0; i < count(); ++i)
        setItemData(i, QSize(0, ListItemHeight), Qt::SizeHintRole);
}

QSize ComboBox::sizeHint() const
{
    return {HorizontalPadding + widestItem() + IconGap + IconSize + HorizontalPadding, Height};
}

void ComboBox::paintEvent(QPaintEvent *)
{
    const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = Theme::ButtonRadius - 0.5;
    const int iconLeft = width() - HorizontalPadding - IconSize;
    const QRect iconRect(iconLeft, (height() - IconSize) / 2, IconSize, IconSize);
    const int textWidth = iconLeft - IconGap - HorizontalPadding;
    const QRect textRect(HorizontalPadding, 0, textWidth, height());
    const QString text = fontMetrics().elidedText(currentText(), Qt::ElideRight, textWidth);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled()) painter.setOpacity(DisabledOpacity);
    painter.setPen(Theme::ControlBorder);
    painter.setBrush(isEnabled() && underMouse() ? Theme::SurfaceAlt : Theme::Surface);
    painter.drawRoundedRect(frame, radius, radius);

    painter.setPen(Theme::Text);
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, text);
    Theme::drawIcon(painter, "chevron_down", iconRect, Theme::Text);
}

void ComboBox::focusInEvent(QFocusEvent *event)
{
    QComboBox::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void ComboBox::focusOutEvent(QFocusEvent *event)
{
    QComboBox::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void ComboBox::wheelEvent(QWheelEvent *event)
{
    // Để trang nhận sự kiện cuộn, tránh đổi giá trị ngoài ý muốn
    event->ignore();
}

void ComboBox::setUpPalette()
{
    QPalette listPalette = view()->palette();
    listPalette.setColor(QPalette::Highlight, Theme::AccentSoft);
    listPalette.setColor(QPalette::HighlightedText, Theme::AccentText);
    view()->setPalette(listPalette);
}

int ComboBox::widestItem() const
{
    int widest = 0;
    for (int i = 0; i < count(); ++i)
        widest = qMax(widest, fontMetrics().horizontalAdvance(itemText(i)));
    return widest;
}
