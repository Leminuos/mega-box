#include "PercentLabel.h"

#include "Slider.h"

namespace {

constexpr int Width = 40;

} // namespace

PercentLabel::PercentLabel(const Slider *slider, QWidget *parent)
    : TextLabel(QString(), Theme::TextStyle::BodyBold, Theme::Text, parent)
{
    setFixedWidth(Width);
    setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    showPercent(slider->value());
    connect(slider, &Slider::valueChanged, this, &PercentLabel::showPercent);
}

void PercentLabel::showPercent(int percent)
{
    setText(QString("%1%").arg(percent));
}
