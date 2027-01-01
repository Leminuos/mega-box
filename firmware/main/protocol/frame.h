#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PROTOCOL_VERSION    1      /**< Phiên bản giao thức trong docs/protocol.md */
#define FRAME_MAX_PAYLOAD   1024   /**< Số byte payload tối đa */
#define FRAME_HEADER_SIZE   8
#define FRAME_CRC_SIZE      2
#define FRAME_FLAG_ACK_REQ  0x01   /**< Bên gửi yêu cầu trả về MSG_ACK */
#define FRAME_MAX_SIZE      (FRAME_HEADER_SIZE + FRAME_MAX_PAYLOAD + FRAME_CRC_SIZE)

/**
 * @brief Các message box đang hỗ trợ
 */
typedef enum {
    MSG_PING = 0x01,           /**< App hỏi box còn kết nối không */
    MSG_PONG = 0x02,           /**< Box trả lời MSG_PING */
    MSG_ACK = 0x03,            /**< Báo đã nhận frame có FRAME_FLAG_ACK_REQ */
    MSG_INFO = 0x10,           /**< Thông tin box */
    MSG_SETTINGS = 0x11,       /**< Cài đặt hiện tại của box */
    MSG_SCREEN = 0x12,         /**< Màn đang mở */
    MSG_SCREEN_IMAGE = 0x17,   /**< Một phần hình của màn đang mở */
    MSG_GET_STATE = 0x20,      /**< App hỏi trạng thái box */
    MSG_SET_SETTINGS = 0x21,   /**< App đổi cài đặt */
    MSG_SHOW_SCREEN = 0x22,    /**< App yêu cầu mở một màn */
    MSG_REBOOT = 0x23,         /**< App yêu cầu khởi động lại */
    MSG_FACTORY_RESET = 0x24,  /**< App yêu cầu xóa mọi cài đặt rồi khởi động lại */
    MSG_SET_MACRO_PAGE = 0x28, /**< App đổi bộ phím macro */
    MSG_SET_PREVIEW = 0x2C,    /**< App bật hoặc tắt việc gửi hình */
    MSG_TIME = 0x40,           /**< Giờ của PC */
    MSG_WEATHER = 0x41,        /**< Thời tiết hiện tại */
    MSG_PC_INFO = 0x42,        /**< Phần ít thay đổi của số liệu PC */
    MSG_PC_STATS = 0x43,       /**< Số liệu PC tại một thời điểm */
    MSG_PC_DISKS = 0x44,       /**< Các ổ đĩa của PC */
    MSG_MEDIA = 0x45,          /**< Bài đang phát trên PC */
    MSG_AUDIO = 0x46,          /**< Âm lượng của PC */
    MSG_NOTIFICATION = 0x47,   /**< Một thông báo của PC */
    MSG_NOTIFICATION_REMOVE = 0x48,   /**< Xóa thông báo khỏi box */
    MSG_MACRO_RESULT = 0x4A,   /**< Kết quả chạy một phím macro */
    MSG_MACRO_PRESS = 0x70,    /**< Người dùng chạm một phím macro */
    MSG_MEDIA_COMMAND = 0x71,  /**< Người dùng điều khiển nhạc */
    MSG_SET_VOLUME = 0x72,     /**< Người dùng đổi âm lượng PC */
    MSG_CLEAR_NOTIFICATION = 0x74,    /**< Người dùng xóa thông báo */
    MSG_TRANSFER_BEGIN = 0x90,    /**< App bắt đầu gửi một khối dữ liệu lớn */
    MSG_TRANSFER_DATA = 0x91,     /**< Một phần của khối */
    MSG_TRANSFER_STATUS = 0x92,   /**< Box báo tiến độ nhận */
    MSG_TRANSFER_CANCEL = 0x93,   /**< App hủy khối đang gửi */
    MSG_OBJECT_REQUEST = 0x94,    /**< Box cần một khối mà mình chưa có */
} msg_type_t;

/**
 * @brief Một frame trước khi mã hóa COBS
 */
typedef struct {
    uint8_t version;          /**< Phiên bản giao thức của bên gửi */
    uint8_t type;             /**< Loại message, xem msg_type_t */
    uint8_t flags;            /**< Các cờ đổi cách xử lý frame */
    uint16_t seq;             /**< Số thứ tự */
    uint16_t length;          /**< Số byte trong payload, 0 đến FRAME_MAX_PAYLOAD */
    const uint8_t *payload;   /**< Dữ liệu của message, NULL khi length bằng 0 */
} frame_t;

/**
 * @brief Ghi frame thành dãy byte, gồm header, payload và CRC.
 *
 * @param[in]  frame  Frame cần ghi
 * @param[out] out    Bộ đệm nhận kết quả, cần FRAME_MAX_SIZE byte
 *
 * @return Số byte đã ghi vào out, 0 nếu payload quá dài
 */
size_t frame_write(const frame_t *frame, uint8_t *out);

/**
 * @brief Đọc frame từ dãy byte, kiểm tra độ dài và CRC.
 *
 * @param[in]  data       Dữ liệu sau khi giải mã COBS
 * @param[in]  len        Số byte trong data
 * @param[out] out_frame  Frame đọc được, payload trỏ vào data
 *
 * @return true nếu frame đúng độ dài và CRC
 */
bool frame_read(const uint8_t *data, size_t len, frame_t *out_frame);
