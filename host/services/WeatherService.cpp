#include "WeatherService.h"

#include <QDataStream>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QNetworkReply>
#include <QUrlQuery>

#include <chrono>

#include "../protocol/ProtocolString.h"

Q_LOGGING_CATEGORY(lcWeather, "weather")

using namespace std::chrono_literals;

namespace {

const QString ForecastUrl = "https://api.open-meteo.com/v1/forecast";
const QString SearchUrl = "https://geocoding-api.open-meteo.com/v1/search";
const QString MaxSearchResults = "8";
const QString CityPrefix = "Thành phố ";

constexpr auto RequestTimeout = 10s;
constexpr auto CheckInterval = 1min;   // Cũng là thời gian chờ trước khi thử lại
constexpr qint64 MaxAgeSeconds = 15 * 60;
constexpr int MaxCityBytes = 48;

// Mã thời tiết WMO mà Open-Meteo dùng
constexpr int MainlyClearCode = 1;
constexpr int FirstDrizzleCode = 51;
constexpr int LastRainCode = 67;
constexpr int FirstShowerCode = 80;
constexpr int LastShowerCode = 82;
constexpr int FirstStormCode = 95;

Weather::State toState(int code, bool isDay)
{
    if (code >= FirstStormCode) return Weather::State::Storm;
    if (code >= FirstShowerCode && code <= LastShowerCode) return Weather::State::Rain;
    if (code >= FirstDrizzleCode && code <= LastRainCode) return Weather::State::Rain;
    if (code > MainlyClearCode) return Weather::State::Cloudy;
    return isDay ? Weather::State::Sunny : Weather::State::Night;
}

std::optional<Weather> parseWeather(const QByteArray &data)
{
    const QJsonObject root = QJsonDocument::fromJson(data).object();
    const QJsonObject current = root["current"].toObject();
    const QJsonObject daily = root["daily"].toObject();
    const QJsonValue temperature = current["temperature_2m"];
    const QJsonValue code = current["weather_code"];
    const QJsonValue high = daily["temperature_2m_max"].toArray().at(0);
    const QJsonValue low = daily["temperature_2m_min"].toArray().at(0);
    if (!temperature.isDouble() || !code.isDouble()) return std::nullopt;
    if (!high.isDouble() || !low.isDouble()) return std::nullopt;

    Weather weather;
    weather.state = toState(code.toInt(), current["is_day"].toInt() != 0);
    weather.celsius = temperature.toDouble();
    weather.highCelsius = high.toDouble();
    weather.lowCelsius = low.toDouble();
    weather.updatedAt = QDateTime::currentDateTime();
    return weather;
}

QString toPlaceName(const QJsonValue &value)
{
    // Dữ liệu dùng lẫn chữ Eth của tiếng Iceland, trông giống Đ nhưng font trên box không có
    QString name = value.toString().normalized(QString::NormalizationForm_C);
    name.replace(QChar(0x00D0), QChar(0x0110));
    name.replace(QChar(0x00F0), QChar(0x0111));
    if (name.startsWith(CityPrefix)) name.remove(0, CityPrefix.size());
    return name;
}

QList<City> parseCities(const QByteArray &data)
{
    QList<City> cities;
    const QJsonArray results = QJsonDocument::fromJson(data).object()["results"].toArray();
    for (const QJsonValue &value : results) {
        City city;
        city.name = toPlaceName(value["name"]);
        city.region = toPlaceName(value["admin1"]);
        city.country = toPlaceName(value["country"]);
        city.latitude = value["latitude"].toDouble();
        city.longitude = value["longitude"].toDouble();
        if (!city.name.isEmpty()) cities.append(city);
    }
    return cities;
}

QNetworkRequest createRequest(const QString &address, const QUrlQuery &query)
{
    QUrl url(address);
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setTransferTimeout(RequestTimeout);
    return request;
}

void cancel(QNetworkReply *reply, QObject *receiver)
{
    if (!reply) return;

    reply->disconnect(receiver);
    reply->abort();
    reply->deleteLater();
}

} // namespace

int Weather::toUnit(double celsius, bool isFahrenheit)
{
    return qRound(isFahrenheit ? celsius * 9.0 / 5.0 + 32.0 : celsius);
}

WeatherService::WeatherService(Device *device, QObject *parent)
    : QObject(parent), m_device(device), m_settings(WeatherSettings::load())
{
    m_checkTimer.setInterval(CheckInterval);
    connect(&m_checkTimer, &QTimer::timeout, this, &WeatherService::refresh);
    connect(m_device, &Device::stateChanged, this, &WeatherService::updateConnection);
}

const WeatherSettings &WeatherService::settings() const
{
    return m_settings;
}

std::optional<Weather> WeatherService::weather() const
{
    return m_weather;
}

bool WeatherService::hasError() const
{
    return m_hasError;
}

void WeatherService::refresh()
{
    if (!isFresh() && !m_fetchReply) fetch();
}

void WeatherService::setCity(const City &city)
{
    m_settings.city = city;
    m_settings.save();
    m_weather.reset();
    m_hasError = false;
    emit changed();
    fetch();
}

void WeatherService::setFahrenheit(bool isFahrenheit)
{
    if (isFahrenheit == m_settings.isFahrenheit) return;

    m_settings.isFahrenheit = isFahrenheit;
    m_settings.save();
    sendWeather();
    emit changed();
}

void WeatherService::searchCities(const QString &name)
{
    cancel(m_searchReply, this);

    QUrlQuery query;
    query.addQueryItem("name", QString::fromLatin1(QUrl::toPercentEncoding(name)));
    query.addQueryItem("count", MaxSearchResults);
    query.addQueryItem("language", "vi");

    QNetworkReply *reply = m_network.get(createRequest(SearchUrl, query));
    m_searchReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] { finishSearch(reply); });
}

void WeatherService::updateConnection(Device::State state)
{
    if (state != Device::State::Connected) {
        m_checkTimer.stop();
        return;
    }
    m_checkTimer.start();
    if (isFresh()) sendWeather();
    else refresh();
}

bool WeatherService::isFresh() const
{
    if (!m_weather) return false;

    const qint64 age = m_weather->updatedAt.secsTo(QDateTime::currentDateTime());
    return age >= 0 && age < MaxAgeSeconds;
}

void WeatherService::fetch()
{
    cancel(m_fetchReply, this);

    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(m_settings.city.latitude, 'f', 4));
    query.addQueryItem("longitude", QString::number(m_settings.city.longitude, 'f', 4));
    query.addQueryItem("current", "temperature_2m,weather_code,is_day");
    query.addQueryItem("daily", "temperature_2m_max,temperature_2m_min");
    query.addQueryItem("timezone", "auto");
    query.addQueryItem("forecast_days", "1");

    QNetworkReply *reply = m_network.get(createRequest(ForecastUrl, query));
    m_fetchReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] { finishFetch(reply); });
}

void WeatherService::finishFetch(QNetworkReply *reply)
{
    m_fetchReply.clear();
    reply->deleteLater();

    std::optional<Weather> weather;
    if (reply->error() == QNetworkReply::NoError) weather = parseWeather(reply->readAll());
    m_hasError = !weather;
    if (weather) {
        qCInfo(lcWeather) << "Weather updated, state" << int(weather->state);
        m_weather = weather;
        sendWeather();
    } else {
        qCWarning(lcWeather) << "Cannot get weather, error" << reply->error();
    }
    emit changed();
}

void WeatherService::finishSearch(QNetworkReply *reply)
{
    m_searchReply.clear();
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        qCWarning(lcWeather) << "Cannot search cities, error" << reply->error();
        emit citySearchFailed();
        return;
    }
    emit citiesFound(parseCities(reply->readAll()));
}

void WeatherService::sendWeather()
{
    if (!m_weather || m_device->state() != Device::State::Connected) return;

    const bool isFahrenheit = m_settings.isFahrenheit;
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << quint8(m_weather->state) << quint8(isFahrenheit)
           << qint16(Weather::toUnit(m_weather->celsius, isFahrenheit))
           << qint16(Weather::toUnit(m_weather->highCelsius, isFahrenheit))
           << qint16(Weather::toUnit(m_weather->lowCelsius, isFahrenheit));
    payload += toProtocolString(m_settings.city.name, MaxCityBytes);
    m_device->send(MessageType::Weather, payload);
}
