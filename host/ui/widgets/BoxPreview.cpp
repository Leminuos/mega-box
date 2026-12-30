#include "BoxPreview.h"

#include <QPainter>
#include <QPainterPath>

#include "../Theme.h"

namespace {

constexpr QSize ScreenSize{320, 240};
constexpr int BezelWidth = 12;
constexpr int BezelRadius = 22;
constexpr int ScreenRadius = 6;
constexpr QColor BezelColor{0x0F, 0x0E, 0x0D};

constexpr QRect MessageIconRect{138, 73, 44, 44};
constexpr QRect MessageTitleRect{0, 125, 320, 24};
constexpr QRect MessageDetailRect{0, 152, 320, 19};

constexpr QColor MessageInfoIcon{0x98, 0xA1, 0xAB};
constexpr QColor MessageErrorIcon{0xFF, 0x91, 0x98};
constexpr QColor MessageDetailText{0xBC, 0xB3, 0xA5};

void fillRounded(QPainter &painter, const QRectF &rect, qreal radius, const QColor &color)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(rect, radius, radius);
}

void drawText(QPainter &painter, const QRect &rect, const QString &text, const QColor &color)
{
    painter.setPen(color);
    painter.drawText(rect, Qt::AlignCenter, text);
}

// Màn hình PC phóng 125% hay 150% thì hình phải phóng theo cỡ lẻ, phóng thẳng làm chữ bị nhòe
QImage scaleSharply(const QImage &image, const QSize &size)
{
    const int factor = (size.width() + image.width() - 1) / image.width();
    const QImage enlarged = image.scaled(image.size() * factor);
    return enlarged.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

} // namespace

BoxPreview::BoxPreview(QWidget *parent) : QWidget(parent)
{
    setAccessibleName("Xem trước màn hình của box");
    setFixedSize(ScreenSize + 2 * QSize(BezelWidth, BezelWidth));
}

void BoxPreview::showMessage(const QString &title, const QString &detail, MessageType type)
{
    m_messageTitle = title;
    m_messageDetail = detail;
    m_messageType = type;
    setAccessibleName(title);
    setAccessibleDescription(detail);
    update();
}

void BoxPreview::setImage(const QImage &image)
{
    m_image = image;
    update();
}

void BoxPreview::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    fillRounded(painter, rect(), BezelRadius, BezelColor);

    const QRectF screen = rect().adjusted(BezelWidth, BezelWidth, -BezelWidth, -BezelWidth);
    QPainterPath screenShape;
    screenShape.addRoundedRect(screen, ScreenRadius, ScreenRadius);
    painter.setClipPath(screenShape);

    painter.translate(screen.topLeft());
    if (m_messageTitle.isEmpty()) drawImage(painter);
    else drawMessage(painter);
}

void BoxPreview::drawImage(QPainter &painter) const
{
    const QRect screen(QPoint(0, 0), ScreenSize);
    if (m_image.isNull()) {
        painter.fillRect(screen, Theme::LogBackground);
        return;
    }

    const QSize pixelSize = (QSizeF(ScreenSize) * devicePixelRatioF()).toSize();
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(screen, scaleSharply(m_image, pixelSize));
}

void BoxPreview::drawMessage(QPainter &painter) const
{
    const bool isError = m_messageType == MessageType::Error;
    painter.fillRect(QRect(QPoint(0, 0), ScreenSize), Theme::LogBackground);
    Theme::drawIcon(
        painter,
        "usb",
        MessageIconRect,
        isError ? MessageErrorIcon : MessageInfoIcon
    );

    painter.setFont(Theme::font(Theme::TextStyle::CardTitle));
    drawText(painter, MessageTitleRect, m_messageTitle, Theme::LogText);
    painter.setFont(Theme::font(Theme::TextStyle::Small));
    drawText(painter, MessageDetailRect, m_messageDetail, MessageDetailText);
}
