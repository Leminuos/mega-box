#include "WeatherSettings.h"

#include <QSettings>

namespace {

const QString Group = "weather";
const QString CityKey = "city";
const QString RegionKey = "region";
const QString CountryKey = "country";
const QString LatitudeKey = "latitude";
const QString LongitudeKey = "longitude";
const QString FahrenheitKey = "fahrenheit";

const City DefaultCity{"Hồ Chí Minh", {}, "Việt Nam", 10.82302, 106.62965};

} // namespace

WeatherSettings WeatherSettings::load()
{
    QSettings store;
    store.beginGroup(Group);

    bool isLatitudeValid = false;
    bool isLongitudeValid = false;
    City city;
    city.name = store.value(CityKey).toString();
    city.region = store.value(RegionKey).toString();
    city.country = store.value(CountryKey).toString();
    city.latitude = store.value(LatitudeKey).toDouble(&isLatitudeValid);
    city.longitude = store.value(LongitudeKey).toDouble(&isLongitudeValid);

    WeatherSettings settings;
    const bool isSaved = !city.name.isEmpty() && isLatitudeValid && isLongitudeValid;
    settings.city = isSaved ? city : DefaultCity;
    settings.isFahrenheit = store.value(FahrenheitKey, false).toBool();
    return settings;
}

void WeatherSettings::save() const
{
    QSettings store;
    store.beginGroup(Group);
    store.setValue(CityKey, city.name);
    store.setValue(RegionKey, city.region);
    store.setValue(CountryKey, city.country);
    store.setValue(LatitudeKey, city.latitude);
    store.setValue(LongitudeKey, city.longitude);
    store.setValue(FahrenheitKey, isFahrenheit);
}
