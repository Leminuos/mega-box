#include "ApplyBar.h"

#include <QHBoxLayout>
#include <QPainter>

#include "../Theme.h"
#include "Button.h"
#include "StatusDot.h"
#include "TextLabel.h"

namespace {

constexpr int Height = 60;
constexpr int HorizontalMargin = 28;
constexpr int ItemGap = 10;

} // namespace

ApplyBar::ApplyBar(QWidget *parent)
    : QWidget(parent),
      m_dot(new StatusDot(Theme::Accent)),
      m_text(new TextLabel({}, Theme::TextStyle::BodyBold)),
      m_discardButton(new Button("Bỏ thay đổi")),
      m_applyButton(new Button("Áp dụng lên box", Button::Variant::Primary))
{
    setFixedHeight(Height);
    connect(m_discardButton, &Button::clicked, this, &ApplyBar::discardRequested);
    connect(m_applyButton, &Button::clicked, this, &ApplyBar::applyRequested);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(HorizontalMargin, 0, HorizontalMargin, 0);
    layout->setSpacing(ItemGap);
    layout->addWidget(m_dot);
    layout->addWidget(m_text);
    layout->addStretch();
    layout->addWidget(m_discardButton);
    layout->addWidget(m_applyButton);
}

void ApplyBar::setState(int changeCount, const QString &idleText)
{
    const bool hasChanges = changeCount > 0;
    m_dot->setVisible(hasChanges);
    m_text->setColor(hasChanges ? Theme::Text : Theme::TextMuted);
    m_text->setText(
        hasChanges ? QString("%1 thay đổi chưa áp dụng").arg(changeCount) : idleText
    );
    m_discardButton->setEnabled(hasChanges);
    m_applyButton->setEnabled(hasChanges);
}

void ApplyBar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Theme::Surface);
    painter.fillRect(0, 0, width(), 1, Theme::Line);
}
