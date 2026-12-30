# Build và nạp

Hướng dẫn cài công cụ, build firmware và app, nạp firmware và xem log. Các lệnh chạy trong cmd trên Windows.

## 1. Phiên bản

| Công cụ | Phiên bản | Ghi chú |
|---|---|---|
| ESP-IDF | **5.4** | Bản 5.4.0, target `esp32s3` |
| Qt | **6.10.3**, MinGW 64-bit | Tối thiểu 6.10 |
| MinGW | 13.1.0 | Cài kèm Qt |
| CMake | Từ 3.21 | Cho app. ESP-IDF tự có bản riêng |
| Ninja | 1.12.1 | Cài kèm Qt |

Thư viện của firmware được ghim phiên bản trong `firmware/main/idf_component.yml` và tự tải khi build lần đầu cần có mạng:

| Thư viện | Phiên bản |
|---|---|
| `lvgl/lvgl` | 9.5.0 |
| `espressif/esp_lvgl_port` | 2.9.3 |
| `espressif/esp_tinyusb` | 3.0.1 |
| `espressif/esp_codec_dev` | 1.6.2 |
| `espressif/esp_lcd_ili9341` | 2.1.0 |
| `espressif/esp_lcd_touch_ft5x06` | 1.1.1 |

## 2. Cài đặt

1. **ESP-IDF 5.4:** cài theo [hướng dẫn của Espressif](https://docs.espressif.com/projects/esp-idf/en/v5.4/esp32s3/get-started/windows-setup.html).
2. **Qt:** trong bộ cài Qt chọn Qt 6.10.3 bản MinGW 64-bit, cùng MinGW 13.1.0, CMake và Ninja. Trong phần Additional Libraries chọn thêm **Qt Serial Port**.

## 3. Firmware

### 3.1. Mở môi trường ESP-IDF

Mở **ESP-IDF 5.4 CMD** từ Start Menu hoặc chạy lệnh sau trong cmd:

```bat
cmd /k C:\Espressif\idf_cmd_init.bat <mã ESP-IDF>
```

Mã có dạng `esp-idf-...`, khác nhau trên từng máy (xem ở `idfSelectedId` trong `C:\Espressif\esp_idf.json`).

Các lệnh ở mục 3 đều chạy trong cửa sổ này, tại thư mục `firmware/`.

### 3.2. Lệnh thường dùng

| Lệnh | Việc |
|---|---|
| `idf.py build` | Build |
| `python tools\flash.py` | Build, nạp và chạy |
| `idf.py -p COMy monitor` | Xem log |
| `idf.py menuconfig` | Xem và thử cấu hình |
| `idf.py reconfigure` | Cập nhật danh sách file, sau khi thêm màn, font hoặc biểu tượng |
| `idf.py fullclean` | Xóa kết quả build |

Board có hai đường USB tới PC, dùng cho hai việc khác nhau:

| Cổng | Dùng để |
|---|---|
| Type-C | Nạp firmware, trao đổi dữ liệu với app |
| USB-UART | Xem log (`COMy`) |

### 3.3. Nạp firmware

Cắm Type-C và chạy tool:

```bat
python tools\flash.py
```

Script sẽ build trước, tự tìm cổng, đưa box vào chế độ nạp, nạp xong rồi chạy lại box. Xong thì in `Done, box is running`.

**Vào chế độ nạp bằng tay**, khi firmware quá cũ hoặc box bị treo:

1. Giữ **BOOT**.
2. Nhấn rồi thả **RESET**.
3. Thả **BOOT**.
4. Chạy lại `python tools\flash.py`.
5. Nạp xong thì nhấn **RESET**.

### 3.4. Xem log

Log xuất ra cổng UART của board, tốc độ 115200:

| Module | Board |
|---|---|
| RX | TX |
| TX | RX |
| GND | GND |

Thay `COMy` bằng cổng của module, thoát bằng `Ctrl+]`:

```bat
idf.py -p COMy monitor
```

Khởi động đúng thì log có dòng `Mega Box firmware started`.

### 3.5. Đổi cấu hình

`sdkconfig` là file được generate, không commit. Cấu hình cần giữ thì ghi vào `sdkconfig.defaults`, rồi xóa `sdkconfig` và build lại:

```bat
del sdkconfig
idf.py build
```

Giá trị được đổi trong `menuconfig` sẽ mất khi xóa `sdkconfig`.

### 3.6. Font và biểu tượng

Khi sửa hoặc thêm file `.ttf`, `.svg` và bảng `FONTS` thì sử dụng tool:

```bat
pip install -r tools\assets\requirements.txt
python tools\assets\gen_fonts.py
python tools\assets\gen_icons.py
```

Lệnh đầu chỉ chạy một lần. Không sửa tay file `.c` và `.h` được sinh ra. Chi tiết trong [tools/assets/README.md](../firmware/tools/assets/README.md).

## 4. App

### 4.1. Thiết lập môi trường Qt (làm lần đầu)

Mở cmd trong `host/` và chạy:

```bat
copy CMakeUserPresets.json.example CMakeUserPresets.json
```

Mở file vừa tạo và sửa ba đường dẫn cho đúng máy, dùng dấu `/`:

| Biến | Trỏ tới | Ví dụ |
|---|---|---|
| `QT_DIR` | Thư mục Qt | `C:/Qt/6.10.3/mingw_64` |
| `MINGW_DIR` | Thư mục MinGW | `C:/Qt/Tools/mingw1310_64` |
| `NINJA_DIR` | Thư mục chứa `ninja.exe` | `C:/Qt/Tools/Ninja` |

`CMakeUserPresets.json` là file riêng của từng máy, không commit.

### 4.2. Build

Mở cmd trong `host/` và chạy:

```bat
cmake --preset debug
cmake --build --preset debug --target run
```

| Lệnh | Việc |
|---|---|
| `cmake --preset debug` | Cấu hình. Chạy lần đầu và khi đổi preset |
| `cmake --build --preset debug` | Build |
| `cmake --build --preset debug --target run` | Build và chạy app |

File chạy là `host/build/debug/megabox-studio.exe`. Nên mở bằng target `run` vì lệnh này đã đặt sẵn `PATH` tới DLL của Qt. Bản debug mở kèm cửa sổ console để xem log.

## 5. Lỗi thường gặp

### Firmware

| Hiện tượng | Cách xử lý |
|---|---|
| `Run this in the ESP-IDF command prompt.` | Mở đúng cửa sổ ESP-IDF, xem mục 3.1 |
| `COMx is in use` | Đóng app hoặc chương trình đang mở cổng của box |
| `Box not found on USB` | Kiểm tra cáp có truyền dữ liệu, thử cổng USB khác, hoặc vào chế độ nạp bằng tay |
| `Box did not enter download mode` | Vào chế độ nạp bằng tay |
| `More than one board found` | Chỉ để lại một board ESP32-S3 |
| `Flashed, but the box has not started` | Nhấn RESET |
| Sửa `sdkconfig.defaults` nhưng không có tác dụng | Xóa `sdkconfig` rồi build lại |
| Thêm màn hoặc biểu tượng mới nhưng báo thiếu hàm | Chạy `idf.py reconfigure` |
| Không có log | Kiểm tra dây RX, TX có nối chéo và đang mở cổng của module, không phải cổng Type-C |
| Firmware lớn hơn phân vùng app | Tăng phân vùng app trong bảng phân vùng |

### App

| Hiện tượng | Cách xử lý |
|---|---|
| Không tìm thấy preset `debug` | Chưa tạo `CMakeUserPresets.json` |
| Không tìm thấy Qt6 hoặc trình biên dịch | Kiểm tra ba đường dẫn trong `CMakeUserPresets.json` |
| `cannot open output file megabox-studio.exe: Permission denied` | App đang chạy. Đóng app rồi build lại |
| Mở trực tiếp file `.exe` thì báo thiếu DLL | Dùng target `run` |
