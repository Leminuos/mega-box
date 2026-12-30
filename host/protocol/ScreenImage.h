#pragma once

#include <QImage>

/**
 * Ghép hình màn hình của box từ các message SCREEN_IMAGE.
 */
class ScreenImage
{
public:
    /**
     * Kết quả đọc một message.
     */
    enum class Result {
        Invalid,    /* Dữ liệu sai, hình giữ nguyên */
        Partial,    /* Đã ghi vào hình, còn phần tiếp theo */
        Complete,   /* Đã đủ một lần cập nhật, hiện được hình */
    };

    /**
     * Ghi các dòng trong message vào hình.
     *
     * @param payload  Payload của SCREEN_IMAGE, xem docs/protocol.md
     * @return Kết quả đọc
     */
    Result update(const QByteArray &payload);

    /**
     * Lấy hình đang có.
     *
     * @return Hình 320x240, rỗng khi chưa nhận được phần nào
     */
    const QImage &image() const;

    /**
     * Xóa hình. Gọi khi mất kết nối.
     */
    void clear();

private:
    QImage m_image;
};
