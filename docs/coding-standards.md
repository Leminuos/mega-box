# Quy chuẩn code

Quy định cách tổ chức file, đặt tên, viết code và comment cho firmware (C) và app (C++/Qt). Không áp dụng cho code của bên thứ ba và file do tool sinh ra.

Các bước thêm màn, cài đặt, dịch vụ... nằm trong [custom.md](custom.md).

## 1. Nguyên tắc chung

1. Đơn giản trước, chạy đúng trước. Chưa có số đo thì không tối ưu.
2. Mỗi file một nhiệm vụ. Chỉ tách file mới khi phần đó được dùng lại hoặc là một phần riêng của sản phẩm.
3. Code thử tạm của một mốc viết thẳng trong `main.c` hoặc `main.cpp`, xóa khi mốc sau thay thế.
4. Không hardcode giá trị có ý nghĩa. Đặt tên cho nó, kèm đơn vị.
5. Lưu file ở UTF-8, thụt lề 4 dấu cách.

| Nội dung | Ngôn ngữ |
|---|---|
| Comment, tài liệu, chữ trên giao diện | Tiếng Việt |
| Tên trong code, log, commit | Tiếng Anh |

## 2. Tổ chức firmware

```text
firmware/
├── CMakeLists.txt              Tên và phiên bản firmware
├── sdkconfig.defaults          Cấu hình ESP-IDF cần giữ
├── main/
│   ├── main.c                  Khởi động, nối các module
│   ├── CMakeLists.txt          Danh sách file nguồn
│   ├── idf_component.yml       Thư viện và phiên bản
│   ├── boards/
│   │   ├── board.h             Giao diện chung của mọi board
│   │   └── es3c28p/            board.c, board_pins.h, thông số
│   ├── core/                   Dịch vụ không có giao diện
│   ├── protocol/               Đóng gói và tách tin
│   ├── ui/
│   │   ├── screens/            Mỗi màn một file screen_<tên>.c
│   │   ├── fonts/  icons/      File .ttf, .svg và code sinh ra
│   │   └── *.c, *.h            Khung giao diện và thành phần dùng lại
│   └── assets/                 File nhúng vào firmware
└── tools/                      Script Python
```

## 3. Code firmware (C)

### 3.1. Đặt tên

| Loại | Quy tắc | Ví dụ |
|---|---|---|
| File, hàm, biến | `snake_case` | `quick_panel.c`, `touch_sound` |
| Hàm public | Bắt đầu bằng tên module | `sound_set_volume()` |
| Hàm `static` | Động từ, không cần tên module | `create_bar()` |
| Callback sự kiện | `on_<sự kiện>` | `on_key_clicked()` |
| Biến `static` của file | Tiền tố `s_` | `s_is_open` |
| Tham số trả kết quả | Tiền tố `out_` | `out_percent` |
| Kiểu dữ liệu | Đuôi `_t` | `settings_t` |
| Macro, giá trị enum | `CHỮ_HOA`, enum có tiền tố chung | `SPLASH_MS`, `SCREEN_HOME` |
| Đơn vị | Ghi vào đuôi tên | `fade_ms`, `freq_hz`, `out_mv` |

Hàm tạo thành phần giao diện đặt tên `<thành phần>_create()`, ví dụ `slider_create()`.

### 3.2. Thứ tự trong file `.c`

1. Include: header của chính file, thư viện chuẩn, ESP-IDF và LVGL, header của dự án. Mỗi nhóm cách nhau một dòng trống.
2. Macro.
3. Kiểu dữ liệu riêng của file.
4. `TAG`, bảng const, biến `static`.
5. Hàm `static`.
6. Hàm public.

Include file của dự án bằng đường dẫn từ `main/`: `#include "core/sound.h"`. Mọi thứ không có trong `.h` đều phải là `static`.

### 3.3. Trình bày

```c
static void check_idle(lv_timer_t *timer)
{
    if (lv_display_get_inactive_time(NULL) >= AUTO_HIDE_MS) {
        dock_close();
    }
}
```

- Dấu `{` của hàm xuống dòng, của `if`, `for`, `while`, `switch` nằm cùng dòng.
- `if` luôn có `{ }`. Riêng thoát sớm được viết một dòng: `if (!s_is_open) return;`
- Dấu `*` đi với tên biến: `lv_obj_t *key`.
- Giữ dòng khoảng 120 ký tự.
- Biến và tham số con trỏ không bị sửa thì thêm `const`.
- Màu lấy từ `ui/theme.h`, không viết mã màu trong file màn.
- Không include `board_pins.h` ngoài `boards/`.

Các trường hợp hay gặp và cách trình bày:

**Gọi hàm nằm trong macro kiểm tra lỗi:** tách lời gọi ra trước, kiểm tra ở dòng sau.

```c
// Không tốt
ESP_RETURN_ON_ERROR(adc_oneshot_get_calibrated_result(s_battery_adc, s_battery_cali, s_battery_channel, &mv), TAG, "Battery ADC read failed");

// Tốt
esp_err_t err = adc_oneshot_get_calibrated_result(s_battery_adc, s_battery_cali, s_battery_channel, &mv);
ESP_RETURN_ON_ERROR(err, TAG, "Battery ADC read failed");
```

**Tính toán ngay trong tham số:** đặt tên cho kết quả rồi mới truyền vào.

```c
// Không tốt
lv_obj_t *card = settings_card_create(screen, column * (STAT_WIDTH + STAT_GAP), STAT_Y + row * (STAT_HEIGHT + STAT_GAP),
                                      STAT_WIDTH, STAT_HEIGHT);

// Tốt
const int32_t x = column * (STAT_WIDTH + STAT_GAP);
const int32_t y = STAT_Y + row * (STAT_HEIGHT + STAT_GAP);
lv_obj_t *card = settings_card_create(screen, x, y, STAT_WIDTH, STAT_HEIGHT);
```

**Khai báo hoặc gọi hàm không vừa một dòng:** xuống dòng ngay sau `(`, mỗi tham số một dòng, thụt vào 4 dấu cách, `)` nằm riêng một dòng. Vừa một dòng thì giữ nguyên một dòng.

```c
// Không tốt
static void create_level(level_t *level, int32_t column, const lv_image_dsc_t *icon, const char *name,
                         lv_event_cb_t on_changed, lv_event_cb_t on_released)

// Tốt
static void create_level(
    level_t *level,
    int32_t column,
    const lv_image_dsc_t *icon,
    const char *name,
    lv_event_cb_t on_changed,
    lv_event_cb_t on_released
)
{
    ...
}
```

**Log dài:** trình bày như gọi hàm. Không cắt chuỗi thành nhiều đoạn, để còn tìm được bằng công cụ tìm kiếm.

```c
ESP_LOGI(
    TAG,
    "Display ready: ILI9341 %ux%u, SPI %d MHz",
    s_display.width,
    s_display.height,
    LCD_PIXEL_CLOCK_HZ / 1000000
);
```

**Điều kiện có nhiều vế:** đặt tên cho điều kiện để `if` đọc như một câu. Khi ngắt dòng thì `&&` và `||` nằm ở cuối dòng.

```c
// Không tốt
if (!s_is_dimmed && settings->auto_dim && lv_display_get_inactive_time(NULL) >= settings->dim_after_s * 1000U) {
    dim_screen();
}

// Tốt
const bool is_idle = lv_display_get_inactive_time(NULL) >= settings->dim_after_s * 1000U;
if (settings->auto_dim && is_idle && !s_is_dimmed) {
    dim_screen();
}
```

**Nhiều `if` lồng nhau:** xử lý trường hợp không hợp lệ trước rồi thoát, phần chính nằm ngoài cùng.

```c
// Không tốt
if (key != NULL) {
    if (key->screen != screens_get_current()) {
        dock_close();
        screens_show(key->screen, 0);
    }
}

// Tốt
if (key == NULL) return;
if (key->screen == screens_get_current()) return;

dock_close();
screens_show(key->screen, 0);
```

**Nhiều đoạn giống nhau, chỉ khác giá trị:** đưa giá trị vào bảng rồi lặp.

```c
// Không tốt
create_key(bar, SCREEN_HOME, &icon_home);
create_key(bar, SCREEN_MACRO, &icon_macro);
create_key(bar, SCREEN_MEDIA, &icon_media);

// Tốt
static const dock_key_t s_keys[] = {
    {SCREEN_HOME, &icon_home},
    {SCREEN_MACRO, &icon_macro},
    {SCREEN_MEDIA, &icon_media},
};

for (size_t i = 0; i < KEY_COUNT; i++) {
    create_key(bar, &s_keys[i]);
}
```

**Struct có nhiều trường:** mỗi trường một dòng, ghi tên trường, có dấu phẩy ở trường cuối.

```c
const lvgl_port_touch_cfg_t touch_config = {
    .disp = disp,
    .handle = board_get_touch(),
};
```

**Hàm làm nhiều việc nối tiếp:** mỗi việc một hàm `static`, hàm chính chỉ còn danh sách các bước.

```c
static esp_err_t init_display(void)
{
    ESP_RETURN_ON_ERROR(init_backlight(), TAG, "Backlight init failed");
    ESP_RETURN_ON_ERROR(init_panel_io(&s_display.io), TAG, "Panel IO init failed");
    ESP_RETURN_ON_ERROR(init_panel(s_display.io, &s_display.panel), TAG, "Panel setup failed");
    return ESP_OK;
}
```

### 3.4. Error handling

- Hàm có thể thất bại thì trả về `esp_err_t`, kết quả trả về qua tham số `out_`.
- Trong module, dùng `ESP_RETURN_ON_ERROR()` và `ESP_RETURN_ON_FALSE()` kèm `TAG` và thông báo.
- Trong `main.c`, phần không thể thiếu dùng `ESP_ERROR_CHECK()`, phần thiếu vẫn chạy được dùng `ESP_ERROR_CHECK_WITHOUT_ABORT()`.
- Dữ liệu từ bên ngoài (NVS, USB, file) phải kiểm tra khoảng giá trị và độ dài trước khi dùng.

### 3.5. Task và khóa

- Gọi hàm `lv_*` hoặc hàm của `ui/` ngoài task LVGL thì phải giữ `lvgl_port_lock()`, giữ càng ngắn càng tốt.
- Callback của LVGL không làm việc lâu vì màn hình đứng lại trong lúc đó.
- Việc lặp lại trong giao diện dùng `lv_timer`, không tạo task mới. Tạm dừng timer khi không cần.
- Kéo thanh trượt thì chỉ áp dụng giá trị, thả tay mới lưu, để không ghi flash liên tục.

### 3.6. Log

```c
static const char *TAG = "usb";
```

| Mức | Dùng khi |
|---|---|
| `ESP_LOGE` | Chức năng không chạy được |
| `ESP_LOGW` | Có vấn đề nhưng vẫn chạy tiếp |
| `ESP_LOGI` | Mốc quan trọng: khởi động xong, đổi trạng thái |

Mỗi module một `TAG`. Không log trong vòng lặp hoặc timer, trừ khi giá trị thay đổi.

## 4. Comment firmware

Áp dụng cho mọi file `.c` và `.h` của firmware.

### 4.1. Nguyên tắc

1. Comment giải thích tại sao, không lặp lại những gì code đã thể hiện.
2. Viết ngắn. Lịch sử thay đổi để trong commit, không để trong comment.
3. Sửa code thì sửa luôn comment liên quan trong cùng commit.
4. Luôn ghi đơn vị cho đại lượng vật lý: ms, us, mV, Hz, bps.

| Vị trí | Kiểu |
|---|---|
| Hàm, kiểu dữ liệu | `/** ... */` (Doxygen) |
| Thành phần struct và enum, macro | `/**< ... */` cùng dòng |
| Trong thân hàm | `// ...` |

### 4.2. Hàm

- Hàm public: comment đặt tại khai báo trong `.h`, không lặp lại trong `.c`.
- Hàm `static`: tên đã rõ nghĩa thì không cần comment.

```c
/**
 * @brief Gửi dữ liệu lên PC.
 *
 * @warning Không gọi trong ISR hoặc trong callback của TinyUSB.
 *
 * @param[in] data  Dữ liệu cần gửi
 * @param[in] len   Số byte cần gửi
 *
 * @return
 *      - ESP_OK: đã đưa hết vào bộ đệm gửi, PC có thể chưa đọc
 *      - ESP_ERR_TIMEOUT: PC ngừng đọc hoặc chưa mở cổng, phần còn lại bị bỏ
 */
esp_err_t usb_cdc_write(const uint8_t *data, size_t len);
```

| Tag | Khi nào dùng |
|---|---|
| `@brief` | Bắt buộc |
| `@param[in]`, `[out]`, `[in,out]` | Bắt buộc với mỗi tham số, kèm đơn vị và khoảng giá trị |
| `@return` | Bắt buộc nếu hàm có giá trị trả về |
| `@warning` | Dùng sai có thể gây lỗi hệ thống |
| `@note` | Thông tin bổ sung, thêm khi thực sự cần |
| `@code{c}` ... `@endcode` | Ví dụ sử dụng cho API phức tạp |

Ghi thêm nếu có liên quan: blocking hay không, gọi được trong ISR không, thread-safe không, phải gọi trước hoặc sau hàm nào.

### 4.3. Struct, enum, macro

```c
#define SPLASH_MS   2500   /**< Thời gian hiện màn chào */

/**
 * @brief Cài đặt của box
 */
typedef struct {
    uint8_t brightness;     /**< Độ sáng màn hình, 0 đến 100 */
    uint16_t dim_after_s;   /**< Thời gian không chạm trước khi giảm sáng, giây */
} settings_t;
```

### 4.4. Trong thân hàm

```c
// Không tốt: lặp lại code
vTaskDelay(pdMS_TO_TICKS(120));   // Chờ 120 ms

// Tốt: nêu lý do
vTaskDelay(pdMS_TO_TICKS(120));   // ILI9341 cần 120 ms sau reset mới nhận lệnh
```

Phải có comment khi gặp:

- Hằng số delay, timeout, số lần thử lại
- Thứ tự thao tác hay khởi tạo bắt buộc
- Critical section hoặc mutex: đang bảo vệ dữ liệu gì
- Công thức hoặc phép tính fixed-point
- Vòng lặp rỗng hoặc vòng lặp chờ cờ

## 5. Tổ chức app

```text
host/
├── CMakeLists.txt              File nguồn, resource, phiên bản app
├── CMakePresets.json           Cấu hình build chung, không chứa đường dẫn máy
├── main.cpp                    Tạo ứng dụng và mở cửa sổ
├── assets/icons/               File .svg
├── ui/
│   ├── MainWindow.*            Cửa sổ chính
│   ├── Theme.*                 Màu, kiểu chữ, icon
│   ├── pages/                  Mỗi trang trong menu một class
│   └── widgets/                Thành phần dùng lại
├── services/                   Số liệu PC, macro, media, thông báo
├── platform/                   Phần riêng của từng hệ điều hành
├── device/                     Kết nối và trạng thái của box
└── protocol/                   Đóng gói và tách tin
```

## 6. Code app (C++)

### 6.1. Đặt tên

| Loại | Quy tắc | Ví dụ |
|---|---|---|
| Class và file của class | `PascalCase` | `StatusLabel`, `StatusLabel.cpp` |
| Hàm, biến | `camelCase` | `sizeHint()`, `textWidth` |
| Biến thành viên | Tiền tố `m_` | `m_focusOutline` |
| Hằng số, giá trị enum | `PascalCase` | `CardRadius`, `Variant::Primary` |
| Nhóm log | Tiền tố `lc` | `lcTheme` |

Enum dùng `enum class` và đặt trong class sở hữu nó.

### 6.2. Class

- Thứ tự: `public`, `protected`, `private`. Hàm trước, biến sau.
- Class kế thừa `QObject` có `Q_OBJECT` và nhận `QWidget *parent = nullptr` ở cuối hàm khởi tạo.
- Hàm khởi tạo gọi được với một tham số thì thêm `explicit`. Hàm viết đè dùng `override`.
- Header khai báo trước class thay vì include khi chỉ dùng con trỏ.
- Hằng số và hàm chỉ dùng trong một file `.cpp` thì đặt trong namespace không tên hoặc để `static`.

### 6.3. Dùng Qt

- `QObject` tạo bằng `new` phải có parent hoặc được đưa vào layout để Qt tự xóa. Đối tượng khác thì để trên stack hoặc dùng `std::unique_ptr`.
- `connect` dùng con trỏ hàm, không dùng `SIGNAL()` và `SLOT()`. Kết nối với lambda thì truyền đối tượng nhận làm tham số thứ ba.
- Sắp xếp bằng layout, không đặt tọa độ cố định trong trang.
- Không chờ đợi trong luồng giao diện. Dùng signal hoặc `QTimer`; việc nặng thì chuyển sang luồng khác.
- Màu và font lấy từ `Theme`, không dùng stylesheet.
- Thành phần tự vẽ phải dùng được bằng bàn phím, có viền focus và có `accessibleName` nếu không có chữ.

### 6.4. Trình bày

```cpp
void FocusOutline::focusIn(Qt::FocusReason reason)
{
    if (isKeyboardReason(reason))
        setWidget(m_target);
}
```

- Dấu `{` của class và hàm xuống dòng, của câu lệnh nằm cùng dòng.
- Thân chỉ có một câu lệnh nằm trên một dòng thì bỏ `{ }`. Câu lệnh kéo dài nhiều dòng thì vẫn có `{ }`.
- Giữ dòng dưới 100 ký tự.
- Include: header của chính file, Qt, header của dự án.
- Không để cảnh báo khi build với `-Wall -Wextra`.

Các trường hợp ở mục 3.3 cũng áp dụng cho app. Dưới đây là các trường hợp riêng của C++ và Qt.

**Điều kiện không vừa một dòng:** mỗi vế một dòng, `&&` và `||` nằm đầu dòng, các vế canh thẳng nhau.

```cpp
// Không tốt
const bool fromKeyboard = reason == Qt::TabFocusReason || reason == Qt::BacktabFocusReason
                              || reason == Qt::ShortcutFocusReason;

// Tốt
const bool fromKeyboard = reason == Qt::TabFocusReason
                       || reason == Qt::BacktabFocusReason
                       || reason == Qt::ShortcutFocusReason;
```

**So sánh một biến với nhiều giá trị, dùng ở nhiều nơi:** tách thành hàm có `switch`.

```cpp
static bool isKeyboardReason(Qt::FocusReason reason)
{
    switch (reason) {
    case Qt::TabFocusReason:
    case Qt::BacktabFocusReason:
    case Qt::ShortcutFocusReason:
        return true;
    default:
        return false;
    }
}
```

**Toán tử `? :` lồng nhau:** tách thành hàm, trả về từng trường hợp. `? :` chỉ dùng khi có đúng hai lựa chọn.

```cpp
// Không tốt
painter.setBrush(isDown() ? Theme::Line : hovered ? Theme::SurfaceAlt : Theme::Surface);

// Tốt
QColor Button::backgroundColor() const
{
    if (isDown()) return Theme::Line;
    if (underMouse()) return Theme::SurfaceAlt;
    return Theme::Surface;
}

painter.setBrush(backgroundColor());
```

**Danh sách khởi tạo của hàm khởi tạo:** vừa một dòng thì để một dòng, không thì mỗi thành viên một dòng, theo thứ tự khai báo trong class.

```cpp
Button::Button(const QString &text, Variant variant, QWidget *parent)
    : QPushButton(text, parent),
      m_variant(variant),
      m_focusOutline(new FocusOutline(this))
{
```

**Tạo và cấu hình nhiều widget:** mỗi widget một khối gồm tạo, cấu hình, đưa vào layout. Các khối cách nhau một dòng trống.

```cpp
// Không tốt
auto *nameLabel = new QLabel("Tên box");
auto *saveButton = new Button("Lưu", Button::Variant::Primary);
nameLabel->setFont(Theme::font(Theme::TextStyle::BodyBold));
saveButton->setEnabled(false);
layout->addWidget(nameLabel);
layout->addWidget(saveButton);

// Tốt
auto *nameLabel = new QLabel("Tên box");
nameLabel->setFont(Theme::font(Theme::TextStyle::BodyBold));
layout->addWidget(nameLabel);

auto *saveButton = new Button("Lưu", Button::Variant::Primary);
saveButton->setEnabled(false);
layout->addWidget(saveButton);
```

**Tạo giá trị ngay trong lời gọi hàm:** đặt tên trước rồi truyền vào.

```cpp
// Không tốt
painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), Theme::CardRadius - 0.5, Theme::CardRadius - 0.5);

// Tốt
const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
const qreal radius = Theme::CardRadius - 0.5;
painter.drawRoundedRect(frame, radius, radius);
```

**`connect` không vừa một dòng:** mỗi tham số một dòng, để thấy rõ ai gửi, tín hiệu gì, ai nhận, gọi hàm nào.

```cpp
connect(
    m_brightnessSlider,
    &QSlider::valueChanged,
    this,
    &DisplaySettingsPage::updateBrightnessLabel
);
```

**Lambda trong `connect`:** chỉ dùng khi thân có một câu lệnh. Dài hơn thì chuyển thành hàm thành viên.

```cpp
// Không tốt
connect(saveButton, &QPushButton::clicked, this, [this] {
    // Nhiều dòng xử lý
});

// Tốt
connect(saveButton, &QPushButton::clicked, this, &SettingsPage::save);
```

**`paintEvent` dài:** mỗi phần cần vẽ một hàm, `paintEvent` chỉ còn thứ tự vẽ.

```cpp
void StatusLabel::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    drawBackground(painter);
    drawIcon(painter);
    drawText(painter);
}
```

**Hàm khởi tạo dựng cả trang:** mỗi khối trên trang một hàm trả về widget.

```cpp
SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(createDisplayCard());
    layout->addWidget(createSoundCard());
    layout->addStretch();
}
```

### 6.5. Log

```cpp
Q_LOGGING_CATEGORY(lcTheme, "theme")

qCWarning(lcTheme) << "Missing icon" << name;
```

Dùng `qCInfo`, `qCWarning`, `qCCritical` với nhóm log của file, không dùng `qDebug()` trần.

## 7. Comment app

Áp dụng cho mọi file `.cpp` và `.h` của app, theo các nguyên tắc ở mục 4.1.

Phần `public` trong `.h` có comment để người dùng class không phải đọc `.cpp`. Trong `.cpp` thì mặc định là không comment, chỉ viết khi code không tự nói được lý do.

| Vị trí | Kiểu |
|---|---|
| Class, hàm, method, signal, slot trong `.h` | `/** ... */` ở dòng trên, IDE hiện nội dung khi rê chuột |
| Giá trị enum, hằng số | `/* ... */` cùng dòng |
| Trong file `.cpp` | `// ...` ở dòng trên |

### 7.1. Trong file `.h`

Viết cho người dùng class. Không lặp lại trong `.cpp`.

**Class:** trình bày class dùng để làm gì và chịu trách nhiệm gì.

```cpp
/**
 * Khung nền trắng bo góc, chứa nội dung của một nhóm.
 */
class Card : public QWidget
{
}
```

**Hàm, method, signal, slot:** dùng chung một form, các phần theo đúng thứ tự.

```cpp
/**
 * Dùng làm gì.
 *
 * Gọi thế nào: gọi khi nào, trước hoặc sau hàm nào, điều cần tránh.
 *
 * @param tên  Ý nghĩa, đơn vị, khoảng giá trị
 * @return Ý nghĩa, giá trị đặc biệt khi lỗi hoặc chưa có dữ liệu
 */
```

| Phần | Khi nào viết |
|---|---|
| Dùng làm gì | Luôn có, một câu |
| Gọi thế nào | Khi có điều kiện: thứ tự gọi, luồng chạy, ai xóa đối tượng |
| `@param` | Mỗi tham số một dòng, canh thẳng phần mô tả. Bỏ `parent` của Qt |
| `@return` | Khi hàm có giá trị trả về |

Phần nào không có gì để nói thì bỏ cả phần đó. Chỉ còn câu đầu thì vẫn viết dạng khối như phần Class.

Hàm hoặc method:

```cpp
/**
 * Vẽ một icon SVG theo màu cho trước.
 *
 * Gọi khi painter đang vẽ, thường là trong paintEvent(). Không tìm thấy icon thì ghi log và không vẽ gì.
 *
 * @param painter  Painter đang mở trên widget
 * @param name     Tên file trong assets/icons, không có đuôi .svg
 * @param rect     Vùng vẽ, pixel
 * @param color    Màu thay cho currentColor trong file SVG
 */
void drawIcon(QPainter &painter, const QString &name, const QRectF &rect, const QColor &color);
```

Method có giá trị trả về:

```cpp
/**
 * Lấy phần trăm pin của box.
 *
 * @return 0 đến 100, hoặc -1 khi chưa nhận được dữ liệu
 */
int batteryPercent() const;
```

Signal, phần thứ hai nói **phát khi nào**:

```cpp
signals:
    /**
     * Báo người dùng đã chọn độ sáng mới.
     *
     * Phát một lần khi thả tay, không phát trong lúc kéo.
     *
     * @param percent  Độ sáng, 0 đến 100
     */
    void brightnessChanged(int percent);
```

Slot, phần thứ hai nói **nối với signal nào**:

```cpp
public slots:
    /**
     * Cập nhật nhãn trạng thái kết nối.
     *
     * Nối với Device::stateChanged().
     *
     * @param state  Trạng thái mới
     */
    void setConnectionState(StatusLabel::State state);
```

Không cần comment:

- Hàm viết đè như `paintEvent()`, `sizeHint()`, trừ khi hành vi khác thường
- Hàm khởi tạo chỉ nhận `parent`
- Hàm và slot `private` có tên đã rõ nghĩa

**Enum và hằng số:** comment canh thẳng nhau.

```cpp
enum class TextStyle {
    PageTitle,   /* Cỡ 26 px, độ đậm 800 */
    CardTitle,   /* Cỡ 16 px, độ đậm 800 */
    Body,        /* Cỡ 14 px, độ đậm 600 */
};
```

### 7.2. Trong file `.cpp`

Nói lý do, không nói lại việc code đang làm. Mỗi comment một dòng, đứng ngay trên đoạn code liên quan.

Không tốt:

```cpp
// Trả về 0 nếu là mặt nạ của khung focus
if (hint == SH_FocusFrame_Mask)
    return 0;
```

Tốt:

```cpp
// Mặt nạ mặc định cắt mất bốn góc bo của viền
if (hint == SH_FocusFrame_Mask)
    return 0;
```

Con số ghép từ nhiều phần thì viết thành phép tính có tên, không cần comment:

```cpp
constexpr int FocusGap = 2;
constexpr int FocusLineWidth = 2;
constexpr int FocusMargin = FocusGap + FocusLineWidth;
```

Phải có comment khi gặp:

- Cách làm vòng để tránh lỗi hoặc giới hạn của Qt hay Windows
- Thứ tự gọi bắt buộc
- Thời gian chờ, số lần thử lại
- Dữ liệu dùng chung giữa các luồng: khóa nào bảo vệ dữ liệu gì

### 7.3. Không viết

| Loại comment | Thay bằng |
|---|---|
| Mô tả từng bước của hàm dài | Tách mỗi bước thành một hàm có tên rõ nghĩa |
| Giải thích một tên khó hiểu | Đổi tên |
| Code cũ để trong comment | Xóa, đã có git |
| Tiêu đề chia vùng như `// ===== Slots =====` | Bỏ, thứ tự trong class đã có quy định |

## 8. Commit

Viết bằng tiếng Anh, dạng `type(scope): summary`:

```text
feat(ui): add quick panel
fix(sound): check WAVE tag in WAV header
```

| Type | Dùng khi |
|---|---|
| `feat` | Thêm chức năng |
| `fix` | Sửa lỗi |
| `refactor` | Sắp xếp lại code, không đổi hành vi |
| `perf` | Chạy nhanh hơn |
| `docs` | Chỉ sửa tài liệu |
| `build`, `test`, `chore` | Cấu hình build, script thử, việc lặt vặt |

- `scope` là module hoặc lớp: `ui`, `core`, `board`, `usb`, `sound`.
- Mỗi commit một việc. Thân commit nói làm gì và vì sao, chỉ thêm khi thực sự cần.
- Đổi giao thức thì sửa [protocol.md](protocol.md) và tăng số phiên bản trong cùng đợt.
