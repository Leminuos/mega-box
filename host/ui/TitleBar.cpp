#include "TitleBar.h"

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QPainter>

#include "Theme.h"
#include "widgets/CaptionButton.h"

namespace {

constexpr int Height = 36;
constexpr int LogoLeft = 14;
constexpr int LogoSize = 18;
constexpr int LogoRadius = 5;
constexpr int LogoScreenWidth = 10;
constexpr int LogoScreenHeight = 7;
constexpr int LogoScreenRadius = 2;
constexpr int TextGap = 10;
constexpr int TextLeft = LogoLeft + LogoSize + TextGap;

void drawLogo(QPainter &painter)
{
    const QRectF logo(LogoLeft, (Height - LogoSize) / 2, LogoSize, LogoSize);
    QRectF screen(0, 0, LogoScreenWidth, LogoScreenHeight);
    screen.moveCenter(logo.center());

    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::Accent);
    painter.drawRoundedRect(logo, LogoRadius, LogoRadius);
    painter.setBrush(Theme::OnAccent);
    painter.drawRoundedRect(screen, LogoScreenRadius, LogoScreenRadius);
}

} // namespace

TitleBar::TitleBar(QWidget *window)
    : QWidget(window),
      m_window(window),
      m_maximizeButton(createMaximizeButton())
{
    QFont font = Theme::font(Theme::TextStyle::Note);
    font.setWeight(QFont::Bold);
    setFont(font);
    setFixedHeight(Height);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addStretch();
    layout->addWidget(createMinimizeButton());
    layout->addWidget(m_maximizeButton);
    layout->addWidget(createCloseButton());

    window->installEventFilter(this);
}

bool TitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::WindowStateChange) updateMaximizeButton();
    return QWidget::eventFilter(watched, event);
}

void TitleBar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Theme::FrameBackground);
    painter.setRenderHint(QPainter::Antialiasing);
    drawLogo(painter);

    const QRect textRect = rect().adjusted(TextLeft, 0, 0, 0);
    painter.setPen(Theme::Text);
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, QApplication::applicationName());
}

CaptionButton *TitleBar::createMinimizeButton()
{
    auto *button = new CaptionButton(CaptionButton::Action::Minimize, this);
    connect(button, &CaptionButton::clicked, m_window, &QWidget::showMinimized);
    return button;
}

CaptionButton *TitleBar::createMaximizeButton()
{
    auto *button = new CaptionButton(CaptionButton::Action::Maximize, this);
    connect(button, &CaptionButton::clicked, this, &TitleBar::toggleMaximized);
    return button;
}

CaptionButton *TitleBar::createCloseButton()
{
    auto *button = new CaptionButton(CaptionButton::Action::Close, this);
    connect(button, &CaptionButton::clicked, m_window, &QWidget::close);
    return button;
}

void TitleBar::toggleMaximized()
{
    if (m_window->isMaximized()) m_window->showNormal();
    else m_window->showMaximized();
}

void TitleBar::updateMaximizeButton()
{
    const bool isMaximized = m_window->isMaximized();
    m_maximizeButton->setAction(
        isMaximized ? CaptionButton::Action::Restore : CaptionButton::Action::Maximize
    );
}
