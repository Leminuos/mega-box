#include "CityField.h"

#include <QFocusEvent>
#include <QMenu>

#include "../Theme.h"

namespace {

constexpr int Width = 220;
constexpr int MenuGap = 4;

QString describe(const City &city)
{
    QStringList parts{city.name};
    if (!city.region.isEmpty() && city.region != city.name) parts.append(city.region);
    if (!city.country.isEmpty()) parts.append(city.country);

    // Trong menu, dấu & là ký hiệu phím tắt
    return parts.join(", ").replace("&", "&&");
}

} // namespace

CityField::CityField(const QString &name, QWidget *parent) : TextField(name, parent)
{
    setFixedWidth(Width);
    setPlaceholderText("Gõ tên rồi nhấn Enter");
    connect(this, &QLineEdit::returnPressed, this, &CityField::search);
}

void CityField::setCity(const QString &name)
{
    if (name == m_city) return;

    m_city = name;
    setText(name);
}

void CityField::showCities(const QList<City> &cities)
{
    if (!hasFocus()) return;

    QPalette colors = palette();
    colors.setColor(QPalette::Highlight, Theme::AccentSoft);
    colors.setColor(QPalette::HighlightedText, Theme::AccentText);

    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setPalette(colors);
    menu->setFont(Theme::font(Theme::TextStyle::Body));
    menu->setMinimumWidth(width());
    for (const City &city : cities)
        menu->addAction(describe(city), this, [this, city] { pick(city); });
    menu->setActiveAction(menu->actions().first());
    menu->popup(mapToGlobal(QPoint(0, height() + MenuGap)));
}

void CityField::focusOutEvent(QFocusEvent *event)
{
    TextField::focusOutEvent(event);
    if (event->reason() != Qt::PopupFocusReason) setText(m_city);
}

void CityField::search()
{
    const QString name = text().trimmed();
    if (!name.isEmpty()) emit searched(name);
}

void CityField::pick(const City &city)
{
    m_city = city.name;
    setText(city.name);
    emit cityPicked(city);
}
