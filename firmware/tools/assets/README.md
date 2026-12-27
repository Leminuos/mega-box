# Tool sinh font và icon

Tool đổi file `.ttf` và `.svg` thành code C để build vào firmware.

## Cài đặt

Cần Python và [Node.js](https://nodejs.org). Mở cmd trong thư mục `firmware`:

```bat
pip install -r tools\assets\requirements.txt
```

## Icon

1. Đặt file `.svg` vào `main/ui/icons`. `width` và `height` trong file là kích thước trên màn hình, tính bằng pixel.
2. Chạy `python tools\assets\gen_icons.py`.
3. Biểu tượng mới thì chạy `idf.py reconfigure` rồi build. CMake tự gom mọi file `icon_*.c`, không cần sửa `main/CMakeLists.txt`.

`home.svg` thành ảnh `icon_home`. Ảnh không có màu, tô màu trong code:

```c
#include "ui/icons/icons.h"

lv_image_set_src(icon, &icon_home);   // Từ home.svg
lv_obj_set_style_image_recolor(icon, THEME_COLOR_TEXT, 0);
lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
```

## Font

1. Đặt file `.ttf` vào `main/ui/fonts`.
2. Thêm hoặc sửa một dòng trong bảng `FONTS` ở đầu `gen_fonts.py`:

```python
("manrope_12_bold", "Manrope.ttf", 700, 12, f"{ASCII},{VIETNAMESE}", "Có đủ dấu tiếng Việt"),
```

Thứ tự: tên font trong code, file TTF, độ đậm, cỡ chữ (pixel), các ký tự cần có, ghi chú. Font có hiện tiếng Việt thì phải có `VIETNAMESE`.

3. Chạy `python tools\assets\gen_fonts.py`.
4. Thêm cỡ hoặc độ đậm mới cho Manrope thì chạy `idf.py reconfigure` rồi build. CMake tự gom mọi file `manrope_*.c` khi bật config `CONFIG_MEGA_BOX_FONT_MANROPE`.
5. Họ font khác thì thêm một tùy chọn tương tự vào `main/Kconfig.projbuild` và `main/CMakeLists.txt`.

## Lưu ý

- Không sửa tay file `.c` và `.h` được sinh ra, lần chạy sau sẽ ghi đè.
- Chỉ dùng font và biểu tượng có giấy phép rõ ràng.
