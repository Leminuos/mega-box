#pragma once

#include <QByteArray>
#include <QList>

#include <optional>

inline constexpr quint8 ProtocolVersion = 1; /* Phiên bản trong docs/protocol.md */

/**
 * Loại message, xem mục 6 của docs/protocol.md.
 */
enum class MessageType : quint8 {
    Ping = 0x01,   /* App hỏi box còn kết nối không */
    Pong = 0x02,   /* Box trả lời Ping */
    Time = 0x40,   /* Giờ của PC */
};

/**
 * Một frame của giao thức, chứa trọn một message.
 */
struct Frame
{
    quint8 version = ProtocolVersion;
    MessageType type = MessageType::Ping;
    quint8 flags = 0;
    quint16 seq = 0;
    QByteArray payload;

    /**
     * Đổi frame thành dữ liệu gửi xuống cổng, đã có CRC, mã hóa COBS và byte 00 ở hai đầu.
     *
     * @return Dữ liệu để gửi
     */
    QByteArray encode() const;

    /**
     * Đọc frame từ một đoạn nằm giữa hai byte 00.
     *
     * @param encoded  Dữ liệu đã mã hóa COBS, không gồm byte 00
     * @return Frame đọc được, rỗng nếu sai COBS, độ dài hoặc CRC
     */
    static std::optional<Frame> decode(const QByteArray &encoded);
};

/**
 * Gom dữ liệu nhận từ cổng và tách thành từng frame.
 */
class FrameReader
{
public:
    /**
     * Thêm dữ liệu vừa nhận. Frame hỏng thì ghi log và bỏ.
     *
     * @param data  Dữ liệu nhận được, có thể là một phần của frame hoặc nhiều frame
     * @return Các frame đã nhận đủ, theo thứ tự nhận
     */
    QList<Frame> append(const QByteArray &data);

    /**
     * Bỏ phần đang nhận dở. Gọi mỗi khi mở lại cổng.
     */
    void clear();

private:
    QByteArray m_buffer;
    bool m_isOverflow = false;
};
