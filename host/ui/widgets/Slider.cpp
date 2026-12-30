#include "Slider.h"

#include <QFocusEvent>
#include <QPainter>
#include <QStyleOptionSlider>
#include <QWheelEvent>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

constexpr QSize SliderSize{170, 20};
constexpr int MaxValue = 100;
constexpr int TrackHeight = 6;
constexpr qreal TrackRadius = TrackHeight / 2.0;
constexpr qreal DisabledOpacity = 0.5;

} // namespace

Slider::Slider(const QString &name, QWidget *parent)
    : QSlider(Qt::Horizontal, parent),
      m_focusOutline(new FocusOutline(this))
{
    setAccessibleName(name);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(SliderSize);
    setRange(0, MaxValue);

    connect(this, &QSlider::actionTriggered, this, &Slider::handleAction);
    connect(this, &QSlider::sliderReleased, this, [this] { emit valueEdited(value()); });
}

void Slider::showValue(int value)
{
    if (!isSliderDown()) setValue(value);
}

void Slider::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    if (!isEnabled()) painter.setOpacity(DisabledOpacity);

    drawTrack(painter);
    drawKnob(painter);
}

void Slider::focusInEvent(QFocusEvent *event)
{
    QSlider::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void Slider::focusOutEvent(QFocusEvent *event)
{
    QSlider::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void Slider::wheelEvent(QWheelEvent *event)
{
    // Để trang nhận sự kiện cuộn, tránh đổi giá trị ngoài ý muốn
    event->ignore();
}

void Slider::handleAction(int action)
{
    // Kéo chuột thì chờ thả tay. Lúc này value() chưa đổi, vị trí mới nằm ở sliderPosition()
    if (action != SliderMove) emit valueEdited(sliderPosition());
}

QRectF Slider::knobRect() const
{
    QStyleOptionSlider option;
    initStyleOption(&option);
    return style()->subControlRect(
        QStyle::CC_Slider,
        &option,
        QStyle::SC_SliderHandle,
        this
    );
}

void Slider::drawTrack(QPainter &painter) const
{
    const QRectF track(0, (height() - TrackHeight) / 2.0, width(), TrackHeight);
    painter.setBrush(Theme::Line);
    painter.drawRoundedRect(track, TrackRadius, TrackRadius);

    QRectF filledTrack = track;
    filledTrack.setRight(knobRect().center().x());
    painter.setBrush(Theme::Accent);
    painter.drawRoundedRect(filledTrack, TrackRadius, TrackRadius);
}

void Slider::drawKnob(QPainter &painter) const
{
    painter.setBrush(isSliderDown() ? Theme::AccentEdge : Theme::Accent);
    painter.drawEllipse(knobRect());
}
