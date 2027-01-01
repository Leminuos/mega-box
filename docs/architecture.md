# Kiến trúc Mega Box

Mô tả các thành phần của hệ thống, trách nhiệm của từng phần và cách chúng phối hợp.

## 1. Tổng quan

Hệ thống gồm hai chương trình: **Mega Box Studio** chạy trên PC và **firmware** chạy trên box. App lấy dữ liệu và ra lệnh cho hệ điều hành, box hiển thị và nhận thao tác.

```mermaid
flowchart LR
    subgraph PC["PC"]
        WIN["<b>Hệ điều hành</b><br/>CPU · GPU · RAM<br/>media · âm thanh<br/>thông báo<br/>thời tiết"]
        subgraph APP["Mega Box Studio"]
            AUI["UI"]
            ASV["Services"]
            ADV["Protocol"]
        end
    end

    subgraph BOX["Box"]
        subgraph FW["Firmware"]
            FPR["Protocol"]
            FSV["Services"]
            FUI["UI"]
        end
        HW["<b>Phần cứng</b><br/>display · touch<br/>speaker<br/>battery · flash"]
    end

    WIN -- "dữ liệu" --> ASV
    ASV -- "lệnh" --> WIN
    AUI <--> ADV
    ASV <--> ADV
    ADV <== "USB hoặc WiFi" ==> FPR
    FPR <--> FSV
    FPR <--> FUI
    FSV <--> HW
    FUI <--> HW
```

## 2. Nguyên tắc thiết kế

1. **App xử lý, box hiển thị.** Box không biết gì về PC. Mọi dữ liệu đều do host app gửi sang.
2. **Phản hồi tại chỗ.** Vẽ màn hình, hiệu ứng và xử lý vuốt chạm ngay trên box, không chờ PC.
3. **Box tự chạy được.** Mất PC thì box vẫn dùng được, chỉ phần dữ liệu từ PC ngừng cập nhật.
4. **Hai bên chỉ biết nhau qua giao thức.** [protocol.md](protocol.md) là hợp đồng duy nhất.
5. **Phần cứng nằm sau một giao diện chung.** Đổi board không ảnh hưởng tới dịch vụ và giao diện.
6. **Phụ thuộc một chiều.** Lớp trên gọi lớp dưới, lớp dưới báo lên bằng callback hoặc signal.

## 3. Firmware

### 3.1. Các layer

```text
+-------------------------------------------------------------------+
|  main        Khởi động                                            |
+-------------------------------------------------------------------+
|  ui          màn hình, dock, quick panel, status bar              |
+--------------------------------+----------------------------------+
|  core        Dịch vụ           |  protocol    Đóng gói            |
+--------------------------------+----------------------------------+
|  boards      Giao diện phần cứng chung, phần riêng từng board     |
+-------------------------------------------------------------------+
|  ESP-IDF · FreeRTOS · LVGL · TinyUSB                              |
+-------------------------------------------------------------------+
```

| Layer | Thư mục | Trách nhiệm |
|---|---|---|
| ui | `firmware/main/ui/` | Vẽ giao diện bằng LVGL. |
| core | `firmware/main/core/` | Đường truyền, cài đặt, âm thanh, pin, thông tin hệ thống |
| protocol | `firmware/main/protocol/` | Đóng gói và giải mã bản tin, quản lý kết nối. |
| boards | `firmware/main/boards/` | `board.h` là giao diện chung, mỗi board một thư mục riêng. |
| main | `firmware/main/main.c` | Khởi động theo thứ tự, tạo task, nối callback giữa các lớp |

### 3.2. Trình tự boot

1. **Bootloader:** nạp firmware và chuẩn bị bộ nhớ.
2. **Cài đặt:** đọc cài đặt đã lưu, vì các bước sau cần độ sáng, âm lượng...
3. **Kênh nối PC:** mở đường truyền trước phần cứng để phần cứng có lỗi thì vẫn nạp lại được firmware.
4. **Phần cứng:** khởi động các phần board có. Đèn nền vẫn tắt.
5. **Màn splash:** khởi động giao diện, vẽ xong màn splash rồi mới bật đèn nền để người dùng không thấy màn hình trống.
6. **Giao diện chính:** tạo các thành phần dùng chung rồi mở Trang chính. Chưa thấy PC thì mở màn Chờ PC, khi kết nối được hoặc người dùng chọn dùng ngoại tuyến thì chuyển sang Trang chính.
7. **Hoạt động:** các task chạy độc lập, `main` chỉ còn làm việc định kỳ.

Khi một bước bị lỗi:

| Loại | Ví dụ | Cách xử lý |
|---|---|---|
| Bắt buộc | Màn hình, cảm ứng, giao diện | Ghi log rồi khởi động lại |
| Không bắt buộc | Cài đặt, âm thanh, pin | Ghi log, dùng mặc định hoặc tắt chức năng đó, boot tiếp |

### 3.3. Các task

| Task | Core | Độ ưu tiên | Vai trò |
|---|---|---|---|
| `TinyUSB` | 1 | 5 | Xử lý USB, gọi callback khi có dữ liệu hoặc khi cổng đóng mở |
| `usb_rx` | Bất kỳ | 5 | Đọc dữ liệu từ PC, giải mã bản tin, chuyển tới `core` hoặc `ui` |
| `sound` | Bất kỳ | 5 | Phát mọi âm thanh, từng khối 10 ms |
| `taskLVGL` | Bất kỳ | 4 | Vẽ màn hình, đọc cảm ứng, chạy mọi callback và timer của giao diện |
| `remote` | Bất kỳ | 2 | Báo thông tin box, cài đặt, màn đang mở, hình màn hình, phím macro vừa chạm, lệnh nhạc, âm lượng PC và yêu cầu xóa thông báo cho app. Lưu bộ phím macro |
| `main` | 0 | 1 | Khởi động |

## 4. App

```text
+-------------------------------------------------------------------+
|  ui          Cửa sổ, trang, thành phần dùng lại                   |
+-------------------------------------------------------------------+
|  services    Số liệu PC, macro, media, thông báo, thời tiết       |
+--------------------------------+----------------------------------+
|  platform    Phần riêng của    |  device      Tìm box, kết nối    |
|              từng hệ điều hành +----------------------------------+
|                                |  protocol    Đóng gói, tách tin  |
+--------------------------------+----------------------------------+
|  Qt · hệ điều hành                                                |
+-------------------------------------------------------------------+
```

| Lớp | Thư mục | Trách nhiệm |
|---|---|---|
| ui | `host/ui/` | Hiển thị trạng thái, nhận cấu hình từ người dùng |
| services | `host/services/` | Mỗi dịch vụ phụ trách một lĩnh vực, giống nhau trên mọi hệ điều hành |
| platform | `host/platform/` | Lấy dữ liệu và ra lệnh cho hệ điều hành. Là phần duy nhất gọi API riêng của Windows hay Linux |
| device | `host/device/` | Đại diện cho box trong app, che đi việc đang dùng USB hay WiFi |
| protocol | `host/protocol/` | Bản tương ứng của lớp protocol trên firmware |

## 5. Giao tiếp giữa box và host

App luôn là bên mở kết nối. Khi đã kết nối, cả hai bên đều chủ động gửi được.

### 5.1. Các kênh

| Kênh | Đặc điểm |
|---|---|
| USB CDC | Cắm là dùng, đồng thời cấp nguồn và nạp firmware |
| WiFi (WebSocket) | Phải ghép nối bằng mã trước khi trao đổi dữ liệu |
| UART | Tách riêng để log không lẫn vào dữ liệu |

Nội dung bản tin giống nhau trên USB và WiFi.

### 5.2. Nhóm message

Danh sách đầy đủ, định dạng và mã từng message nằm trong `docs/protocol.md`.

| Hướng | Nhóm | Nội dung |
|---|---|---|
| Hai chiều | **Link** | Ping, heartbeat |
| App → Box | **Display** | Số liệu PC, bài đang phát, thông báo, thời tiết, giờ |
| App → Box | **Control** | Đổi cài đặt, đổi bố cục nút, chuyển màn, khởi động lại box |
| Box → App | **Event** | Chạm nút macro, điều khiển nhạc, lệnh nguồn PC |
| Box → App | **Device** | Thông tin box, pin, cài đặt hiện tại, màn đang mở |
| Hai chiều | **Transfer** | Gửi icon, ảnh bìa và firmware theo từng phần |

### 5.3. Trạng thái kết nối

```mermaid
stateDiagram-v2
    direction LR
    state "Chưa kết nối" as OFF
    state "Đang kết nối" as WAIT
    state "Đã kết nối" as ON

    [*] --> OFF
    OFF --> WAIT: thấy box
    WAIT --> ON: box trả lời
    WAIT --> OFF: không trả lời
    ON --> OFF: mất heartbeat hoặc rút cáp
```

| Trạng thái | App | Box |
|---|---|---|
| Chưa kết nối | Tìm box, thử lại định kỳ | Báo mất PC trên status bar, vẫn dùng được |
| Đang kết nối | Gửi Ping, chờ Pong | Trả lời Ping |
| Đã kết nối | Gửi dữ liệu, nhận thao tác | Hiển thị dữ liệu, gửi thao tác |

Có hai trường hợp chưa kết nối được mà app báo riêng: cổng đang bị app khác giữ (vẫn thử lại định kỳ) và box dùng phiên bản giao thức khác (chờ rút cáp hoặc người dùng bấm Thử lại).

Heartbeat giúp phát hiện mất kết nối kể cả khi cáp vẫn cắm, ví dụ một bên bị treo.

### 5.4. Trình tự một lần kết nối

```mermaid
sequenceDiagram
    participant A as App
    participant B as Box

    A->>B: Mở cổng, gửi Ping
    B-->>A: Pong
    Note over A,B: Khác phiên bản giao thức thì dừng, app báo cần cập nhật
    A->>B: Hỏi thông tin box
    B-->>A: Phiên bản firmware, cài đặt, màn đang mở
    A->>B: Giờ, thời tiết, bố cục nút, bài đang phát
    loop Khi đang kết nối
        A->>B: Heartbeat, số liệu PC
        B-->>A: Heartbeat, thao tác của người dùng
    end
```

Mỗi lần kết nối, app gửi lại toàn bộ dữ liệu cần hiển thị. Box không dựa vào dữ liệu của lần trước nên hai bên luôn khớp nhau sau khi rút cắm.

## 6. Mở rộng hệ thống

Các bước cụ thể nằm trong [custom.md](custom.md).

## 7. Quyết định thiết kế

| Quyết định | Lý do | Đánh đổi |
|---|---|---|
| App xử lý, box hiển thị | Dữ liệu và quyền điều khiển nằm ở PC, firmware đơn giản | Phần lớn chức năng cần app đang chạy |
| USB CDC | Hệ điều hành nào cũng nhận là cổng nối tiếp, không cần driver riêng, dùng chung cáp nguồn | Là luồng byte, phải tự tách khung |
| Log ra UART riêng | Không lẫn log vào dữ liệu gửi cho app | Cần module USB-UART để xem log |
| Ngắt USB 200 ms trước khi bật TinyUSB | Chip tự mở cổng USB có sẵn khi vừa có điện. Không ngắt thì có cổng USB trên PC vẫn giữ cổng cũ, app không thấy box | Khởi động chậm thêm 200 ms |
| Vào chế độ nạp bằng cách mở rồi đóng cổng ở 1200 bps | Nạp firmware không phải nhấn BOOT và RESET | Tốc độ 1200 bps cần dành riêng cho việc này |
| Tạo màn khi mở, xóa khi rời | Tiết kiệm bộ nhớ | Phải dựng lại màn mỗi lần mở |
| Vẽ trọn khung hình trong PSRAM rồi mới gửi ra màn hình | Tránh thấy phần đang vẽ dở | Tốn thêm PSRAM |
| Chạy mã lệnh từ PSRAM | Nhanh hơn đọc từ flash | Tốn thêm PSRAM |
| App xem trước bằng hình box gửi sang | Luôn đúng với màn thật, màn mới không phải vẽ lại trong app | Tốn đường truyền và thêm khoảng 7 ms mỗi lần box vẽ cả màn, nên chỉ gửi khi trang Tổng quan đang hiện |
| Theme Paper, font Manrope | Box và app cùng một phong cách | - |
| Box có sẵn icon macro thông dụng, app chỉ gửi mã | Không phải gửi và lưu ảnh cho phần lớn phím | Thêm icon có sẵn thì phải cập nhật firmware |
| Icon khác do app đổi sẵn thành 24 × 24 một màu, box chỉ xin icon còn thiếu | Box không phải giải mã ảnh, mỗi icon chỉ gửi một lần | Ảnh nhiều màu chỉ còn hình dáng |
| Icon nhận từ app nằm ở phân vùng `icons` 128 KB, tách khỏi cài đặt | Phân vùng cài đặt chỉ có 24 KB, không đủ khi có nhiều trang nút | Đặt lại box phải xóa cả hai phân vùng |
| Hồ sơ macro nằm trên PC, box chỉ lưu hồ sơ Mặc định | Hồ sơ đổi theo app đang mở, lưu mỗi lần đổi sẽ ghi flash liên tục | Chưa có app thì box chỉ có bộ nút Mặc định |
| Khi đã kết nối, app xem cửa sổ đang mở 4 lần mỗi giây, thấy cùng một app hai lần liền mới đổi hồ sơ | Đơn giản, box không nhảy khi lướt qua nhiều cửa sổ | Đổi hồ sơ chậm tối đa khoảng 0,5 giây |
| App hỏi Windows bài đang phát 4 lần mỗi giây, trên luồng riêng | Đơn giản hơn nhận sự kiện của Windows. Trình phát bị treo không làm đứng app | Box cập nhật chậm tối đa khoảng 0,25 giây |
| App gửi vị trí bài khi đổi, khi tua và mỗi 10 giây, box tự đếm ở giữa | Thanh tiến độ chạy đều mà không phải gửi liên tục | Phát ở tốc độ khác 1x thì box lệch tối đa khoảng 1,5 giây |
| App cắt ảnh bìa thành 116 × 116 RGB565, box chỉ giữ một ảnh trong PSRAM | Box không phải giải mã ảnh, không ghi flash mỗi lần đổi bài | Quay lại bài trước thì phải gửi lại ảnh |
| App đọc âm lượng PC 4 lần mỗi giây | Đơn giản hơn nhận sự kiện của Windows, tự theo dõi khi người dùng đổi sang loa khác | Box cập nhật chậm tối đa khoảng 0,25 giây |
| App tự khai báo các interface điều khiển nhạc và thông báo của Windows | MinGW không có header này, C++/WinRT trong Windows SDK thì không dịch được bằng MinGW | Dùng thêm hàm mới thì phải tự khai báo |
| App đọc danh sách thông báo của Windows mỗi giây, trên luồng riêng | Sự kiện báo thông báo mới của Windows cần app được đóng gói | Box cập nhật chậm tối đa khoảng 1 giây |
| Xóa tất cả trên box thì xóa luôn trong Trung tâm thông báo của Windows, trừ tin bị lọc không hiện trên box | Hai bên luôn khớp nhau, app không phải nhớ tin nào đã xóa | Không lấy lại được thông báo đã xóa |
| App lọc thông báo theo app và giờ yên lặng, box không biết có bộ lọc | Đổi lựa chọn không phải cập nhật firmware, tin bị chặn không rời khỏi PC | Mất kết nối thì box không tự theo giờ yên lặng |
| Box nhớ thời điểm của thông báo mới nhất đã đọc, không lưu flash | Kết nối lại không làm thông báo cũ thành chưa đọc, không phải thêm trường vào giao thức | Khởi động lại box thì mọi thông báo thành chưa đọc |
| Loa chỉ phát một âm, đang kêu thì bỏ qua tiếng chạm và âm báo mới | Không phải trộn âm, nhiều thông báo đến cùng lúc chỉ kêu một lần | Không có tiếng chạm trong lúc âm báo đang kêu |
| Thời tiết lấy từ Open-Meteo, app gửi tọa độ thành phố người dùng chọn | Miễn phí, không cần khóa API, tìm được thành phố bằng tiếng Việt, app không phải dò vị trí | Chỉ được dùng phi thương mại và phải ghi nguồn, bán sản phẩm thì phải mua gói trả phí |
| Hai phân vùng app 4 MB (`firmware/partitions.csv`) | Đủ chỗ cho firmware lớn dần và để sẵn chỗ cập nhật từ app | Đổi vị trí phân vùng sau này phải nạp lại qua cáp |
| App ping 1.1.1.1 mỗi giây để đo độ trễ và mất gói | Đo đúng đường ra internet, không phụ thuộc router | Gửi gói ra ngoài đều đặn, nên chỉ ping khi box đang kết nối và không tạm dừng gửi |
