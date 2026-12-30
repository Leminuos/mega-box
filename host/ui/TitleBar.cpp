#include "TitleBar.h"

#include <QApplication>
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
      m_window(window)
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
    layout->addWidget(createCloseButton());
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

CaptionButton *TitleBar::createCloseButton()
{
    auto *button = new CaptionButton(CaptionButton::Action::Close, this);
    connect(button, &CaptionButton::clicked, m_window, &QWidget::close);
    return button;
}
