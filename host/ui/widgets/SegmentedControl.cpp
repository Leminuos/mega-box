#include "SegmentedControl.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr int Height = 40;
constexpr int Padding = 3;
constexpr int SegmentGap = 2;
constexpr int SegmentPadding = 14;
constexpr int Radius = 12;
constexpr int SegmentRadius = 9;

} // namespace

SegmentedControl::SegmentedControl(
    const QString &name,
    const QStringList &items,
    QWidget *parent
)
    : QWidget(parent),
      m_items(items),
      m_focusOutline(new FocusOutline(this))
{
    // Đo theo chữ đậm nhất để bề rộng không đổi khi chọn
    QFont selectedFont = Theme::font(Theme::TextStyle::BodyBold);
    selectedFont.setWeight(QFont::ExtraBold);
    setFont(selectedFont);

    setAccessibleName(name);
    setAccessibleDescription(items.value(0));
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void SegmentedControl::setItems(const QStringList &items, int current)
{
    m_items = items;
    m_currentIndex = current;
    setAccessibleDescription(items.value(current));
    updateGeometry();
    update();
}

int SegmentedControl::currentIndex() const
{
    return m_currentIndex;
}

void SegmentedControl::setCurrentIndex(int index)
{
    if (index < 0 || index >= m_items.size() || index == m_currentIndex) return;

    m_currentIndex = index;
    setAccessibleDescription(m_items.at(index));
    update();
    emit currentIndexChanged(index);
}

QSize SegmentedControl::sizeHint() const
{
    const int lastIndex = int(m_items.size()) - 1;
    return {segmentRect(lastIndex).right() + 1 + Padding, Height};
}

void SegmentedControl::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    drawBackground(painter);
    for (int i = 0; i < m_items.size(); ++i)
        drawSegment(painter, i);
}

void SegmentedControl::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) return;

    for (int i = 0; i < m_items.size(); ++i) {
        if (segmentRect(i).contains(event->position().toPoint())) setCurrentIndex(i);
    }
}

void SegmentedControl::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Left:
        setCurrentIndex(m_currentIndex - 1);
        break;
    case Qt::Key_Right:
        setCurrentIndex(m_currentIndex + 1);
        break;
    default:
        QWidget::keyPressEvent(event);
    }
}

void SegmentedControl::focusInEvent(QFocusEvent *event)
{
    QWidget::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void SegmentedControl::focusOutEvent(QFocusEvent *event)
{
    QWidget::focusOutEvent(event);
    m_focusOutline->focusOut();
}

int SegmentedControl::segmentWidth(int index) const
{
    return fontMetrics().horizontalAdvance(m_items.at(index)) + 2 * SegmentPadding;
}

QRect SegmentedControl::segmentRect(int index) const
{
    int left = Padding;
    for (int i = 0; i < index; ++i) {
        left += segmentWidth(i) + SegmentGap;
    }
    return {left, Padding, segmentWidth(index), Height - 2 * Padding};
}

void SegmentedControl::drawBackground(QPainter &painter) const
{
    const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(Theme::Line);
    painter.setBrush(Theme::SurfaceAlt);
    painter.drawRoundedRect(frame, Radius - 0.5, Radius - 0.5);
}

void SegmentedControl::drawSegment(QPainter &painter, int index) const
{
    const bool isCurrent = index == m_currentIndex;
    const QRect segment = segmentRect(index);
    QFont textFont = font();

    if (isCurrent) {
        const QRectF frame = QRectF(segment).adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setPen(Theme::Line);
        painter.setBrush(Theme::Surface);
        painter.drawRoundedRect(frame, SegmentRadius, SegmentRadius);
    } else {
        textFont.setWeight(QFont::Bold);
    }

    painter.setFont(textFont);
    painter.setPen(isCurrent ? Theme::AccentText : Theme::TextMuted);
    painter.drawText(segment, Qt::AlignCenter, m_items.at(index));
}
