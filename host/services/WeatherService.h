#pragma once

#include <QDateTime>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <optional>

#include "../device/Device.h"
#include "WeatherSettings.h"

class QNetworkReply;

/**
 * Thời tiết tại một thời điểm.
 */
struct Weather
{
    /**
     * Trạng thái, giá trị là mã trong docs/protocol.md.
     */
    enum class State : quint8 {
        Sunny = 0,     /* Nắng */
        Cloudy = 1,    /* Nhiều mây */
        Rain = 2,      /* Mưa */
        Storm = 3,     /* Dông */
        Night = 4,     /* Đêm quang mây */
    };

    State state = State::Sunny;
    double celsius = 0.0;       /* Nhiệt độ hiện tại, °C */
    double highCelsius = 0.0;   /* Nhiệt độ cao nhất trong ngày, °C */
    double lowCelsius = 0.0;    /* Nhiệt độ thấp nhất trong ngày, °C */
    QDateTime updatedAt;        /* Lúc app lấy được */

    /**
     * Đổi nhiệt độ sang đơn vị người dùng chọn và làm tròn.
     *
     * @param celsius       Nhiệt độ, °C
     * @param isFahrenheit  true để đổi sang °F
     * @return Nhiệt độ theo đơn vị đã chọn
     */
    static int toUnit(double celsius, bool isFahrenheit);
};

/**
 * Lấy thời tiết từ Open-Meteo rồi gửi sang box. Tự lấy lại định kỳ khi box đang kết nối.
 */
class WeatherService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ và bắt đầu theo dõi kết nối.
     *
     * @param device  Box nhận thời tiết, phải tồn tại lâu hơn dịch vụ
     */
    explicit WeatherService(Device *device, QObject *parent = nullptr);

    /**
     * Lấy lựa chọn đang dùng.
     *
     * @return Lựa chọn đã lưu hoặc vừa đổi
     */
    const WeatherSettings &settings() const;

    /**
     * Lấy thời tiết của thành phố đang chọn.
     *
     * @return Bản lấy được gần nhất, trống khi chưa có
     */
    std::optional<Weather> weather() const;

    /**
     * Kiểm tra lần lấy gần nhất có lỗi không.
     *
     * @return true khi không lấy được
     */
    bool hasError() const;

    /**
     * Lấy thời tiết mới nếu chưa có hoặc đã cũ. Gọi được cả khi chưa kết nối box.
     */
    void refresh();

    /**
     * Đổi thành phố, lưu lại và lấy thời tiết ngay.
     *
     * @param city  Thành phố từ citiesFound()
     */
    void setCity(const City &city);

    /**
     * Đổi đơn vị nhiệt độ, lưu lại và gửi ngay sang box.
     *
     * @param isFahrenheit  true để dùng °F
     */
    void setFahrenheit(bool isFahrenheit);

    /**
     * Tìm thành phố. Xong thì phát citiesFound() hoặc citySearchFailed(), lần tìm trước bị hủy.
     *
     * @param name  Tên cần tìm, có dấu hoặc không dấu
     */
    void searchCities(const QString &name);

signals:
    /**
     * Báo lựa chọn, thời tiết hoặc tình trạng lỗi vừa đổi.
     */
    void changed();

    /**
     * Báo đã tìm xong thành phố.
     *
     * @param cities  Các thành phố khớp với tên, rỗng khi không có
     */
    void citiesFound(const QList<City> &cities);

    /**
     * Báo không tìm được thành phố vì lỗi mạng.
     */
    void citySearchFailed();

private:
    void updateConnection(Device::State state);
    bool isFresh() const;
    void fetch();
    void finishFetch(QNetworkReply *reply);
    void finishSearch(QNetworkReply *reply);
    void sendWeather();

    Device *m_device;
    WeatherSettings m_settings;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_fetchReply;    /* Yêu cầu đang chờ, trống khi không có */
    QPointer<QNetworkReply> m_searchReply;   /* Yêu cầu đang chờ, trống khi không có */
    QTimer m_checkTimer;
    std::optional<Weather> m_weather;
    bool m_hasError = false;
};
