#include "IconPicker.h"

#include <QHBoxLayout>

#include "Button.h"
#include "IconButton.h"

namespace {

constexpr int ButtonGap = 6;

const QStringList QuickIcons{
    "macro_app",
    "macro_shortcut",
    "macro_text",
    "macro_terminal",
    "macro_folder",
    "macro_browser",
    "macro_lock",
};

QList<MacroIcon> quickIcons()
{
    QList<MacroIcon> icons;
    for (const QString &name : QuickIcons) {
        if (const std::optional<MacroIcon> icon = MacroIcon::fromName(name)) icons.append(*icon);
    }
    return icons;
}

} // namespace

IconPicker::IconPicker(QWidget *parent)
    : QWidget(parent),
      m_buttonLayout(new QHBoxLayout),
      m_icons(quickIcons())
{
    m_buttonLayout->setSpacing(ButtonGap);
    updateButtons();

    auto *moreButton = new Button("Thêm");
    moreButton->setAccessibleName("Thêm icon");
    connect(moreButton, &Button::clicked, this, &IconPicker::moreRequested);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(ButtonGap);
    layout->addLayout(m_buttonLayout);
    layout->addWidget(moreButton);
    layout->addStretch();
}

void IconPicker::setMacroIcon(const MacroIcon &icon)
{
    m_current = icon;
    QList<MacroIcon> icons = quickIcons();
    if (!icons.contains(icon)) icons.last() = icon;

    if (icons != m_icons) {
        m_icons = icons;
        updateButtons();
        return;
    }
    for (IconButton *button : std::as_const(m_buttons))
        button->setChecked(button->macroIcon() == m_current);
}

void IconPicker::updateButtons()
{
    qDeleteAll(m_buttons);
    m_buttons.clear();
    for (const MacroIcon &icon : std::as_const(m_icons)) {
        auto *button = new IconButton(icon);
        button->setChecked(icon == m_current);
        connect(button, &IconButton::clicked, this, [this, icon] { pick(icon); });
        m_buttonLayout->addWidget(button);
        m_buttons.append(button);
    }
}

void IconPicker::pick(const MacroIcon &icon)
{
    // Giữ nguyên các ô trong hàng để người dùng còn chọn lại được icon trước đó
    m_current = icon;
    for (IconButton *button : std::as_const(m_buttons))
        button->setChecked(button->macroIcon() == icon);
    emit iconPicked(icon);
}
