# Custom Mega Box

Hướng dẫn từng bước để dev thêm hoặc đổi các phần của firmware và app.

Cách đặt tên và viết code theo [coding-standards.md](coding-standards.md), lệnh build và nạp trong [build-and-flash.md](build-and-flash.md).

## 1. Firmware

Đường dẫn trong phần này tính từ `firmware/main/`.

### 1.1. Thêm màn

Ví dụ thêm màn Ghi chú.

1. Tạo `ui/screens/screen_notes.c`:

```c
#include "ui/screens/screen_list.h"

#include "ui/theme.h"
#include "ui/widgets.h"

lv_obj_t *screen_notes_create(void)
{
    lv_obj_t *screen = screen_create_base();
    lv_obj_center(text_create(screen, "Chưa có ghi chú", THEME_COLOR_TEXT));
    return screen;
}
```

2. Khai báo `screen_notes_create()` trong `ui/screens/screen_list.h`.
3. Thêm `SCREEN_NOTES` vào `screen_id_t` trong `ui/screens.h`, trước `SCREEN_SETTINGS_DISPLAY`.
4. Thêm một dòng vào bảng `s_screens` trong `ui/screens.c`:

```c
[SCREEN_NOTES] = {"Ghi chú", screen_notes_create},
```

5. Tạo lối vào màn theo bảng dưới.
6. Chạy `idf.py reconfigure` để CMake thấy file mới, rồi build.

| Mở màn từ | Cách làm |
|---|---|
| Tất cả chế độ | Sửa bảng `s_modes` trong `ui/screens/screen_all_modes.c`. Lưới vừa đủ 9 ô, thêm ô thứ 10 thì phải thu nhỏ ô hoặc thay ô cũ |
| Dock | Sửa bảng `s_keys` trong `ui/dock.c`. Dock vừa đủ 7 nút, nên thay nút cũ thay vì thêm |
| Một nút bất kỳ | Gọi `screens_show(SCREEN_NOTES, 0)` trong callback của nút |

**Màn con của Cài đặt** cũng làm như trên, với ba điểm khác:

- Đặt mã màn giữa `SCREEN_SETTINGS_DISPLAY` và `SCREEN_SETTINGS_DEVICE`. Nằm ngoài khoảng này thì box không coi nó thuộc Cài đặt.
- Tạo màn bằng `settings_page_create()` để có sẵn tiêu đề và nút quay lại.
- Lối vào là bảng danh sách nhóm trong `ui/screens/screen_settings.c`.

### 1.2. Thêm cài đặt được lưu lại

1. Thêm trường vào `settings_t` trong `core/settings.h`.
2. Trong `core/settings.c`, thêm khóa NVS (tối đa 15 ký tự). Giá trị mặc định khác 0 thì ghi vào `s_settings`.
3. Cũng trong file đó, thêm vào `load()`, `settings_save()` và `log_settings()`. Giá trị có giới hạn thì kiểm tra khoảng trong `load()`.

Đổi giá trị từ giao diện:

```c
settings_t settings = *settings_get();
settings.brightness = 50;
settings_save(&settings);
```

`settings_save()` chỉ lưu. Muốn có tác dụng ngay thì gọi thêm hàm áp dụng, ví dụ `board_display_set_brightness()`.

### 1.3. Thêm dịch vụ

1. Tạo `core/<tên>.c` và `core/<tên>.h`.
2. Thêm file `.c` vào `SOURCES` trong `CMakeLists.txt`.
3. Dịch vụ cần khởi động thì gọi hàm khởi động trong `main.c`, sau những phần nó cần dùng.

### 1.4. Đổi giao diện

| Muốn đổi | Sửa ở đâu |
|---|---|
| Màu | `ui/theme.h` |
| Thành phần đơn giản, như hộp hay nhãn chữ | `ui/widgets.c` |
| Thành phần có hành vi riêng, như nút lún khi nhấn | File riêng trong `ui/`, như `ui/key.c` |
| Font | Bảng `FONTS` trong `firmware/tools/assets/gen_fonts.py`, rồi chạy lại script |
| Biểu tượng | File `.svg` trong `ui/icons/`, rồi chạy `gen_icons.py` |

Cách chạy hai script nằm trong [tools/assets/README.md](../firmware/tools/assets/README.md).

### 1.5. Đổi âm thanh

Thay file cùng tên trong `assets/sounds/` rồi build lại. File phải là WAV PCM 16 bit, 1 kênh, 24000 Hz. Cách chuyển đổi nằm trong [README của thư mục](../firmware/main/assets/sounds/README.md).

### 1.6. Dùng thêm phần cứng hoặc board khác

**Thêm phần cứng trên board đang dùng:**

1. Ghi chân pin vào `board_pins.h`. Không include file này ngoài `boards/`.
2. Khai báo hàm sử dụng trong `boards/board.h`.
3. Viết hàm trong `board.c`, khởi động phần cứng trong `board_init()`.

**Thêm board:**

1. Tạo thư mục `boards/<tên>/` có `board.c` và `board_pins.h`.
2. Viết đủ mọi hàm khai báo trong `boards/board.h`.
3. Đổi đường dẫn `board.c` trong `CMakeLists.txt`.
4. Kiểm tra cấu hình chip, flash và PSRAM trong `firmware/sdkconfig.defaults`.

Giao diện được căn cho màn hình 320x240. Board có kích thước màn khác thì phải chỉnh lại từng màn.

## 2. App

Đường dẫn trong phần này tính từ `host/`.

### 2.1. Thêm class

1. Tạo hai file cùng tên class, ví dụ `Badge.h` và `Badge.cpp`, đặt vào đúng thư mục:

| Loại | Thư mục |
|---|---|
| Thành phần dùng lại | `ui/widgets/` |
| Trang trong menu | `ui/pages/` |
| Dịch vụ | `services/` |
| Phần gọi API riêng của hệ điều hành | `platform/` |

2. Thêm cả hai file vào `qt_add_executable` trong `CMakeLists.txt`.

### 2.2. Đổi giao diện

| Muốn đổi | Sửa ở đâu |
|---|---|
| Màu, bo góc | `ui/Theme.h` |
| Kiểu chữ | `TextStyle` trong `ui/Theme.h` và `Theme::font()` trong `ui/Theme.cpp` |

**Thêm icon:**

1. Đặt file `.svg` vào `assets/icons/`, dùng `currentColor` ở chỗ cần tô màu.
2. Thêm file vào `qt_add_resources` của nhóm `icons` trong `CMakeLists.txt`.
3. Vẽ bằng `Theme::drawIcon()`, tên icon là tên file không có đuôi `.svg`.

## 3. Thêm loại tin giữa app và box

1. Định nghĩa loại tin trong [protocol.md](protocol.md) và tăng số phiên bản.
2. Thêm vào lớp `protocol` của cả firmware và app.
3. Nối vào dịch vụ trên app và màn trên box, theo luồng dữ liệu trong [architecture.md](architecture.md).
