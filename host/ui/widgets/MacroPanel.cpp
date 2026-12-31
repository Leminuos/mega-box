#include "MacroPanel.h"

#include <QHBoxLayout>
#include <QPainter>

#include "../Theme.h"
#include "MacroButton.h"

namespace {

constexpr int Radius = 20;
constexpr int KeyGap = 12;
constexpr int FullPadding = 12;
constexpr int CompactPadding = 8;
constexpr int FullMinHeight = 120;

} // namespace

MacroPanel::MacroPanel(QWidget *parent) : QWidget(parent), m_layout(new QHBoxLayout(this))
{
    m_layout->setSpacing(KeyGap);
    m_layout->setContentsMargins(CompactPadding, CompactPadding, CompactPadding, CompactPadding);
}

void MacroPanel::setPage(const MacroLayout::Page &page)
{
    qDeleteAll(m_buttons);
    m_buttons.clear();

    bool hasEmptySlot = false;
    for (const std::optional<MacroKey> &key : page) {
        if (key) addButton(new MacroButton(key->icon.source(), key->name));
        else hasEmptySlot = true;
    }
    if (hasEmptySlot) {
        addButton(new MacroButton("macro_add", "Thêm nút", MacroButton::Variant::Add));
    }
}

void MacroPanel::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::FrameBackground);
    painter.drawRoundedRect(rect(), Radius, Radius);
}

void MacroPanel::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    const int padding = height() >= FullMinHeight ? FullPadding : CompactPadding;
    m_layout->setContentsMargins(padding, padding, padding, padding);
}

void MacroPanel::addButton(MacroButton *button)
{
    connect(button, &MacroButton::clicked, this, &MacroPanel::editRequested);
    m_layout->addWidget(button, 1);
    m_buttons.append(button);
}
