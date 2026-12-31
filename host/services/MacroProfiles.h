#pragma once

#include <QStringList>

#include "MacroLayout.h"

/**
 * Một hồ sơ macro: bộ nút riêng, có thể tự bật khi người dùng chuyển sang một app.
 */
struct MacroProfile {
    static constexpr int MaxNameLength = 20;   /* Số ký tự nhiều nhất của tên */

    int id = 0;           /* Mã hồ sơ, không trùng nhau */
    QString name;         /* Tên hồ sơ */
    QString app;          /* Tên file của app đi kèm, ví dụ "Code.exe". Rỗng thì không tự bật */
    MacroLayout layout;   /* Bộ nút */
};

/**
 * Mọi hồ sơ macro, lưu trên PC.
 */
struct MacroProfiles {
    static constexpr int MaxCount = 12;    /* Số hồ sơ nhiều nhất */
    static constexpr int DefaultId = 1;    /* Mã của hồ sơ Mặc định */

    /* Hồ sơ Mặc định luôn có và đứng đầu */
    QList<MacroProfile> items{MacroProfile{DefaultId, "Mặc định", {}, {}}};

    /**
     * Đọc các hồ sơ đã lưu. Bộ nút của bản chưa có hồ sơ được đưa vào hồ sơ Mặc định.
     *
     * @return Các hồ sơ đã lưu, chưa lưu lần nào thì hồ sơ Mặc định có bộ nút mẫu
     */
    static MacroProfiles load();

    /**
     * Lưu mọi hồ sơ.
     */
    void save() const;

    /**
     * Tìm hồ sơ theo mã.
     *
     * @param id  Mã hồ sơ
     * @return Vị trí trong items, không có thì là vị trí của hồ sơ Mặc định
     */
    int indexOf(int id) const;

    /**
     * Tìm hồ sơ đi kèm một app.
     *
     * @param app  Tên file của app, không phân biệt chữ hoa chữ thường
     * @return Mã hồ sơ, không app nào khớp thì là DefaultId
     */
    int idForApp(const QString &app) const;

    /**
     * Lấy tên các hồ sơ.
     *
     * @return Tên theo thứ tự của items
     */
    QStringList names() const;

    /**
     * Tìm nút theo mã trong mọi hồ sơ.
     *
     * @param id  Mã nút
     * @return Nút tìm được, trống nếu không có
     */
    std::optional<MacroKey> findKey(quint16 id) const;

    /**
     * Tìm icon mà một nút bất kỳ đang dùng.
     *
     * @param id  Mã icon trên box
     * @return Icon tìm được, trống nếu không có
     */
    std::optional<MacroIcon> findIcon(quint32 id) const;

    /**
     * Tạo mã cho nút mới.
     *
     * @return Mã chưa nút nào trong mọi hồ sơ dùng
     */
    quint16 nextKeyId() const;

    /**
     * Thêm một hồ sơ vào cuối.
     *
     * @param name    Tên hồ sơ
     * @param layout  Bộ nút, các nút được đổi sang mã mới
     * @return Mã của hồ sơ vừa thêm
     */
    int add(const QString &name, MacroLayout layout);

    /**
     * Đếm số chỗ khác nhau: nút, trang, tên, app đi kèm, hồ sơ thêm hoặc xóa.
     *
     * @param other  Các hồ sơ cần so sánh
     * @return Số chỗ khác nhau, 0 nếu giống hệt
     */
    int countChanges(const MacroProfiles &other) const;
};
