#pragma once

#include <QByteArray>
#include <QList>

#include <optional>

inline constexpr quint8 ProtocolVersion = 1; /* Phiên bản trong docs/protocol.md */
inline constexpr quint8 AckRequestFlag = 0x01; /* Yêu cầu bên nhận trả về Ack */

/**
 * Loại message, xem mục 6 của docs/protocol.md.
 */
enum class MessageType : quint8 {
    Ping = 0x01,          /* App hỏi box còn kết nối không */
    Pong = 0x02,          /* Box trả lời Ping */
    Ack = 0x03,           /* Đã nhận frame có AckRequestFlag */
    Info = 0x10,          /* Thông tin box */
    Settings = 0x11,      /* Cài đặt hiện tại của box */
    Screen = 0x12,        /* Màn đang mở trên box */
    ScreenImage = 0x17,   /* Một phần hình màn hình của box */
    GetState = 0x20,      /* App hỏi trạng thái box */
    SetSettings = 0x21,   /* App đổi cài đặt của box */
    ShowScreen = 0x22,    /* App yêu cầu mở một màn */
    Reboot = 0x23,        /* App yêu cầu box khởi động lại */
    FactoryReset = 0x24,  /* App yêu cầu box xóa mọi cài đặt */
    SetMacroPage = 0x28,  /* App đổi bộ nút macro */
    SetPreview = 0x2C,    /* App bật hoặc tắt nhận hình */
    Time = 0x40,          /* Giờ của PC */
    Weather = 0x41,       /* Thời tiết hiện tại */
    PcInfo = 0x42,        /* Phần ít thay đổi của số liệu PC */
    PcStats = 0x43,       /* Số liệu PC tại một thời điểm */
    PcDisks = 0x44,       /* Các ổ đĩa của PC */
    Media = 0x45,         /* Bài đang phát */
    Audio = 0x46,         /* Âm lượng của PC */
    Notification = 0x47,  /* Một thông báo của Windows */
    NotificationRemove = 0x48,   /* Xóa thông báo khỏi box */
    MacroResult = 0x4A,   /* Kết quả chạy một phím macro */
    MacroPress = 0x70,    /* Người dùng chạm một phím macro trên box */
    MediaCommand = 0x71,  /* Người dùng điều khiển nhạc trên box */
    SetVolume = 0x72,     /* Người dùng đổi âm lượng PC trên box */
    ClearNotification = 0x74,    /* Người dùng xóa thông báo trên box */
    TransferBegin = 0x90,    /* App bắt đầu gửi một khối dữ liệu lớn */
    TransferData = 0x91,     /* Một phần của khối */
    TransferStatus = 0x92,   /* Box báo tiến độ nhận */
    TransferCancel = 0x93,   /* App hủy khối đang gửi */
    ObjectRequest = 0x94,    /* Box cần một khối mà mình chưa có */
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
