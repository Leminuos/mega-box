# Mega Box

Thiết bị để bàn hỗ trợ PC đi kèm app Mega Box Studio.

- `firmware/`: chương trình cho board.
- `host/`: app Mega Box Studio.
- `docs/`: kiến trúc, giao thức và các mốc phát triển

## Build firmware

1. Mở **ESP-IDF 5.4 CMD** từ Start Menu rồi vào thư mục `firmware` của dự án.
2. Build:

```bat
idf.py build
```

3. Cắm Type-C của board vào PC, xem cổng COM mới xuất hiện trong Device Manager.
4. Nạp và xem log, thay `COMx` bằng cổng vừa tìm được:

```bat
idf.py -p COMx flash monitor
```

Thoát phần xem log bằng `Ctrl+]`.

## Build app

Mở cmd trong thư mục `host` và tạo file đường dẫn riêng:

```bat
copy CMakeUserPresets.json.example CMakeUserPresets.json
```

Mở `CMakeUserPresets.json`, sửa ba đường dẫn cho đúng máy của bạn, dùng dấu `/`.

| Biến | Trỏ tới |
|---|---|
| `QT_DIR` | Thư mục Qt, ví dụ `C:/Qt/6.10.1/mingw_64` |
| `MINGW_DIR` | Thư mục MinGW, ví dụ `C:/Qt/Tools/mingw1310_64` |
| `NINJA_DIR` | Thư mục chứa `ninja.exe`, ví dụ `C:/Qt/Tools/Ninja` |

**Build và chạy:**

```bat
cmake --preset debug
cmake --build --preset debug --target run
```

Lệnh đầu chỉ cần chạy lại khi đổi cấu hình CMake hoặc preset.

