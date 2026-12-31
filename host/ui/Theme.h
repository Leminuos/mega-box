#pragma once

#include <QColor>
#include <QFont>

class QApplication;
class QPainter;
class QRectF;
class QString;

namespace Theme {

inline constexpr QColor Accent{0xC2, 0x41, 0x0C};          /* Cam chính, nền nút chính */
inline constexpr QColor AccentHover{0xAE, 0x3A, 0x0A};     /* Cam chính khi rê chuột */
inline constexpr QColor AccentEdge{0x9A, 0x34, 0x09};      /* Cạnh dưới của nút chính */
inline constexpr QColor AccentText{0xB8, 0x3C, 0x0A};      /* Chữ cam, viền focus */
inline constexpr QColor AccentSoft{0xFB, 0xE3, 0xD3};      /* Nền cam nhạt */
inline constexpr QColor OnAccent{0xFF, 0xFF, 0xFF};        /* Chữ và hình trên nền cam */

inline constexpr QColor Background{0xF3, 0xF0, 0xE8};      /* Nền cửa sổ */
inline constexpr QColor FrameBackground{0xEB, 0xE6, 0xDB}; /* Nền thanh tiêu đề và menu */
inline constexpr QColor Surface{0xFF, 0xFF, 0xFF};         /* Nền thẻ, nút phụ */
inline constexpr QColor SurfaceAlt{0xF7, 0xF3, 0xEC};      /* Bề mặt phụ, nền khi rê chuột */
inline constexpr QColor SurfaceEdge{0xDD, 0xD3, 0xC1};     /* Cạnh dưới của phím nổi */
inline constexpr QColor Line{0xE0, 0xD8, 0xC8};            /* Đường kẻ, viền thẻ */
inline constexpr QColor ControlBorder{0x96, 0x8D, 0x7D};   /* Viền nút, công tắc khi tắt */

inline constexpr QColor Text{0x1B, 0x1A, 0x17};            /* Chữ chính */
inline constexpr QColor TextMuted{0x5E, 0x59, 0x4F};       /* Chữ phụ */

inline constexpr QColor Good{0x23, 0x70, 0x32};            /* Trạng thái tốt */
inline constexpr QColor GoodSoft{0xDD, 0xEE, 0xDD};        /* Nền của trạng thái tốt */
inline constexpr QColor Warning{0x7A, 0x4F, 0x00};         /* Cảnh báo */
inline constexpr QColor WarningSoft{0xFB, 0xEB, 0xC4};     /* Nền của cảnh báo */
inline constexpr QColor Danger{0xB4, 0x2D, 0x3A};          /* Lỗi, thao tác nguy hiểm */
inline constexpr QColor DangerSoft{0xF8, 0xDC, 0xDE};      /* Nền của lỗi */

inline constexpr QColor Cpu{0x0F, 0x76, 0x6E};             /* Số liệu CPU */
inline constexpr QColor Gpu{0x4D, 0x7C, 0x0F};             /* Số liệu GPU */
inline constexpr QColor Memory{0x6D, 0x4F, 0xC2};          /* Số liệu bộ nhớ */
inline constexpr QColor Network{0xC2, 0x41, 0x0C};         /* Số liệu mạng */

inline constexpr QColor LogBackground{0x1B, 0x19, 0x16};   /* Nền khung log */
inline constexpr QColor LogText{0xED, 0xE6, 0xDA};         /* Chữ trong khung log */

inline constexpr int ButtonRadius = 10;   /* Bo góc nút, px */
inline constexpr int CardRadius = 14;     /* Bo góc thẻ, px */

/**
 * Các kiểu chữ dùng trong app.
 */
enum class TextStyle {
    PageTitle,      /* Tiêu đề màn, cỡ 26 px, độ đậm 800 */
    Headline,       /* Câu chính của trang hướng dẫn, cỡ 24 px, độ đậm 800 */
    GroupTitle,     /* Tiêu đề mục cài đặt, cỡ 20 px, độ đậm 800 */
    SectionTitle,   /* Tiêu đề phần trong trang, cỡ 18 px, độ đậm 800 */
    CardTitle,      /* Tiêu đề thẻ, cỡ 16 px, độ đậm 800 */
    Body,           /* Nội dung, cỡ 14 px, độ đậm 600 */
    BodyBold,       /* Nội dung đậm, cỡ 14 px, độ đậm 700 */
    Note,           /* Ghi chú, cỡ 13 px, độ đậm 600 */
    Small,          /* Chữ nhỏ nhất, cỡ 12 px, độ đậm 700 */
    Number,         /* Số liệu lớn, cỡ 30 px, độ đậm 800 */
    Code,           /* Log, font JetBrains Mono, cỡ 13 px, độ đậm 500 */
};

/**
 * Áp dụng font, bảng màu và style của Mega Box cho cả app.
 *
 * Gọi một lần, sau khi tạo QApplication và trước khi tạo widget.
 *
 * @param app  Ứng dụng đang chạy
 */
void apply(QApplication &app);

/**
 * Lấy font theo kiểu chữ.
 *
 * Gọi sau apply() vì apply() mới nạp font.
 *
 * @param style  Kiểu chữ cần dùng
 * @return Font Manrope, riêng Code dùng JetBrains Mono. Không nạp được thì là Segoe UI và Consolas
 */
QFont font(TextStyle style);

/**
 * Vẽ một icon theo màu cho trước.
 *
 * Gọi khi painter đang vẽ, thường là trong paintEvent(). Không tìm thấy icon thì ghi log và
 * không vẽ gì.
 *
 * @param painter  Painter đang mở trên widget
 * @param name     Tên file trong assets/icons, không có đuôi .svg. Hoặc đường dẫn đầy đủ tới ảnh có
 *                 nền trong suốt
 * @param rect     Vùng vẽ, pixel
 * @param color    Màu thay cho màu có sẵn trong file
 */
void drawIcon(QPainter &painter, const QString &name, const QRectF &rect, const QColor &color);

} // namespace Theme
