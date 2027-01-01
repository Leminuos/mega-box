#pragma once

#include <QColor>
#include <QDateTime>
#include <QList>
#include <QString>

#include <optional>

/**
 * Lựa chọn của người dùng cho phần Thông báo, lưu trên PC.
 */
struct NotificationSettings {
    /**
     * Một app đã từng gửi thông báo.
     */
    struct App {
        QString id;         /* Mã app do hệ điều hành đặt */
        QString name;       /* Tên hiện cho người dùng */
        bool isOn = true;   /* Được gửi thông báo sang box */

        bool operator==(const App &other) const;
    };

    QList<App> apps;                /* Sắp theo thứ tự thấy lần đầu */
    bool isQuietOn = false;         /* Bật giờ yên lặng */
    QTime quietFrom{22, 0};         /* Lúc bắt đầu yên lặng, luôn khác quietTo */
    QTime quietTo{7, 0};            /* Lúc hết yên lặng, sớm hơn quietFrom là sang ngày hôm sau */
    bool isContentHidden = false;   /* Box chỉ hiện tên app */

    /**
     * Đọc lựa chọn đã lưu.
     *
     * @return Lựa chọn đã lưu, mục chưa lưu hoặc không hợp lệ thì dùng giá trị mặc định
     */
    static NotificationSettings load();

    /**
     * Lưu mọi lựa chọn.
     */
    void save() const;

    /**
     * Kiểm tra app có được gửi thông báo không.
     *
     * @param appId  Mã app
     * @return true nếu đang bật, hoặc app chưa có trong danh sách
     */
    bool isAppOn(const QString &appId) const;

    /**
     * Tìm lúc bắt đầu của giờ yên lặng đang diễn ra.
     *
     * @param now  Giờ địa phương hiện tại
     * @return Trống khi đang không yên lặng
     */
    std::optional<QDateTime> quietStart(const QDateTime &now) const;

    /**
     * Lấy màu đại diện của một app, giống nhau trên box và trong app.
     *
     * @param appName  Tên app
     * @return Luôn cùng một màu với cùng một tên
     */
    static QColor appColor(const QString &appName);
};
