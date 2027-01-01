#pragma once

#include "../../services/WeatherSettings.h"
#include "TextField.h"

/**
 * Ô nhập thành phố: nhấn Enter để tìm rồi chọn trong danh sách bên dưới. Bỏ dở thì về tên cũ.
 */
class CityField : public TextField
{
    Q_OBJECT

public:
    /**
     * Tạo ô nhập.
     *
     * @param name  Tên cho trình đọc màn hình
     */
    explicit CityField(const QString &name, QWidget *parent = nullptr);

    /**
     * Đổi thành phố đang hiện. Trùng thành phố cũ thì giữ nguyên phần đang gõ.
     *
     * @param name  Tên thành phố đang chọn
     */
    void setCity(const QString &name);

    /**
     * Mở danh sách để người dùng chọn. Bỏ qua nếu người dùng đã rời khỏi ô.
     *
     * @param cities  Các thành phố tìm được, không rỗng
     */
    void showCities(const QList<City> &cities);

signals:
    /**
     * Báo người dùng muốn tìm, khi nhấn Enter.
     *
     * @param name  Tên đã gõ, không rỗng
     */
    void searched(const QString &name);

    /**
     * Báo người dùng vừa chọn một thành phố.
     *
     * @param city  Thành phố trong danh sách
     */
    void cityPicked(const City &city);

protected:
    void focusOutEvent(QFocusEvent *event) override;

private:
    void search();
    void pick(const City &city);

    QString m_city;
};
