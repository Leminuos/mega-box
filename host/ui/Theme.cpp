#include "Theme.h"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QLoggingCategory>
#include <QPainter>
#include <QPalette>
#include <QProxyStyle>
#include <QStyleOption>
#include <QSvgRenderer>

Q_LOGGING_CATEGORY(lcTheme, "theme")

namespace {

constexpr int FocusGap = 2;
constexpr int FocusLineWidth = 2;
constexpr int FocusMargin = FocusGap + FocusLineWidth;

QString fontFamily = "Segoe UI";

class AppStyle : public QProxyStyle
{
public:
    AppStyle() : QProxyStyle("Fusion") {}

    int pixelMetric(
        PixelMetric metric,
        const QStyleOption *option,
        const QWidget *widget
    ) const override
    {
        if (metric == PM_FocusFrameHMargin || metric == PM_FocusFrameVMargin)  return FocusMargin;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    int styleHint(
        StyleHint hint,
        const QStyleOption *option,
        const QWidget *widget,
        QStyleHintReturn *returnData
    ) const override
    {
        // Mặt nạ mặc định cắt mất bốn góc bo của viền
        if (hint == SH_FocusFrame_Mask) return 0;
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }

    void drawControl(
        ControlElement element,
        const QStyleOption *option,
        QPainter *painter,
        const QWidget *widget
    ) const override
    {
        if (element == CE_FocusFrame) drawFocusOutline(*painter, option->rect);
        else QProxyStyle::drawControl(element, option, painter, widget);
    }

private:
    static void drawFocusOutline(QPainter &painter, const QRectF &frame)
    {
        const qreal inset = FocusLineWidth / 2.0;
        const QRectF outline = frame.adjusted(inset, inset, -inset, -inset);
        const qreal buttonOutlineRadius = Theme::ButtonRadius + FocusMargin - inset;
        const qreal radius = qMin(buttonOutlineRadius, outline.height() / 2);

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(Theme::AccentText, FocusLineWidth));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(outline, radius, radius);
        painter.restore();
    }
};

void loadFont()
{
    const int id = QFontDatabase::addApplicationFont(":/fonts/Manrope.ttf");
    const QStringList families = QFontDatabase::applicationFontFamilies(id);
    if (families.isEmpty()) {
        qCWarning(lcTheme) << "Cannot load Manrope, using" << fontFamily;
        return;
    }
    fontFamily = families.first();
}

QPalette createPalette()
{
    QPalette palette;
    palette.setColor(QPalette::Window, Theme::Background);
    palette.setColor(QPalette::WindowText, Theme::Text);
    palette.setColor(QPalette::Base, Theme::Surface);
    palette.setColor(QPalette::AlternateBase, Theme::SurfaceAlt);
    palette.setColor(QPalette::Text, Theme::Text);
    palette.setColor(QPalette::Button, Theme::Surface);
    palette.setColor(QPalette::ButtonText, Theme::Text);
    palette.setColor(QPalette::PlaceholderText, Theme::TextMuted);
    palette.setColor(QPalette::Highlight, Theme::Accent);
    palette.setColor(QPalette::HighlightedText, Theme::OnAccent);
    return palette;
}

QFont createFont(int pixelSize, QFont::Weight weight)
{
    QFont font(fontFamily);
    font.setPixelSize(pixelSize);
    font.setWeight(weight);
    return font;
}

} // namespace

void Theme::apply(QApplication &app)
{
    loadFont();
    app.setStyle(new AppStyle);
    app.setFont(font(TextStyle::Body));
    app.setPalette(createPalette());
}

QFont Theme::font(TextStyle style)
{
    switch (style) {
    case TextStyle::PageTitle: return createFont(26, QFont::ExtraBold);
    case TextStyle::CardTitle: return createFont(16, QFont::ExtraBold);
    case TextStyle::Body:      return createFont(14, QFont::DemiBold);
    case TextStyle::BodyBold:  return createFont(14, QFont::Bold);
    case TextStyle::Note:      return createFont(13, QFont::DemiBold);
    case TextStyle::Small:     return createFont(12, QFont::Bold);
    }
    Q_UNREACHABLE_RETURN({});
}

void Theme::drawIcon(
    QPainter &painter,
    const QString &name,
    const QRectF &rect,
    const QColor &color
)
{
    QFile file(":/icons/" + name + ".svg");
    if (!file.open(QIODevice::ReadOnly)) {
        qCWarning(lcTheme) << "Missing icon" << name;
        return;
    }

    QByteArray svg = file.readAll();
    svg.replace("currentColor", color.name().toLatin1());
    QSvgRenderer renderer(svg);
    renderer.render(&painter, rect);
}
