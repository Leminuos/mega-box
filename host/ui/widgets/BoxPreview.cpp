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

constexpr int ScreenMargin = 8;
constexpr int StatusBarHeight = 20;
constexpr int LineHeight = 19;
constexpr int WeatherTop = 24;
constexpr QSize WeatherSize{304, 98};
constexpr int WeatherMargin = 14;
constexpr int CardTop = 130;
constexpr QSize CardSize{148, 86};
constexpr int CardGap = 8;
constexpr int CardPadding = 10;
constexpr int KeyEdgeHeight = 2;

constexpr QRect MessageIconRect{138, 73, 44, 44};
constexpr QRect MessageTitleRect{0, 125, 320, 24};
constexpr QRect MessageDetailRect{0, 152, 320, LineHeight};

constexpr QColor KeyOutline{0xE6, 0xDF, 0xD1};
constexpr QColor Track{0xE4, 0xDE, 0xD1};
constexpr QColor SwipeHandle{0xD9, 0xD0, 0xBF};
constexpr QColor SunnyBackground{0xFF, 0xD2, 0x7A};
constexpr QColor SunnyOuterCircle{0xFF, 0xC9, 0x5E};
constexpr QColor SunnyInnerCircle{0xFF, 0xBE, 0x3D};
constexpr QColor SunnyText{0x2B, 0x1D, 0x00};
constexpr QColor SunnyTextMuted{0x5C, 0x43, 0x00};
constexpr QColor FirstSender{0x5B, 0x47, 0xA8};
constexpr QColor SecondSender{0x24, 0x63, 0xA6};
constexpr QColor MessageInfoIcon{0x98, 0xA1, 0xAB};
constexpr QColor MessageErrorIcon{0xFF, 0x91, 0x98};
constexpr QColor MessageDetailText{0xBC, 0xB3, 0xA5};

QFont numberFont(int pixelSize, qreal letterSpacing)
{
    QFont font = Theme::font(Theme::TextStyle::Number);
    font.setPixelSize(pixelSize);
    font.setLetterSpacing(QFont::AbsoluteSpacing, letterSpacing);
    return font;
}

void fillRounded(QPainter &painter, const QRectF &rect, qreal radius, const QColor &color)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(rect, radius, radius);
}

void drawText(
    QPainter &painter,
    const QRect &rect,
    const QString &text,
    const QColor &color,
    Qt::Alignment alignment = Qt::AlignLeft
)
{
    const QString visibleText =
        painter.fontMetrics().elidedText(text, Qt::ElideRight, rect.width());
    painter.setPen(color);
    painter.drawText(rect, alignment | Qt::AlignVCenter, visibleText);
}

void drawBattery(QPainter &painter, const QPointF &topLeft)
{
    const QRectF body(topLeft, QSizeF(16, 10));
    painter.setPen(Theme::TextMuted);
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(body.adjusted(0.5, 0.5, -0.5, -0.5), 2, 2);
    painter.fillRect(QRectF(topLeft + QPointF(2, 2), QSizeF(11, 6)), Theme::TextMuted);
    painter.fillRect(QRectF(topLeft + QPointF(17, 3), QSizeF(1, 4)), Theme::TextMuted);
}

void drawStatusBar(QPainter &painter)
{
    const QRect bar(ScreenMargin, 0, ScreenSize.width() - 2 * ScreenMargin, StatusBarHeight);
    drawText(painter, bar, "14:32", Theme::TextMuted);
    drawText(painter, bar, "86%", Theme::TextMuted, Qt::AlignRight);

    Theme::drawIcon(painter, "box/bell", QRectF(46, 3.5, 13, 13), Theme::TextMuted);
    fillRounded(painter, QRectF(54, 3.5, 5, 5), 2.5, Theme::Accent);
    Theme::drawIcon(painter, "box/wifi", QRectF(243, 3, 14, 14), Theme::TextMuted);
    drawBattery(painter, QPointF(262, 5));
}

void drawWeather(QPainter &painter)
{
    const QRectF card(QPoint(0, 0), WeatherSize);
    QPainterPath cardShape;
    cardShape.addRoundedRect(card, Theme::CardRadius, Theme::CardRadius);

    painter.save();
    painter.translate(ScreenMargin, WeatherTop);
    painter.setPen(Qt::NoPen);
    painter.fillPath(cardShape, SunnyBackground);
    painter.setClipPath(cardShape, Qt::IntersectClip);
    painter.setBrush(SunnyOuterCircle);
    painter.drawEllipse(184, -80, 190, 190);
    painter.setBrush(SunnyInnerCircle);
    painter.drawEllipse(214, -50, 130, 130);

    const int textWidth = WeatherSize.width() - 2 * WeatherMargin;
    const auto line = [textWidth](int top, int height = LineHeight) {
        return QRect(WeatherMargin, top, textWidth, height);
    };
    drawText(painter, line(9), "THỨ HAI · 21 THG 12", SunnyTextMuted);
    drawText(painter, line(48), "Nắng", SunnyText, Qt::AlignRight);
    drawText(painter, line(67), "Sài Gòn · 33° / 26°", SunnyTextMuted, Qt::AlignRight);

    painter.setFont(numberFont(52, -2));
    drawText(painter, line(26, 66), "14:32", SunnyText);

    painter.setFont(numberFont(30, -1));
    drawText(painter, line(8, 38), "32°", SunnyText, Qt::AlignRight);
    const int temperatureWidth = painter.fontMetrics().horizontalAdvance("32°");
    const int iconLeft = WeatherSize.width() - WeatherMargin - temperatureWidth - 32;
    Theme::drawIcon(painter, "box/weather_sunny", QRectF(iconLeft, 14, 26, 26), SunnyText);
    painter.restore();
}

void drawCard(QPainter &painter)
{
    const QRectF card(QPoint(0, 0), CardSize);
    fillRounded(painter, card.adjusted(-1, -1, 1, 1), Theme::CardRadius + 1, KeyOutline);
    fillRounded(painter, card, Theme::CardRadius, Theme::SurfaceEdge);

    const QRectF face = card.adjusted(0, 0, 0, -KeyEdgeHeight);
    fillRounded(painter, face, Theme::CardRadius, Theme::Surface);
}

void drawPauseKey(QPainter &painter)
{
    const QRectF key(CardSize.width() - 48, CardSize.height() - 47, 40, 40);
    fillRounded(painter, key, 12, Theme::AccentEdge);
    fillRounded(painter, key.adjusted(0, 0, 0, -KeyEdgeHeight), 12, Theme::Accent);

    const QRectF iconRect(key.left() + 11, key.top() + 10, 18, 18);
    Theme::drawIcon(painter, "box/pause", iconRect, Theme::OnAccent);
}

void drawMediaCard(QPainter &painter)
{
    drawCard(painter);
    fillRounded(painter, QRectF(CardPadding, 7, 26, 26), 8, Theme::Accent);
    Theme::drawIcon(painter, "box/note", QRectF(CardPadding + 5, 12, 16, 16), Theme::OnAccent);

    const int textLeft = CardPadding + 26 + 8;
    const int textWidth = CardSize.width() - CardPadding - textLeft;
    const QRect titleRect(textLeft, 2, textWidth, LineHeight);
    const QRect artistRect(textLeft, 16, textWidth, LineHeight);
    const QRect timeRect(CardPadding, 58, 80, LineHeight);
    drawText(painter, titleRect, "Midnight Drive", Theme::Text);
    drawText(painter, artistRect, "Lena Hart", Theme::TextMuted);
    drawText(painter, timeRect, "1:24 / 3:40", Theme::TextMuted);

    fillRounded(painter, QRectF(CardPadding, 53, 76, 4), 2, Track);
    fillRounded(painter, QRectF(CardPadding, 53, 29, 4), 2, Theme::Accent);
    drawPauseKey(painter);
}

void drawNotification(
    QPainter &painter,
    int top,
    const QColor &color,
    const QString &sender,
    const QString &message
)
{
    fillRounded(painter, QRectF(CardPadding, top + 7, 6, 6), 3, color);

    const int senderWidth = painter.fontMetrics().horizontalAdvance(sender);
    const QRect senderRect(CardPadding + 11, top, senderWidth, LineHeight);
    drawText(painter, senderRect, sender, Theme::Text);

    const int messageLeft = senderRect.right() + 6;
    const int messageWidth = CardSize.width() - CardPadding - messageLeft;
    const QRect messageRect(messageLeft, top, messageWidth, LineHeight);
    drawText(painter, messageRect, message, Theme::TextMuted);
}

void drawNotificationCard(QPainter &painter)
{
    drawCard(painter);
    fillRounded(painter, QRectF(CardPadding, 8, 24, 24), 8, Theme::AccentSoft);
    Theme::drawIcon(painter, "box/bell", QRectF(CardPadding + 5.5, 13.5, 13, 13), Theme::Accent);

    const QRect headerRect(CardPadding + 30, 8, CardSize.width() - 2 * CardPadding - 30, 24);
    drawText(painter, headerRect, "3 mới", Theme::Text);
    drawText(painter, headerRect, "2 phút", Theme::TextMuted, Qt::AlignRight);

    drawNotification(painter, 35, FirstSender, "Minh", "Tối nay 8h họp nhé");
    drawNotification(painter, 58, SecondSender, "Mail", "Hóa đơn tháng 12");
}

// Dữ liệu giả giống firmware, tới khi box gửi màn đang mở
void drawHomeScreen(QPainter &painter)
{
    painter.setFont(Theme::font(Theme::TextStyle::Small));
    painter.fillRect(QRect(QPoint(0, 0), ScreenSize), Theme::Background);
    drawStatusBar(painter);
    drawWeather(painter);

    painter.translate(ScreenMargin, CardTop);
    drawMediaCard(painter);
    painter.translate(CardSize.width() + CardGap, 0);
    drawNotificationCard(painter);
    painter.translate(-ScreenMargin - CardSize.width() - CardGap, -CardTop);

    fillRounded(painter, QRectF(140, 231, 40, 4), 2, SwipeHandle);
}

} // namespace

BoxPreview::BoxPreview(QWidget *parent) : QWidget(parent)
{
    setAccessibleName("Xem trước màn Trang chính của box");
    setScale(m_scale);
}

void BoxPreview::setScale(qreal scale)
{
    m_scale = scale;
    const QSize bezel(2 * BezelWidth, 2 * BezelWidth);
    setFixedSize((QSizeF(ScreenSize) * scale).toSize() + bezel);
    update();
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
    painter.scale(m_scale, m_scale);
    if (m_messageTitle.isEmpty()) drawHomeScreen(painter);
    else drawMessage(painter);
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
    drawText(painter, MessageTitleRect, m_messageTitle, Theme::LogText, Qt::AlignHCenter);
    painter.setFont(Theme::font(Theme::TextStyle::Small));
    drawText(painter, MessageDetailRect, m_messageDetail, MessageDetailText, Qt::AlignHCenter);
}
