# Các mốc

Ký hiệu: `[x]` xong, `[~]` đang chờ kiểm tra, `[ ]` chưa làm.

## GĐ0 Nền móng
- [x] M0 Khung dự án, tài liệu thiết kế, firmware tối thiểu in một dòng log
- [x] M1 FW in log khởi động, thông tin chip, Flash, PSRAM
- [~] M2 App Qt mở cửa sổ trống

## GĐ1 Kết nối
- [ ] M3 USB CDC echo
- [ ] M4 Qt mở cổng Serial: Ping/Pong hiện trong khung log
- [ ] M5 Giao thức v1: header, loại tin, độ dài, dữ liệu, CRC; loại bỏ gói lỗi
- [ ] M6 Heartbeat, báo mất kết nối, tự kết nối lại

## GĐ2 Màn hình và âm thanh cơ bản
- [ ] M7 Màn hình hiện đỏ, xanh lá, xanh dương
- [ ] M8 LVGL hiện "Mega Box", log FPS
- [ ] M9 Chạm hiện chấm
- [ ] M10 Loa bíp, không có tiếng "bụp"
- [ ] M11 Splash kèm âm thanh khởi động

## GĐ3 Khung giao diện
- [ ] M12 Thanh trạng thái cố định
- [ ] M13 Dock mở bằng nút tạm, chuyển giữa 4 chế độ trống và ⚙️
- [ ] M14 Vuốt từ mép dưới, hiệu ứng trượt, tự ẩn, vạch gợi ý
- [ ] M15 Cài đặt tối thiểu: độ sáng, bật/tắt âm thanh khởi động (NVS)
- [ ] M16 Trang chính với dữ liệu giả
- [ ] M17 Hướng dẫn lần đầu "Vuốt lên để mở menu"

## GĐ4 Theo dõi PC
- [ ] M18 Qt đọc CPU/RAM, hiển thị trong app
- [ ] M19 Chế độ Theo dõi với số liệu giả
- [ ] M20 Nối số liệu thật mỗi giây, thẻ PC trên Trang chính dùng số thật
- [ ] M21 Thêm GPU, nhiệt độ, tốc độ mạng
- [ ] M22 Biểu đồ 60 giây, ô đổi màu khi quá tải

## GĐ5 Macro
- [ ] M23 Lưới nút giả, chạm thì in log
- [ ] M24 Gửi sự kiện nút sang Qt
- [ ] M25 Qt thực thi: mở app, phím tắt, chạy lệnh
- [ ] M26 Qt cấu hình nút, gửi sang box, lưu NVS
- [ ] M27 Gửi icon từ PC sang box
- [ ] M28 Nhiều trang nút (vuốt dọc), tự đổi theo app đang mở

## GĐ6 Media
- [ ] M29 USB HID nút media (chạy được khi chưa mở Qt)
- [ ] M30 Qt đọc bài đang phát; Media và thẻ nhạc dùng dữ liệu thật
- [ ] M31 Ảnh bìa, thanh tiến độ, âm lượng tổng

## GĐ7 Ổn định
- [ ] M32 Trình giả lập LVGL trên PC
- [ ] M33 Stress test 1 giờ, rút cắm cáp 50 lần
- [ ] M34 Qt chạy ở khay hệ thống, tự khởi động, có bộ cài đặt

## GĐ8 Mở rộng
- [ ] M35 Bộ trộn âm thanh + nút tắt mic
- [ ] M36 Pomodoro
- [ ] M37 Thông báo
- [ ] M38 Thời tiết thật (Qt lấy rồi gửi sang box)
- [ ] M39 Cài đặt đầy đủ: ghim chế độ, ⋮ Thêm, giờ yên lặng, âm lượng loa
- [ ] M40 Qt bật/tắt, sắp xếp chế độ và chọn thẻ Trang chính

## GĐ9 Không dây
- [ ] M41 WiFi WebSocket (USB làm dự phòng)
- [ ] M42 Cập nhật firmware OTA từ app Qt

