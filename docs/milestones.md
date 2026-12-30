# Các mốc

Ký hiệu: `[x]` xong, `[~]` đang chờ kiểm tra, `[ ]` chưa làm. Làm theo thứ tự từ trên xuống.

## GĐ0 Nền móng
- [x] M0 Khung dự án, tài liệu thiết kế, firmware tối thiểu in một dòng log
- [x] M1 FW in log khởi động, thông tin chip, Flash, PSRAM
- [x] M2 App Qt mở cửa sổ trống
- [x] M3 USB CDC echo

## GĐ1 Màn hình và âm thanh cơ bản
- [x] M4 Màn hình hiện đỏ, xanh lá, xanh dương
- [x] M5 LVGL hiện "Mega Box", log FPS
- [x] M6 Chạm hiện chấm
- [x] M7 Loa bíp, không có tiếng "bụp"
- [x] M8 Splash kèm âm thanh khởi động

## GĐ2 Khung giao diện box
- [x] M9 Thanh trạng thái cố định: giờ, chuông, tên màn, Wi-Fi, pin (dữ liệu giả)
- [x] M10 Phần trăm pin thật trên thanh trạng thái
- [x] M11 Dock nổi mở bằng nút tạm, chuyển giữa các màn trống
- [x] M12 Vuốt từ mép dưới mở dock, hiệu ứng trượt, tự ẩn, vạch gợi ý
- [x] M13 Trang chính với dữ liệu giả: khối thời tiết 5 trạng thái, thẻ nhạc, thẻ thông báo; chạm thẻ thì mở màn tương ứng
- [x] M14 Màn Tất cả chế độ mở từ ⋮, chạm thì mở màn tương ứng
- [x] M15 Cài đặt: danh sách nhóm và màn Hiển thị, lưu NVS
- [x] M16 Cài đặt Âm thanh: âm lượng loa, bật/tắt tiếng chạm, lưu NVS
- [x] M17 Cài đặt Thiết bị: tên box, phiên bản firmware, pin, bộ nhớ, thời gian chạy
- [x] M18 Bảng quick panel vuốt từ thanh trạng thái xuống: thanh trượt sáng và âm lượng, Im lặng, Tắt tiếng box, Tự giảm sáng
- [x] M19 Hướng dẫn lần đầu "Vuốt lên để mở menu" và "Vuốt xuống để mở quickshare"

## GĐ3 Khung giao diện app
- [x] M20 Màu, font và thành phần chung theo màn "Hệ thống thiết kế": nút, công tắc, thẻ, nhãn trạng thái (giao diện sáng)
- [x] M21 Khung cửa sổ: thanh tiêu đề riêng, menu trái 8 mục, chuyển giữa các trang trống; cửa sổ hẹp thì menu chỉ còn icon
- [x] M22 Trang Tổng quan với dữ liệu giả: xem trước màn box, thông tin box, độ sáng và âm lượng, hồ sơ macro
- [x] M23 Trang Cài đặt với 7 mục: Màn hình box, Âm thanh box, Kết nối, Firmware, App, Sao lưu, Chẩn đoán.

## GĐ4 Kết nối
- [x] M24 Docs giao thức v1: header, loại tin, độ dài, dữ liệu, CRC. App và box trao đổi Ping/Pong, kết quả ghi vào log
- [ ] M25 Heartbeat, tự kết nối lại. App hiện "Đã kết nối" / "Mất kết nối", thanh trạng thái của box chuyển đỏ khi mất PC
- [ ] M26 Giờ trên box lấy từ PC
- [ ] M27 Màn Chờ PC sau splash khi chưa thấy PC, có nút dùng ngoại tuyến
- [ ] M28 App hiện màn Chưa kết nối và lỗi cổng COM đang bận. Mục Kết nối hiện cổng đang dùng. Mục Chẩn đoán có log trực tiếp, nút Gửi Ping, chép và xóa log
- [ ] M29 Trang Tổng quan hiện thông tin box thật, xem trước đúng màn box đang mở, chuyển màn box từ app
- [ ] M30 Mục Màn hình box và Âm thanh box: độ sáng, tự giảm sáng, âm lượng loa, âm thanh khởi động, âm khi chạm. Đổi bên nào thì bên kia cập nhật theo
- [ ] M31 Mục Firmware: hiện phiên bản đang chạy, khởi động lại box, đặt lại từ đầu

## GĐ5 Theo dõi PC
- [ ] M32 Qt đọc CPU/RAM, hiển thị trong app
- [ ] M33 Trang tổng quan với số liệu giả: 4 ô CPU, GPU, RAM, NET
- [ ] M34 Nối số liệu CPU/RAM thật mỗi giây, nút Tạm dừng gửi dữ liệu trong app
- [ ] M35 Thêm GPU, nhiệt độ, tốc độ mạng
- [ ] M36 Vuốt ngang giữa 5 trang, chấm chỉ trang, chạm ô thì tới trang đó; trang CPU có biểu đồ 60 giây
- [ ] M37 Trang GPU và Mạng có biểu đồ 60 giây
- [ ] M38 Trang Bộ nhớ: RAM, VRAM, các ổ đĩa
- [ ] M39 Trang Theo dõi PC trong app: bật/tắt CPU, GPU, Bộ nhớ, Mạng; chọn ổ đĩa, card mạng và tần suất cập nhật

## GĐ6 Macro
- [ ] M40 Lưới 6 phím nổi giả, chạm thì in log
- [ ] M41 Gửi sự kiện nút sang Qt, box hiện thông báo ngắn "đã gửi"
- [ ] M42 Qt thực thi: mở app, phím tắt, gõ chữ, chạy lệnh
- [ ] M43 Trang Macro trong app: kéo thả nút, sửa tên và hành động, áp dụng lên box, lưu NVS
- [ ] M44 Chọn icon trong app, gửi sang box
- [ ] M45 Nhiều trang nút (vuốt dọc), nhiều hồ sơ, tự đổi hồ sơ theo app đang mở

## GĐ7 Media
- [ ] M46 Qt đọc bài đang phát. Màn Media và thẻ nhạc trên Trang chính dùng dữ liệu thật, nút phát/dừng/chuyển bài gửi qua app
- [ ] M47 Ảnh bìa, thanh tiến độ, trộn bài, lặp lại
- [ ] M48 Âm lượng PC trong Bảng nhanh

## GĐ8 Thông báo và thời tiết
- [ ] M49 Màn Thông báo với dữ liệu giả, nút Xóa tất cả
- [ ] M50 Thông báo thật từ Windows: màn Thông báo, thẻ trên Trang chính, chuông trên thanh trạng thái
- [ ] M51 Trang Thông báo trong app: chọn app được gửi, giờ yên lặng, ẩn nội dung, gửi thông báo thử
- [ ] M52 Âm báo khi có thông báo, chọn âm trong Cài đặt Âm thanh, theo công tắc Im lặng
- [ ] M53 Thời tiết thật (Qt lấy rồi gửi sang box), chọn thành phố và đơn vị trong app, khối thời tiết đổi màu theo trạng thái

## GĐ9 Ổn định
- [ ] M54 Trình giả lập LVGL trên PC
- [ ] M55 Stress test 1 giờ, rút cắm cáp 50 lần
- [ ] M56 Qt chạy ở khay hệ thống có menu nhanh, tự khởi động cùng Windows, có bộ cài đặt

## GĐ10 Mở rộng
- [ ] M57 Màn Âm thanh: bộ trộn 5 kênh, tắt tiếng từng kênh; trang Âm thanh & Media trong app chọn kênh và nguồn nhạc ưu tiên
- [ ] M58 Tắt mic PC từ Bảng nhanh, trạng thái mic đồng bộ với phím Macro
- [ ] M59 Màn Tập trung: Pomodoro, âm báo hết phiên
- [ ] M60 Không làm phiền: tắt thông báo Windows khi đang tập trung
- [ ] M61 Màn Nguồn: khóa, ngủ, khởi động lại, tắt PC, có hộp xác nhận; trang Nguồn trong app
- [ ] M62 Ghim và sắp xếp icon trên dock: trong Cài đặt và bằng cách giữ ô ở màn Tất cả chế độ
- [ ] M63 Trang Trang chính & Dock trong app: chọn hai thẻ Trang chính, kiểu giờ, bật/tắt, ghim và sắp xếp chế độ
- [ ] M64 Thiết lập lần đầu trong app, bước 1 và 2: chờ cắm box, hướng dẫn khi không thấy box, thử chạm màn hình
- [ ] M65 Thiết lập lần đầu trong app, bước 3: chọn bộ nút mẫu, gửi lên box, màn Hoàn tất
- [ ] M66 Xuất và nhập cấu hình, ngôn ngữ tiếng Việt và tiếng Anh trong app

## GĐ11 Không dây
- [ ] M67 WiFi: chọn mạng ở mục Kết nối trong app, trạng thái thật trên thanh trạng thái và màn Cài đặt Kết nối của box
- [ ] M68 Ghép nối PC bằng mã 6 số: box hiện mã, nhập mã trong app
- [ ] M69 WebSocket qua WiFi (USB làm dự phòng)
- [ ] M70 Cập nhật firmware OTA từ app Qt: hộp xác nhận, màn tiến độ, kiểm tra phiên bản sau khi xong; nút kiểm tra ở Cài đặt Thiết bị
