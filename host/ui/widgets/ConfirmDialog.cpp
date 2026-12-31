#include "ConfirmDialog.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QVBoxLayout>

#include "../Theme.h"
#include "Button.h"
#include "TextLabel.h"

namespace {

constexpr int PanelWidth = 480;
constexpr int PanelPadding = 28;
constexpr int PanelGap = 16;
constexpr int ButtonTop = 4;
constexpr int ButtonGap = 10;

} // namespace

ConfirmDialog::ConfirmDialog(
    const QString &title,
    const QString &message,
    const QString &confirmText,
    QWidget *parent
)
    : Overlay(parent),
      m_cancelButton(new Button("Hủy")),
      m_confirmButton(new Button(confirmText, Button::Variant::Danger))
{
    setAccessibleName(title);
    connect(m_cancelButton, &Button::clicked, this, &ConfirmDialog::cancel);
    connect(m_confirmButton, &Button::clicked, this, &ConfirmDialog::confirm);

    setPanel(createPanel(title, message));
}

void ConfirmDialog::open()
{
    openWithFocus(m_cancelButton);
}

void ConfirmDialog::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        (m_confirmButton->hasFocus() ? m_confirmButton : m_cancelButton)->click();
        break;
    default:
        Overlay::keyPressEvent(event);
    }
}

void ConfirmDialog::confirm()
{
    cancel();
    emit confirmed();
}

QWidget *ConfirmDialog::createPanel(const QString &title, const QString &message)
{
    auto *messageLabel = new TextLabel(message);
    messageLabel->setWordWrap(true);

    auto *buttons = new QHBoxLayout;
    buttons->setContentsMargins(0, ButtonTop, 0, 0);
    buttons->setSpacing(ButtonGap);
    buttons->addStretch();
    buttons->addWidget(m_cancelButton);
    buttons->addWidget(m_confirmButton);

    auto *panel = new QWidget;
    panel->setFixedWidth(PanelWidth);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(PanelPadding, PanelPadding, PanelPadding, PanelPadding);
    layout->setSpacing(PanelGap);
    layout->addWidget(new TextLabel(title, Theme::TextStyle::GroupTitle));
    layout->addWidget(messageLabel);
    layout->addLayout(buttons);
    return panel;
}
