#pragma once

#include <optional>

#include "../../services/WeatherService.h"
#include "Page.h"

class CityField;
class SegmentedControl;
class TextLabel;

/**
 * Trang Trang chính & Dock: chọn thành phố và đơn vị cho khối thời tiết trên box.
 */
class HomePage : public Page
{
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);

    /**
     * Đổi lựa chọn và thời tiết đang hiện.
     *
     * @param settings  Lựa chọn đang dùng
     * @param weather   Thời tiết của thành phố đang chọn, trống khi chưa có
     * @param hasError  true khi lần lấy gần nhất bị lỗi
     */
    void setWeather(
        const WeatherSettings &settings,
        const std::optional<Weather> &weather,
        bool hasError
    );

    /**
     * Hiện kết quả tìm thành phố.
     *
     * @param cities  Các thành phố tìm được, rỗng thì báo không tìm thấy
     */
    void showCities(const QList<City> &cities);

    /**
     * Báo không tìm được vì lỗi mạng.
     */
    void showSearchError();

signals:
    /**
     * Báo trang vừa được mở.
     */
    void opened();

    /**
     * Báo người dùng muốn tìm thành phố.
     *
     * @param name  Tên đã gõ
     */
    void citySearched(const QString &name);

    /**
     * Báo người dùng vừa chọn thành phố.
     *
     * @param city  Thành phố mới
     */
    void cityPicked(const City &city);

    /**
     * Báo người dùng vừa đổi đơn vị nhiệt độ.
     *
     * @param isFahrenheit  true khi chọn °F
     */
    void unitPicked(bool isFahrenheit);

protected:
    void showEvent(QShowEvent *event) override;

private:
    QWidget *createWeatherCard();
    void search(const QString &name);
    void showSearchNote(const QString &text, const QColor &color);

    CityField *m_cityField;
    TextLabel *m_searchNote;
    SegmentedControl *m_unitControl;
    TextLabel *m_weatherText;
    TextLabel *m_weatherNote;
};
