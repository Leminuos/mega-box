#include "Theme.h"

#include <QApplication>
#include <QDir>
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
constexpr int SliderKnobSize = 16;
constexpr int ScrollHandleInset = 4;

QString fontFamily = "Segoe UI";
QString codeFontFamily = "Consolas";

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
        if (metric == PM_SliderLength || metric == PM_SliderThickness) return SliderKnobSize;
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
        // Fusion mở danh sách đè lên ô chọn, đổi thành xổ xuống bên dưới
        if (hint == SH_ComboBox_Popup) return 0;
        // Mặc định bấm vào thanh trượt chỉ nhích một nấc, không tới chỗ bấm
        if (hint == SH_Slider_AbsoluteSetButtons) return Qt::LeftButton;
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

    void drawComplexControl(
        ComplexControl control,
        const QStyleOptionComplex *option,
        QPainter *painter,
        const QWidget *widget
    ) const override
    {
        if (control == CC_ScrollBar)
            drawScrollHandle(*painter, subControlRect(control, option, SC_ScrollBarSlider, widget));
        else
            QProxyStyle::drawComplexControl(control, option, painter, widget);
    }

private:
    static void drawScrollHandle(QPainter &painter, const QRectF &slider)
    {
        const qreal inset = ScrollHandleInset;
        const QRectF handle = slider.adjusted(inset, inset, -inset, -inset);
        const qreal radius = qMin(handle.width(), handle.height()) / 2;

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::ControlBorder);
        painter.drawRoundedRect(handle, radius, radius);
        painter.restore();
    }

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

void loadFont(const QString &file, QString &family)
{
    const int id = QFontDatabase::addApplicationFont(":/fonts/" + file);
    const QStringList families = QFontDatabase::applicationFontFamilies(id);
    if (families.isEmpty()) {
        qCWarning(lcTheme) << "Cannot load" << file << "using" << family;
        return;
    }
    family = families.first();
}

void drawImageIcon(
    QPainter &painter,
    const QString &path,
    const QRectF &rect,
    const QColor &color
)
{
    const QImage source(path);
    if (source.isNull()) {
        qCWarning(lcTheme) << "Missing icon" << path;
        return;
    }

    const QSize size = (rect.size() * painter.device()->devicePixelRatio()).toSize();
    QImage icon = source.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                      .convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QPainter tint(&icon);
    tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
    tint.fillRect(icon.rect(), color);
    tint.end();
    painter.drawImage(rect, icon);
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

QFont createFont(
    int pixelSize,
    QFont::Weight weight,
    const QString &family = fontFamily
)
{
    QFont font(family);
    font.setPixelSize(pixelSize);
    font.setWeight(weight);
    return font;
}

} // namespace

void Theme::apply(QApplication &app)
{
    loadFont("Manrope.ttf", fontFamily);
    loadFont("JetBrainsMono-Medium.ttf", codeFontFamily);
    app.setStyle(new AppStyle);
    app.setFont(font(TextStyle::Body));
    app.setPalette(createPalette());
}

QFont Theme::font(TextStyle style)
{
    switch (style) {
    case TextStyle::PageTitle:    return createFont(26, QFont::ExtraBold);
    case TextStyle::Headline:     return createFont(24, QFont::ExtraBold);
    case TextStyle::GroupTitle:   return createFont(20, QFont::ExtraBold);
    case TextStyle::SectionTitle: return createFont(18, QFont::ExtraBold);
    case TextStyle::CardTitle:    return createFont(16, QFont::ExtraBold);
    case TextStyle::Body:         return createFont(14, QFont::DemiBold);
    case TextStyle::BodyBold:     return createFont(14, QFont::Bold);
    case TextStyle::Note:         return createFont(13, QFont::DemiBold);
    case TextStyle::Small:        return createFont(12, QFont::Bold);
    case TextStyle::Number:       return createFont(30, QFont::ExtraBold);
    case TextStyle::Code:         return createFont(13, QFont::Medium, codeFontFamily);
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
    if (QDir::isAbsolutePath(name)) {
        drawImageIcon(painter, name, rect, color);
        return;
    }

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
