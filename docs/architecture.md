# Kiến trúc Mega Box

Mega Box gồm hai chương trình nói chuyện với nhau qua cáp USB:

```
+---------------+             +----- -----------+
| PC (Windows)  | <---USB---> | Box (ESP32-S3)  |
+---------------+             +-----------------+
```

App giữ phần xử lý và cấu hình. Box chỉ hiển thị theo dữ liệu nhận được và gửi lại thao tác của người dùng.

## Thư mục

| Thư mục | Vai trò |
|---|---|
| `firmware/main/main.c` | Khởi động, gọi các module theo thứ tự |
| `firmware/main/boards/es3c28p/` | Mọi thứ riêng của board: chân pin, khởi tạo phần cứng |
| `firmware/main/core/` | Dịch vụ dùng chung: USB, NVS, âm thanh,... |
| `firmware/main/protocol/` | Đóng gói và giải mã gói tin theo `protocol.md` |
| `firmware/main/ui/` | Giao diện LVGL |
| `host/` | App Qt Widgets, giao diện nằm trong `host/ui/` |
