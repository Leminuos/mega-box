#include "ConfirmDialog.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QVBoxLayout>

#include "../Theme.h"
#include "Button.h"
#include "TextLabel.h"

namespace {

constexpr int PanelWidth = 480;
constexpr int PanelPadding = 28;
constexpr int PanelRadius = 20;
constexpr int PanelGap = 16;
constexpr int ButtonTop = 4;
constexpr int ButtonGap = 10;
constexpr QColor Backdrop{20, 17, 13, 140};

} // namespace

ConfirmDialog::ConfirmDialog(
    const QString &title,
    const QString &message,
    const QString &confirmText,
    QWidget *parent
)
    : QWidget(parent),
      m_cancelButton(new Button("Hủy")),
      m_confirmButton(new Button(confirmText, Button::Variant::Danger)),
      m_panel(createPanel(title, message))
{
    setAccessibleName(title);
    connect(m_cancelButton, &Button::clicked, this, &ConfirmDialog::cancel);
    connect(m_confirmButton, &Button::clicked, this, &ConfirmDialog::confirm);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_panel, 0, Qt::AlignCenter);
    hide();
}

void ConfirmDialog::open()
{
    m_previousFocus = QApplication::focusWidget();
    raise();
    show();
    m_cancelButton->setFocus(Qt::TabFocusReason);
}

void ConfirmDialog::cancel()
{
    if (isHidden()) return;

    hide();
    if (m_previousFocus) m_previousFocus->setFocus();
}

void ConfirmDialog::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Backdrop);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::Surface);
    painter.drawRoundedRect(m_panel->geometry(), PanelRadius, PanelRadius);
}

void ConfirmDialog::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        cancel();
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        (m_confirmButton->hasFocus() ? m_confirmButton : m_cancelButton)->click();
        break;
    default:
        QWidget::keyPressEvent(event);
    }
}

bool ConfirmDialog::focusNextPrevChild(bool next)
{
    // Chỉ chuyển qua lại giữa hai nút, không để focus ra phần cửa sổ phía sau
    Button *target = m_cancelButton->hasFocus() ? m_confirmButton : m_cancelButton;
    target->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
    return true;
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
