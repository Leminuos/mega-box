#include "HomePage.h"

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QUrl>
#include <QVBoxLayout>

#include "../Theme.h"
#include "../widgets/Card.h"
#include "../widgets/CityField.h"
#include "../widgets/Divider.h"
#include "../widgets/LinkButton.h"
#include "../widgets/SegmentedControl.h"
#include "../widgets/TextLabel.h"

namespace {

constexpr int ContentWidth = 680;
constexpr QMargins CardMargins{20, 18, 20, 8};
constexpr int TitleGap = 8;
constexpr int RowHeight = 60;
constexpr int RowGap = 14;
constexpr int FahrenheitIndex = 1;
const QString SourceUrl = "https://open-meteo.com";

QHBoxLayout *createRow(TextLabel *title, TextLabel *note, QWidget *control)
{
    auto *texts = new QVBoxLayout;
    texts->setSpacing(0);
    texts->addStretch();
    texts->addWidget(title);
    if (note) texts->addWidget(note);
    texts->addStretch();

    auto *row = new QHBoxLayout;
    row->setSpacing(RowGap);
    row->addStrut(RowHeight);
    row->addLayout(texts, 1);
    row->addWidget(control);
    return row;
}

QString stateName(Weather::State state)
{
    switch (state) {
    case Weather::State::Sunny:
        return "Nắng";
    case Weather::State::Cloudy:
        return "Nhiều mây";
    case Weather::State::Rain:
        return "Mưa";
    case Weather::State::Storm:
        return "Dông";
    case Weather::State::Night:
        return "Trời quang";
    }
    return {};
}

} // namespace

HomePage::HomePage(QWidget *parent)
    : Page("Trang chính & Dock", parent),
      m_cityField(new CityField("Thành phố")),
      m_searchNote(new TextLabel({}, Theme::TextStyle::Note, Theme::TextMuted)),
      m_unitControl(new SegmentedControl("Đơn vị nhiệt độ", {"°C", "°F"})),
      m_weatherText(new TextLabel({}, Theme::TextStyle::BodyBold)),
      m_weatherNote(new TextLabel({}, Theme::TextStyle::Note, Theme::TextMuted))
{
    contentLayout()->addWidget(createWeatherCard());
    contentLayout()->addStretch();
}

void HomePage::setWeather(
    const WeatherSettings &settings,
    const std::optional<Weather> &weather,
    bool hasError
)
{
    m_cityField->setCity(settings.city.name);
    m_unitControl->setCurrentIndex(settings.isFahrenheit ? FahrenheitIndex : 0);
    m_weatherNote->setColor(hasError ? Theme::Danger : Theme::TextMuted);

    if (!weather) {
        m_weatherText->setText(hasError ? "Chưa lấy được thời tiết" : "Đang lấy thời tiết…");
        m_weatherNote->setText("Kiểm tra kết nối mạng");
        m_weatherNote->setVisible(hasError);
        return;
    }

    const int temperature = Weather::toUnit(weather->celsius, settings.isFahrenheit);
    const int high = Weather::toUnit(weather->highCelsius, settings.isFahrenheit);
    const int low = Weather::toUnit(weather->lowCelsius, settings.isFahrenheit);
    const QString time = weather->updatedAt.toString("HH:mm");
    m_weatherText->setText(QString("%1°, %2").arg(temperature).arg(stateName(weather->state)));
    m_weatherNote->setText(
        hasError ? QString("Không lấy được bản mới, đang hiện bản lúc %1").arg(time)
                 : QString("Cao %1°, thấp %2°. Cập nhật lúc %3").arg(high).arg(low).arg(time)
    );
    m_weatherNote->show();
}

void HomePage::showCities(const QList<City> &cities)
{
    m_searchNote->hide();
    if (cities.isEmpty()) showSearchNote("Không tìm thấy thành phố này", Theme::Danger);
    else m_cityField->showCities(cities);
}

void HomePage::showSearchError()
{
    showSearchNote("Không tìm được, kiểm tra mạng rồi thử lại", Theme::Danger);
}

void HomePage::showEvent(QShowEvent *event)
{
    Page::showEvent(event);
    emit opened();
}

QWidget *HomePage::createWeatherCard()
{
    connect(m_cityField, &CityField::searched, this, &HomePage::search);
    connect(m_cityField, &CityField::cityPicked, this, &HomePage::cityPicked);
    connect(
        m_unitControl,
        &SegmentedControl::currentIndexChanged,
        this,
        [this](int index) { emit unitPicked(index == FahrenheitIndex); }
    );
    m_searchNote->hide();

    auto *source = new LinkButton("Nguồn: Open-Meteo.com");
    connect(source, &LinkButton::clicked, this, [] { QDesktopServices::openUrl(QUrl(SourceUrl)); });

    auto *cityTitle = new TextLabel(m_cityField->accessibleName(), Theme::TextStyle::BodyBold);
    auto *unitTitle = new TextLabel(m_unitControl->accessibleName(), Theme::TextStyle::BodyBold);

    auto *card = new Card;
    card->setFixedWidth(ContentWidth);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(CardMargins);
    layout->setSpacing(0);
    layout->addWidget(new TextLabel("Đồng hồ và thời tiết", Theme::TextStyle::CardTitle));
    layout->addSpacing(TitleGap);
    layout->addLayout(createRow(cityTitle, m_searchNote, m_cityField));
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(createRow(unitTitle, nullptr, m_unitControl));
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(createRow(m_weatherText, m_weatherNote, source));
    return card;
}

void HomePage::search(const QString &name)
{
    showSearchNote("Đang tìm…", Theme::TextMuted);
    emit citySearched(name);
}

void HomePage::showSearchNote(const QString &text, const QColor &color)
{
    m_searchNote->setText(text);
    m_searchNote->setColor(color);
    m_searchNote->show();
}
