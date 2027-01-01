#pragma once

#include <QString>

/**
 * Một thành phố để xem thời tiết.
 */
struct City
{
    QString name;             /* Tên thành phố */
    QString region;           /* Tỉnh hoặc bang, rỗng khi không biết */
    QString country;          /* Quốc gia, rỗng khi không biết */
    double latitude = 0.0;    /* Vĩ độ, -90 đến 90 */
    double longitude = 0.0;   /* Kinh độ, -180 đến 180 */
};

/**
 * Lựa chọn của người dùng cho phần thời tiết, lưu trên PC.
 */
struct WeatherSettings {
    City city;                   /* Thành phố đang xem */
    bool isFahrenheit = false;   /* Hiện nhiệt độ theo °F thay cho °C */

    /**
     * Đọc lựa chọn đã lưu.
     *
     * @return Lựa chọn đã lưu, chưa lưu thành phố hợp lệ thì dùng Hồ Chí Minh
     */
    static WeatherSettings load();

    /**
     * Lưu mọi lựa chọn.
     */
    void save() const;
};
