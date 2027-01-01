# Giao thức Mega Box

Nội dụng: Mô tả cách app và box trao đổi dữ liệu: cấu trúc frame, cách kết nối và các message.

**Phiên bản hiện tại: 1**

## 1. Tổng quan

Giao thức là hợp đồng duy nhất giữa app và box. Hai bên trao đổi các message, mỗi message nằm trọn trong một frame nhị phân.

```text
        App (host/)                                Box (firmware/)
+---------------------------+              +---------------------------+
|  Services, UI             |              |  Core, UI                 |
+---------------------------+              +---------------------------+
|  Message: PING, TIME...   | <- - - - - > |  Message: PING, TIME...   |
+---------------------------+              +---------------------------+
|  Frame: header, CRC       | <- - - - - > |  Frame: header, CRC       |
+---------------------------+              +---------------------------+
|  COBS: tách frame         | <- - - - - > |  COBS: tách frame         |
+---------------------------+              +---------------------------+
|  Cổng COM                 | <==========> |  USB CDC                  |
+---------------------------+   cáp USB    +---------------------------+
```

| Đặc điểm | Giá trị |
|---|---|
| Kênh truyền | USB CDC hoặc WiFi |
| Định dạng | Binary, little-endian |
| Kích thước frame | 10 đến 1034 byte, chưa tính COBS |
| Tách frame | COBS, byte `00` làm ranh giới |
| Phát hiện lỗi | CRC-16 trên mỗi frame |
| Mở kết nối | Luôn là app |
| Phát hiện mất kết nối | `PING` / `PONG` mỗi giây |

## 2. Kiểu dữ liệu

| Kiểu | Kích thước | Ghi chú |
|---|---|---|
| `u8`, `u16`, `u32`  | 1, 2, 4 byte | Unsigned, little-endian |
| `i16`, `i32` | 2, 4 byte | Signed, bù 2 |
| `str` | 1 + n byte | Chuỗi UTF-8, tối đa 255 byte |

**Quy tắc:**

- Thứ tự byte: little-endian.
- Field được ghi liên tiếp, không padding, đúng thứ tự trong bảng của từng message.
- Đọc và ghi từng trường, không ghi thẳng struct C lên đường truyền vì compiler có thể chèn thêm byte.
- Byte đầu là số byte n, theo sau là n byte UTF-8, không có `\0` ở cuối.
- Bit 0 là bit thấp nhất.

**Ví dụ:**

| Giá trị | Kiểu | Byte gửi đi |
|---|---|---|
| 300 | `u16` | `2C 01` |
| -60 | `i16` | `C4 FF` |
| 3600 | `u32` | `10 0E 00 00` |
| "Đĩa" | `str` | `05 C4 90 C4 A9 61` |

## 3. Cấu trúc frame

```text
 0         1      2       3          4      6        8             8+n     10+n
+---------+------+-------+----------+------+--------+-------------+-------+
| version | type | flags | reserved | seq  | length |   payload   |  crc  |
|   1 B   | 1 B  |  1 B  |   1 B    | 2 B  |  2 B   |     n B     |  2 B  |
+---------+------+-------+----------+------+--------+-------------+-------+
|<-------------------- header --------------------->|
|<------------------------ vùng tính CRC ------------------------>|
```

| Offset | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `version` | `u8` | Phiên bản giao thức của bên gửi, hiện là 1 |
| 1 | `type` | `u8` | Loại message, xem mục 6 |
| 2 | `flags` | `u8` | Các cờ đổi cách xử lý frame, xem mục 3.1 |
| 3 | `reserved` | `u8` | Reserved, xem mục 3.2 |
| 4 | `seq` | `u16` | Số thứ tự, xem mục 3.3 |
| 6 | `length` | `u16` | Độ dài payload, 0 đến 1024 |
| 8 | `payload` | n byte | Dữ liệu theo từng loại message |
| 8 + n | `crc` | `u16` | CRC-16 tính trên mọi byte từ offset 0 đến hết payload |

Cấu trúc này **giữ nguyên ở mọi phiên bản**, nhờ vậy hai bên khác phiên bản vẫn đọc được header và nhận ra nhau.

### 3.1. Trường `flags`

| Bit | Tên | Ý nghĩa khi bằng 1 |
|---|---|---|
| 0 | `ACK_REQ` | Bên gửi yêu cầu bên nhận trả về [`ACK`](#ack-0x03) |
| 1 – 7 | Reserved | Bên gửi đặt bằng 0, bên nhận gặp bit khác 0 thì bỏ cả frame |

Cờ làm thay đổi cách xử lý frame, nên bên nhận thấy cờ mà mình không biết thì bỏ cả frame và ghi log.

### 3.2. Trường `reserved`

Bên gửi luôn đặt 0. Bên nhận bỏ qua giá trị, không coi là lỗi. Byte này dành cho thông tin phụ mà bên nhận không cần hiểu vẫn xử lý đúng.

### 3.3. Trường `seq`

- Mỗi bên có bộ đếm riêng, bắt đầu từ 0 khi mở cổng, tăng 1 sau mỗi frame tự gửi. Hết 65535 thì về 0.
- `PONG` và `ACK` không dùng bộ đếm này mà chép `seq` của frame được trả lời, nhờ đó bên gửi biết chúng trả lời cho frame nào.

### 3.4. Trường `crc`

Dùng CRC-16/CCITT-FALSE. Tính từ byte 0 tới hết payload.

| Tham số | Giá trị |
|---|---|
| Đa thức | `0x1021` |
| Giá trị đầu | `0xFFFF` |
| Đảo bit vào, ra | Không |
| XOR cuối | `0x0000` |
| Kết quả với chuỗi `123456789` | `0x29B1` |

### 3.5. Ví dụ

Các frame ví dụ trong tài liệu này là frame **trước khi mã hóa COBS**.

App yêu cầu box mở màn Media (`SHOW_SCREEN`, `seq` = 5) và bật `ACK_REQ`:

```text
01      | 22   | 01    | 00       | 05 00 | 01 00  | 03      | FA 9B
version | type | flags | reserved | seq   | length | payload | crc
```

Box trả về `ACK` với cùng `seq`:

```text
01      | 03   | 00    | 00       | 05 00 | 00 00  | 2A 12
version | type | flags | reserved | seq   | length | crc
```

## 4. Gửi và nhận frame

### 4.1. Cổng USB

| Mục | Giá trị |
|---|---|
| Nhận ra box | Cổng COM có VID `303A`, PID `4001` |
| DTR | App phải bật DTR sau khi mở cổng, box dựa vào đó để biết cổng đang mở |

> **Không mở cổng ở 1200 bps.** Mở rồi đóng cổng ở tốc độ này đưa box vào chế độ nạp firmware.

### 4.2. Mã hóa COBS

USB CDC là luồng byte liên tục, không có ranh giới bản tin nên không biết frame bắt đầu và kết thúc ở đâu. COBS mã hóa frame để bên trong không còn byte `00`, nhờ đó `00` chỉ xuất hiện ở ranh giới frame.

**Mã hóa:** cắt dữ liệu tại mỗi byte `00` và bỏ byte đó đi. Mỗi đoạn được ghi thành một byte đếm, bằng số byte của đoạn cộng 1, theo sau là các byte của đoạn.

```text
Dữ liệu gốc:   11 22 00 33
Sau COBS:      03 11 22 02 33
```

- Đoạn rỗng, ví dụ giữa hai byte `00` liền nhau, được ghi là `01`.
- Đoạn dài đủ 254 byte thì cắt dù chưa gặp `00`, byte đếm là `FF`.

**Giải mã:** đọc byte đếm, chép các byte của đoạn, rồi chèn lại `00`. Không chèn sau đoạn có byte đếm `FF` và sau đoạn cuối. Byte đếm vượt quá phần dữ liệu còn lại là dữ liệu hỏng.

COBS thêm tối đa 5 byte, nên frame lớn nhất sau mã hóa là 1039 byte.

WebSocket đã tự giữ ranh giới message nên không cần COBS, frame bên trong vẫn giống nhau.

### 4.3. Gửi

1. Tạo frame và tính CRC.
2. Mã hóa cả frame bằng COBS.
3. Gửi `00`, dữ liệu đã mã hóa, rồi `00`.

Ví dụ `PING`, `seq` 1:

```text
Frame:       01 01 00 00 01 00 00 00 38 B8
Gửi đi:   00 03 01 01 01 02 01 01 01 03 38 B8 00
```

Byte `00` ở đầu giúp frame không bị dính vào phần còn dở của frame trước, nếu frame đó bị cắt giữa chừng.

Gửi trọn một frame rồi mới tới frame khác. Nhiều task cùng gửi thì phải khóa để các frame không xen vào nhau.

### 4.4. Nhận

Một lần đọc có thể được nửa frame hoặc nhiều frame nên bên nhận gom byte vào bộ đệm cho tới khi gặp `00`:

```mermaid
flowchart LR
    A["Gom byte tới khi gặp 00"] --> B["Giải mã COBS"]
    B --> C{"Độ dài và CRC đúng?"}
    C -- "Đúng" --> D["Kiểm tra và xử lý message"]
    C -- "Sai" --> E["Bỏ, ghi log"]
    D --> A
    E --> A
```

- **Đoạn rỗng:** hai byte `00` liền nhau là bình thường, bỏ qua và không ghi log.
- **Độ dài đúng:** frame có ít nhất 10 byte và dài đúng bằng `length` + 10.
- **Đoạn quá dài:** quá 1039 byte mà chưa gặp `00` thì bỏ, và bỏ tiếp mọi byte cho tới `00` kế tiếp.
- **Mở lại cổng:** cả hai bên xóa bộ đệm nhận.

### 4.5. Kiểm tra trước khi xử lý

Frame đúng CRC được kiểm tra theo thứ tự sau, không đạt bước nào thì bỏ frame và ghi log:

1. `version` bằng phiên bản của mình. Riêng các [message nền](#53-khác-phiên-bản) thì phiên bản nào cũng nhận.
2. `flags` không có cờ lạ.
3. `type` là loại đã biết và đúng hướng.
4. `length` đúng với loại message.
5. Đã kết nối hoặc message là message nền.

Frame đạt cả năm bước và có cờ `ACK_REQ` thì trả về `ACK` ngay rồi mới xử lý message.

## 5. Kết nối

Các trạng thái được mô tả trong [architecture.md](architecture.md).

### 5.1. Thời gian

| Việc | Thời gian |
|---|---|
| App gửi `PING` | Ngay khi mở cổng, sau đó mỗi 1 giây |
| Coi là mất kết nối | 3 giây không nhận được frame hợp lệ nào |
| App mở lại cổng | 2 giây sau khi mất kết nối |
| Chờ `ACK` | 1 giây |

### 5.2. Trình tự

```mermaid
sequenceDiagram
    participant A as App
    participant B as Box

    A->>B: PING (seq 0)
    B-->>A: PONG (seq 0)
    Note over A,B: Cùng version: đã kết nối
    A->>B: GET_STATE (seq 1, ACK_REQ)
    B-->>A: ACK (seq 1)
    B->>A: INFO (seq 0)
    B->>A: SETTINGS (seq 1)
    B->>A: SCREEN (seq 2)
    B->>A: FOCUS, DOCK, WIFI_STATUS (seq 3 đến 5)
    A->>B: TIME (seq 2)
    A->>B: Các dữ liệu còn lại
    loop Mỗi giây
        A->>B: PING
        B-->>A: PONG
    end
```

| Bên | Đã kết nối khi | Mất kết nối khi |
|---|---|---|
| App | Nhận `PONG` cùng phiên bản | Quá 3 giây không có frame hợp lệ hoặc cổng bị lỗi. App đóng cổng rồi kết nối lại từ đầu |
| Box | Nhận `PING` cùng phiên bản | Quá 3 giây không có frame hợp lệ hoặc cổng bị đóng |

Mỗi lần kết nối, app gửi lại mọi dữ liệu cần hiển thị theo thứ tự: `TIME`, `WEATHER`, `SET_HOME`, `SET_POWER_KEYS`, `SET_MACRO_PAGE`, `MACRO_STATE`, `PC_INFO`, `PC_DISKS`, `MEDIA`, `AUDIO`, `NOTIFICATION_REMOVE`, `NOTIFICATION`, `UPDATE_INFO`. Sau đó mới gửi `PC_STATS` theo chu kỳ.

Khi mất kết nối, box giữ bố cục và cài đặt, ẩn số liệu PC, bài đang phát và âm lượng PC.

### 5.3. Khác phiên bản

Box vẫn trả lời `PING` bằng `PONG` mang phiên bản của mình nhưng giữ trạng thái chưa kết nối. App đọc `version` trong `PONG` rồi xử lý:

| Trường hợp | App làm gì |
|---|---|
| Box có phiên bản thấp hơn | Đề nghị cập nhật firmware theo [mục 8.4](#84-cập-nhật-firmware) |
| App có phiên bản thấp hơn | Đóng cổng, báo cần cập nhật app. Chỉ thử lại khi box được cắm lại hoặc người dùng yêu cầu |

Để cập nhật được trong tình huống này, một số message là **message nền**: dùng được khi khác phiên bản, và giữ nguyên mã, payload, cách dùng ở mọi phiên bản.

- `PING`, `PONG`, `ACK`, `REBOOT`
- `PAIR_START`, `PAIR_DATA`, `PAIR_RESULT`, `AUTH_START`, `AUTH_REPLY`, `AUTH_PROOF`
- `TRANSFER_BEGIN`, `TRANSFER_DATA`, `TRANSFER_STATUS`, `TRANSFER_CANCEL`, nhưng khi khác phiên bản thì chỉ nhận `kind` 3 (firmware)

## 6. Danh sách message

### 6.1. Dải mã

| Dải | Nhóm | Hướng |
|---|---|---|
| `0x00` | Không dùng | - |
| `0x01` – `0x0F` | Link | Hai chiều |
| `0x10` – `0x1F` | Device | Box → App |
| `0x20` – `0x3F` | Control | App → Box |
| `0x40` – `0x6F` | Display | App → Box |
| `0x70` – `0x8F` | Event | Box → App |
| `0x90` – `0x9F` | Transfer | Hai chiều |
| `0xA0` – `0xFF` | Reserved | - |

### 6.2. Bảng tra nhanh

| Mã | Tên | Hướng | Payload | Bên nhận gửi lại |
|---|---|---|---|---|
| `0x01` | [`PING`](#ping-0x01-pong-0x02) | App → Box | 0 | `PONG` |
| `0x02` | [`PONG`](#ping-0x01-pong-0x02) | Box → App | 0 | - |
| `0x03` | [`ACK`](#ack-0x03) | Hai chiều | 0 | - |
| `0x04` | [`PAIR_START`](#pair_start-0x04) | App → Box | 17 + n | `PAIR_DATA` hoặc `PAIR_RESULT` |
| `0x05` | [`PAIR_DATA`](#pair_data-0x05) | Hai chiều | 1 + n | `PAIR_DATA` hoặc `PAIR_RESULT` |
| `0x06` | [`PAIR_RESULT`](#pair_result-0x06) | Box → App | 2 + n | - |
| `0x07` | [`AUTH_START`](#auth_start-0x07) | App → Box | 32 | `AUTH_REPLY` |
| `0x08` | [`AUTH_REPLY`](#auth_reply-0x08) | Box → App | 48 | `AUTH_PROOF` |
| `0x09` | [`AUTH_PROOF`](#auth_proof-0x09) | App → Box | 32 | - |
| `0x10` | [`INFO`](#info-0x10) | Box → App | 6 + n | - |
| `0x11` | [`SETTINGS`](#settings-0x11) | Box → App | 7 | - |
| `0x12` | [`SCREEN`](#screen-0x12) | Box → App | 1 | - |
| `0x13` | [`FOCUS`](#focus-0x13) | Box → App | 8 | - |
| `0x14` | [`DOCK`](#dock-0x14) | Box → App | 3 + n | - |
| `0x15` | [`WIFI_LIST`](#wifi_list-0x15) | Box → App | 1 + n | - |
| `0x16` | [`WIFI_STATUS`](#wifi_status-0x16) | Box → App | 5 + n | - |
| `0x17` | [`SCREEN_IMAGE`](#screen_image-0x17) | Box → App | 3 + n | - |
| `0x20` | [`GET_STATE`](#get_state-0x20) | App → Box | 0 | `ACK`, `INFO`, `SETTINGS`, `SCREEN`, `FOCUS`, `DOCK`, `WIFI_STATUS` |
| `0x21` | [`SET_SETTINGS`](#set_settings-0x21) | App → Box | 7 | `ACK`, `SETTINGS` |
| `0x22` | [`SHOW_SCREEN`](#show_screen-0x22) | App → Box | 1 | `ACK`, `SCREEN` |
| `0x23` | [`REBOOT`](#reboot-0x23) | App → Box | 0 | `ACK` |
| `0x24` | [`FACTORY_RESET`](#factory_reset-0x24) | App → Box | 0 | `ACK` |
| `0x25` | [`SET_HOME`](#set_home-0x25) | App → Box | 3 | `ACK` |
| `0x26` | [`SET_DOCK`](#set_dock-0x26) | App → Box | 3 + n | `ACK`, `DOCK` |
| `0x27` | [`SET_POWER_KEYS`](#set_power_keys-0x27) | App → Box | 2 | `ACK` |
| `0x28` | [`SET_MACRO_PAGE`](#set_macro_page-0x28) | App → Box | 6 + n | `ACK` |
| `0x29` | [`WIFI_SCAN`](#wifi_scan-0x29) | App → Box | 0 | `ACK`, `WIFI_LIST` |
| `0x2A` | [`WIFI_CONNECT`](#wifi_connect-0x2a) | App → Box | 2 + n | `ACK`, `WIFI_STATUS` |
| `0x2B` | [`WIFI_FORGET`](#wifi_forget-0x2b) | App → Box | 0 | `ACK`, `WIFI_STATUS` |
| `0x2C` | [`SET_PREVIEW`](#set_preview-0x2c) | App → Box | 1 | `ACK`, `SCREEN_IMAGE` |
| `0x40` | [`TIME`](#time-0x40) | App → Box | 6 | - |
| `0x41` | [`WEATHER`](#weather-0x41) | App → Box | 9 + n | - |
| `0x42` | [`PC_INFO`](#pc_info-0x42) | App → Box | 23 + n | - |
| `0x43` | [`PC_STATS`](#pc_stats-0x43) | App → Box | 29 | - |
| `0x44` | [`PC_DISKS`](#pc_disks-0x44) | App → Box | 1 + n | - |
| `0x45` | [`MEDIA`](#media-0x45) | App → Box | 18 + n | - |
| `0x46` | [`AUDIO`](#audio-0x46) | App → Box | 2 + n | - |
| `0x47` | [`NOTIFICATION`](#notification-0x47) | App → Box | 16 + n | - |
| `0x48` | [`NOTIFICATION_REMOVE`](#notification_remove-0x48) | App → Box | 4 | - |
| `0x49` | [`MACRO_STATE`](#macro_state-0x49) | App → Box | 1 + n | - |
| `0x4A` | [`MACRO_RESULT`](#macro_result-0x4a) | App → Box | 3 | - |
| `0x4B` | [`UPDATE_INFO`](#update_info-0x4b) | App → Box | 2 + n | - |
| `0x70` | [`MACRO_PRESS`](#macro_press-0x70) | Box → App | 2 | `ACK`, `MACRO_RESULT` |
| `0x71` | [`MEDIA_COMMAND`](#media_command-0x71) | Box → App | 5 | `ACK`, `MEDIA` |
| `0x72` | [`SET_VOLUME`](#set_volume-0x72) | Box → App | 3 | `ACK`, `AUDIO` |
| `0x73` | [`SET_MIC`](#set_mic-0x73) | Box → App | 1 | `ACK`, `AUDIO` |
| `0x74` | [`CLEAR_NOTIFICATION`](#clear_notification-0x74) | Box → App | 4 | `ACK`, `NOTIFICATION_REMOVE` |
| `0x75` | [`POWER_COMMAND`](#power_command-0x75) | Box → App | 1 | `ACK` |
| `0x76` | [`CHECK_UPDATE`](#check_update-0x76) | Box → App | 0 | `ACK`, `UPDATE_INFO` |
| `0x90` | [`TRANSFER_BEGIN`](#transfer_begin-0x90) | App → Box | 9 | `TRANSFER_STATUS` |
| `0x91` | [`TRANSFER_DATA`](#transfer_data-0x91) | App → Box | 4 + n | `TRANSFER_STATUS` |
| `0x92` | [`TRANSFER_STATUS`](#transfer_status-0x92) | Box → App | 10 | - |
| `0x93` | [`TRANSFER_CANCEL`](#transfer_cancel-0x93) | App → Box | 4 | `TRANSFER_STATUS` |
| `0x94` | [`OBJECT_REQUEST`](#object_request-0x94) | Box → App | 5 | `TRANSFER_BEGIN` |

Payload tính bằng byte, n là phần có độ dài thay đổi. Cột cuối chỉ ghi `ACK` khi message được gửi kèm `ACK_REQ`.

## 7. Chi tiết message

Vị trí trong các bảng dưới tính từ đầu payload. Trường nằm sau một trường có độ dài thay đổi thì ghi `-` và bắt đầu ngay sau trường đứng trước.

Các mục có nhiều phần tử như `keys` hay `channels`, gồm các phần tử nằm liền nhau, mỗi phần tử có đủ các trường theo thứ tự trong bảng.

### 7.1. Link

#### `PING` (0x01), `PONG` (0x02)

Bắt tay khi mới kết nối và giữ kết nối sau đó. Không có payload vì phiên bản và `seq` đã có trong header. App dùng `seq` để ghép cặp và tính thời gian phản hồi.

```
PING, seq 1:  01 01 00 00 01 00 00 00 38 B8
PONG, seq 1:  01 02 00 00 01 00 00 00 BA 60
```

#### `ACK` (0x03)

Báo đã nhận một frame có cờ `ACK_REQ`. Không có payload, `seq` chép từ frame đó.

`ACK` chỉ cho biết frame đã đến nơi và hợp lệ, không cho biết kết quả xử lý. Kết quả nằm ở message trạng thái gửi sau đó như `SETTINGS` hay `MEDIA`.

```
ACK, seq 5:   01 03 00 00 05 00 00 00 2A 12
```

#### `PAIR_START` (0x04)

Bắt đầu ghép nối, xem [mục 9.2](#92-ghép-nối). Chỉ dùng trên WiFi.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `pc_id` | 16 byte | Mã ngẫu nhiên app tạo một lần khi cài đặt, giữ nguyên về sau |
| 16 | `pc_name` | `str` | Tên PC để box hiển thị, tối đa 64 byte |

#### `PAIR_DATA` (0x05)

Một bước trao đổi khóa khi ghép nối.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `step` | `u8` | 1: EC-JPAKE vòng một. 2: EC-JPAKE vòng hai. 3: mã xác nhận, 32 byte |
| 1 | `data` | n byte | Dữ liệu của bước, tới hết payload |

#### `PAIR_RESULT` (0x06)

Kết quả ghép nối.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `result` | `u8` | Xem bảng dưới |
| 1 | `box_name` | `str` | Tên box, tối đa 32 byte. Rỗng nếu ghép không thành công |

| `result` | Ý nghĩa |
|---|---|
| 0 | Thành công |
| 1 | Box không ở màn Ghép PC mới |
| 2 | Sai mã, còn được thử lại |
| 3 | Mã hết hạn hoặc sai quá 3 lần, box đã đổi mã mới |
| 4 | Người dùng hủy trên box |

Ví dụ ghép thành công với box `MB-01`, `seq` 2:

```text
01 06 00 00 02 00 07 00 00 05 4D 42 2D 30 31 D7 ED
```

#### `AUTH_START` (0x07)

Mở phiên WiFi với PC đã ghép, xem [mục 9.3](#93-xác-thực-và-mã-hóa).

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `pc_id` | 16 byte | Như trong `PAIR_START` |
| 16 | `nonce` | 16 byte | Số ngẫu nhiên, mới ở mỗi lần kết nối |

#### `AUTH_REPLY` (0x08)

Box chứng minh mình có khóa.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `nonce` | 16 byte | Số ngẫu nhiên của box, mới ở mỗi lần kết nối |
| 16 | `proof` | 32 byte | HMAC của box |

#### `AUTH_PROOF` (0x09)

App chứng minh mình có khóa. Từ sau message này, mọi dữ liệu đều được mã hóa.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `proof` | 32 byte | HMAC của app |

### 7.2. Device

#### `INFO` (0x10)

Thông tin box. Gửi khi nhận `GET_STATE` và khi phần trăm pin đổi.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `battery` | `u8` | Phần trăm pin, 0 đến 100. 255: chưa đọc được |
| 1 | `uptime_s` | `u32` | Thời gian từ lúc box khởi động, giây. App tự đếm tiếp giữa hai lần nhận |
| 5 | `firmware` | `str` | Phiên bản firmware |

Ví dụ pin 80%, đã chạy 3600 giây, firmware `1.0.2`, `seq` 3:

```text
01 10 00 00 03 00 0B 00 50 10 0E 00 00 05 31 2E 30 2E 32 A5 C8
```

#### `SETTINGS` (0x11)

Cài đặt hiện tại của box. Gửi khi nhận `GET_STATE`, khi nhận `SET_SETTINGS` và khi người dùng đổi cài đặt trên box.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `brightness` | `u8` | Độ sáng màn hình, 0 đến 100 |
| 1 | `speaker_volume` | `u8` | Âm lượng loa, 0 đến 100 |
| 2 | `dim_after_s` | `u16` | Thời gian không chạm trước khi giảm sáng: 15, 30, 60 hoặc 300 giây |
| 4 | `switches` | `u8` | Các công tắc, xem bảng dưới |
| 5 | `notification_sound` | `u8` | Âm báo khi có thông báo, xem bảng mã âm |
| 6 | `focus_sound` | `u8` | Âm báo khi hết phiên Pomodoro, xem bảng mã âm |

| Bit của `switches` | Tên | Ý nghĩa khi bằng 1 |
|---|---|---|
| 0 | `AUTO_DIM` | Tự giảm sáng |
| 1 | `STARTUP_SOUND` | Phát âm thanh khởi động |
| 2 | `TOUCH_SOUND` | Phát tiếng khi chạm |
| 3 | `MUTED` | Tắt mọi âm thanh của box |
| 4 | `SILENT` | Không phát âm báo khi có thông báo |
| 5 – 7 | Reserved | Gửi 0, bỏ qua khi nhận |

| Mã âm | Âm |
|---|---|
| 0 | Không phát |
| 1 | Ting |
| 2 | Tap tap |

Ví dụ độ sáng 70, âm lượng 40, giảm sáng sau 30 giây, bật ba công tắc đầu, âm báo 1 và 2, `seq` 6:

```text
01 11 00 00 06 00 07 00 46 28 1E 00 07 01 02 64 04
```

#### `SCREEN` (0x12)

Màn đang mở. Gửi khi nhận `GET_STATE`, `SHOW_SCREEN` và mỗi khi người dùng đổi màn trên box.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `screen` | `u8` | Mã màn |

| Mã | Màn | Mã | Màn |
|---|---|---|---|
| 0 | Trang chính | 8 | Âm thanh |
| 1 | Theo dõi PC | 9 | Nguồn |
| 2 | Macro | 10 | Cài đặt: Hiển thị |
| 3 | Media | 11 | Cài đặt: Âm thanh |
| 4 | Tập trung | 12 | Cài đặt: Dock |
| 5 | Tất cả chế độ | 13 | Cài đặt: Kết nối |
| 6 | Cài đặt | 14 | Cài đặt: Thiết bị |
| 7 | Thông báo | | |

Mã màn thuộc về giao thức: màn mới dùng mã tiếp theo, không đánh số lại. `screen_id_t` của firmware có thể đổi thứ tự, nên phải chuyển đổi qua bảng này, không gửi thẳng giá trị enum.

Màn Chờ PC không có mã vì box tự rời màn này khi kết nối. Lúc đang hiện màn này, box báo mã 0.

#### `FOCUS` (0x13)

Trạng thái phiên Pomodoro. Box tự đếm giờ nên vẫn chạy khi mất PC. Gửi khi nhận `GET_STATE` và khi phiên bắt đầu, tạm dừng, chạy tiếp, chuyển pha, kết thúc hoặc đổi Không làm phiền.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `phase` | `u8` | 0: không chạy. 1: tập trung. 2: nghỉ |
| 1 | `switches` | `u8` | Bit 0 `PAUSED`: đang tạm dừng. Bit 1 `DND`: người dùng bật Không làm phiền. Bit 2 – 7: reserved |
| 2 | `remaining_s` | `u16` | Thời gian còn lại của pha, giây |
| 4 | `total_s` | `u16` | Độ dài của pha, giây |
| 6 | `session` | `u8` | Phiên hiện tại, bắt đầu từ 1 |
| 7 | `session_count` | `u8` | Tổng số phiên |

App tắt thông báo Windows khi `phase` bằng 1 và `DND` bật, các trường hợp khác thì trả lại như cũ. Mất kết nối cũng trả lại như cũ.

Ví dụ phiên 2 trên 4, còn 18:42 của 25:00, bật Không làm phiền, `seq` 7:

```text
01 13 00 00 07 00 08 00 01 02 62 04 DC 05 02 04 C8 7D
```

#### `DOCK` (0x14)

Các chế độ đang bật và đang ghim. Gửi khi nhận `GET_STATE`, `SET_DOCK` và khi người dùng đổi trên box.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `enabled` | `u16` | Mỗi bit là một màn theo mã màn: bit 1 là Theo dõi PC. Bằng 1 là đang bật. Bit 0 (Trang chính) luôn bằng 1 |
| 2 | `pin_count` | `u8` | Số màn được ghim n, 0 đến 5 |
| 3 | `pins` | n × `u8` | Mã các màn được ghim, theo thứ tự trên dock |

Chỉ các màn có mã 0 đến 4 và 7 đến 9 bật hoặc ghim được. Màn được ghim phải đang bật và không lặp lại. Bit của các màn khác luôn bằng 0.

Ví dụ bật cả 8 chế độ, ghim Trang chính, Theo dõi PC, Macro, Media, Âm thanh, `seq` 4:

```text
01 14 00 00 04 00 08 00 9F 03 05 00 01 02 03 08 72 1E
```

#### `WIFI_LIST` (0x15)

Các mạng WiFi box tìm thấy, sóng mạnh xếp trước. Trả lời `WIFI_SCAN`.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `count` | `u8` | Số mạng, 0 đến 16 |
| 1 | `networks` | `count` phần tử | Mỗi phần tử gồm ba trường dưới |

| Trường của `networks` | Kiểu | Nội dung |
|---|---|---|
| `signal` | `u8` | Độ mạnh của sóng, 0 đến 100 |
| `secured` | `u8` | 1: cần mật khẩu |
| `ssid` | `str` | Tên mạng, tối đa 32 byte |

ESP32-S3 chỉ dùng được WiFi 2,4 GHz, nên mạng 5 GHz không có trong danh sách.

Ví dụ một mạng `HomeNet`, sóng 80, có mật khẩu, `seq` 9:

```text
01 15 00 00 09 00 0B 00 01 50 01 07 48 6F 6D 65 4E 65 74 A4 05
```

#### `WIFI_STATUS` (0x16)

Trạng thái WiFi của box. Gửi khi nhận `GET_STATE`, `WIFI_CONNECT`, `WIFI_FORGET` và khi trạng thái đổi. Sóng thay đổi thì gửi nhiều nhất 10 giây một lần.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `state` | `u8` | 0: tắt. 1: đang kết nối. 2: đã kết nối. 3: lỗi |
| 1 | `error` | `u8` | 0: không lỗi. 1: sai mật khẩu. 2: không thấy mạng. 3: lỗi khác |
| 2 | `signal` | `u8` | Độ mạnh của sóng, 0 đến 100. Bằng 0 nếu chưa kết nối |
| 3 | `ssid` | `str` | Tên mạng, rỗng nếu chưa đặt |
| - | `ip` | `str` | Địa chỉ IPv4 dạng chữ, rỗng nếu chưa có |

Ví dụ đã kết nối `HomeNet`, `seq` 5:

```text
01 16 00 00 05 00 18 00 02 00 50 07 48 6F 6D 65 4E 65 74 0C 31 39 32 2E 31 36 38 2E 31 2E 32 30 04 7B
```

#### `SCREEN_IMAGE` (0x17)

Một phần hình đang hiện trên màn hình, để app xem trước. Chỉ gửi sau khi app bật bằng [`SET_PREVIEW`](#set_preview-0x2c). Lần đầu gửi cả hình, sau đó chỉ gửi các dòng đã đổi.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `first_row` | `u16` | Dòng đầu tiên trong message, 0 đến 239 |
| 2 | `is_last` | `u8` | 1: phần cuối của lần cập nhật này, app hiện hình mới. 0: còn phần tiếp theo |
| 3 | `data` | n byte | Các dòng liền nhau, mỗi dòng đủ 320 điểm ảnh, từ trái sang phải |

`data` gồm nhiều đoạn, byte đầu của đoạn cho biết cách đọc. Điểm ảnh là `u16` dạng RGB565.

| Byte đầu `c` | Đoạn gồm |
|---|---|
| 0 – 127 | `c` + 1 điểm ảnh ghi nguyên, dài 2 × (`c` + 1) byte |
| 128 – 255 | Một điểm ảnh, 2 byte, lặp lại `c` - 126 lần |

Không đoạn nào kéo qua hai dòng. Message có số điểm ảnh không chia hết cho 320 hoặc vượt quá dòng cuối thì bỏ cả message. Mất một message thì các dòng đó giữ hình cũ cho tới khi đổi hoặc app bật lại xem trước.

Ví dụ dòng 5 gồm 318 điểm trắng rồi một điểm đen, một điểm cam, `is_last` = 1, `seq` 8:

```text
01 17 00 00 08 00 0E 00 05 00 01 FF FF FF BD FF FF 01 00 00 08 C2 F2 4E
```

### 7.3. Control

#### `GET_STATE` (0x20)

Hỏi toàn bộ trạng thái box. Không có payload. Box gửi lần lượt `INFO`, `SETTINGS`, `SCREEN`, `FOCUS`, `DOCK`, `WIFI_STATUS`.

#### `SET_SETTINGS` (0x21)

Đổi cài đặt. Payload giống [`SETTINGS`](#settings-0x11) và luôn đủ mọi trường: app lấy `SETTINGS` nhận gần nhất rồi sửa mục cần đổi.

- Box áp dụng, lưu lại rồi gửi `SETTINGS`. App hiển thị theo bản này.
- Có giá trị ngoài khoảng cho phép thì box không đổi gì và gửi `SETTINGS` với cài đặt hiện tại.
- Với thanh trượt, app chỉ gửi khi người dùng thả tay, vì mỗi lần đổi box phải ghi flash.

```text
01 21 01 00 06 00 07 00 46 28 1E 00 07 01 02 3F 1A
```

#### `SHOW_SCREEN` (0x22)

Mở một màn trên box. Payload giống [`SCREEN`](#screen-0x12). Xử lý xong, box gửi `SCREEN` với màn đang mở. Mã màn không có thì box giữ nguyên màn hiện tại.

#### `REBOOT` (0x23)

Khởi động lại box. Không có payload. Box gửi xong `ACK` rồi mới khởi động lại, app thấy mất kết nối thì tự kết nối lại.

#### `FACTORY_RESET` (0x24)

Xóa mọi cài đặt đã lưu, gồm cả bố cục nút, icon, mạng WiFi và khóa ghép nối, rồi khởi động lại như `REBOOT`. Không có payload. App phải hỏi lại người dùng trước khi gửi.

#### `SET_HOME` (0x25)

Bố cục Trang chính. Gửi sau khi kết nối và khi người dùng đổi trong app.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `left_card` | `u8` | Thẻ bên trái. 0: Nhạc. 1: Thông báo. 2: Theo dõi PC. 3: Pomodoro |
| 1 | `right_card` | `u8` | Thẻ bên phải, cùng bảng mã và khác thẻ bên trái |
| 2 | `clock_24h` | `u8` | 1: kiểu 24 giờ. 0: kiểu 12 giờ |

Box lưu lại để dùng khi không có PC. Chỉ ghi flash khi có giá trị đổi.

Ví dụ Nhạc bên trái, Thông báo bên phải, kiểu 24 giờ, `seq` 10:

```text
01 25 01 00 0A 00 03 00 00 01 01 94 22
```

#### `SET_DOCK` (0x26)

Đổi các chế độ được bật và ghim. Payload giống [`DOCK`](#dock-0x14). Box lưu lại rồi gửi `DOCK`. Không hợp lệ thì box không đổi gì và gửi `DOCK` hiện tại.

Box giữ bản chính: sau khi kết nối, app lấy `DOCK` từ box chứ không gửi đè lên.

#### `SET_POWER_KEYS` (0x27)

Cách bấm các phím ở màn Nguồn. Gửi sau khi kết nối và khi người dùng đổi trong app.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `hold_s` | `u8` | Thời gian phải giữ phím: 1, 2 hoặc 3 giây |
| 1 | `hold_keys` | `u8` | Phím phải nhấn giữ. Bit 0: khóa. Bit 1: ngủ. Bit 2: khởi động lại. Bit 3: tắt máy. Bit 4 – 7: reserved |

Bit 2 và 3 luôn bằng 1, vì hai lệnh này có thể làm mất việc chưa lưu.

Ví dụ giữ 2 giây cho khởi động lại và tắt máy, `seq` 11:

```text
01 27 01 00 0B 00 02 00 02 0C DC 56
```

#### `SET_MACRO_PAGE` (0x28)

Một trang nút macro. App gửi lần lượt đủ mọi trang của một hồ sơ:

- Sau khi kết nối và khi sửa nút: hồ sơ Mặc định, rồi tới hồ sơ đang dùng nếu là hồ sơ khác.
- Khi đổi hồ sơ: chỉ hồ sơ mới.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `layout_id` | `u16` | Số của bộ nút, app tăng 1 mỗi lần gửi bộ mới |
| 2 | `page` | `u8` | Trang này, bắt đầu từ 0 |
| 3 | `page_count` | `u8` | Tổng số trang, 1 đến 8 |
| 4 | `save` | `u8` | 1: box lưu bộ nút này vào flash |
| 5 | `key_count` | `u8` | Số nút trong trang, 0 đến 6 |
| 6 | `keys` | `key_count` phần tử | Mỗi phần tử gồm bốn trường dưới |

| Trường của `keys` | Kiểu | Nội dung |
|---|---|---|
| `slot` | `u8` | Ô trên lưới 3 × 2, 0 đến 5, từ trái sang phải rồi xuống dòng. Ô không có nút thì bỏ qua |
| `key_id` | `u16` | Mã nút do app đặt, dùng trong `MACRO_PRESS` |
| `icon_id` | `u32` | 0: không có icon. 1 đến 255: icon có sẵn trên box, xem bảng dưới. Từ 256: mã icon gửi từ app, xem [mục 8](#8-truyền-dữ-liệu-lớn) |
| `name` | `str` | Tên trên nút, tối đa 12 ký tự (48 byte) |

| `icon_id` | Icon có sẵn | `icon_id` | Icon có sẵn |
|---|---|---|---|
| 1 | Mở app | 5 | Chụp màn hình |
| 2 | Phím tắt | 6 | Khóa |
| 3 | Gõ chữ | 7 | Ghi hình |
| 4 | Chạy lệnh | 8 | Ngủ |

- Box không có icon ứng với `icon_id` thì chỉ hiện tên nút.
- Box chỉ đổi lưới khi đã nhận đủ `page_count` trang có cùng `layout_id`. Trước đó vẫn hiện bộ cũ.
- Box thiếu icon nào có `icon_id` từ 256 thì gửi [`OBJECT_REQUEST`](#object_request-0x94) cho icon đó. Trong lúc chờ, nút chỉ hiện tên.
- Box giữ các icon đã nhận để lần sau không phải xin lại. Khi hết chỗ, box xóa bớt icon mà cả bộ nút đang hiện lẫn bộ nút đã lưu đều không dùng.
- `key_id` không trùng nhau giữa các hồ sơ. Nút được chạm ngay trước khi đổi hồ sơ vẫn chạy đúng hành động.
- App chỉ đặt `save` cho hồ sơ mặc định. Hồ sơ tự đổi theo app đang mở thì không lưu, để tránh ghi flash liên tục.
- Hành động của nút (mở app, phím tắt, chữ, lệnh) chỉ nằm trong app, không gửi sang box.

Ví dụ bộ nút 1 có một trang, một nút `Build` ở ô đầu, `seq` 12:

```text
01 28 01 00 0C 00 13 00 01 00 00 01 01 01 00 03 00 4D 3C 2B 1A 05 42 75 69 6C 64 E5 52
```

#### `WIFI_SCAN` (0x29)

Tìm mạng WiFi. Không có payload. Việc tìm mất vài giây, app chờ `WIFI_LIST` tối đa 10 giây.

#### `WIFI_CONNECT` (0x2A)

Bật WiFi, kết nối và lưu mạng này.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `ssid` | `str` | Tên mạng, 1 đến 32 byte |
| - | `password` | `str` | Mật khẩu, 8 đến 63 byte. Rỗng nếu mạng không có mật khẩu |

Hai bên không được ghi `password` vào log. Đổi mạng khi đang dùng WiFi thì kết nối hiện tại sẽ mất, app kết nối lại sau.

Ví dụ mạng `HomeNet`, mật khẩu `12345678`, `seq` 13:

```text
01 2A 01 00 0D 00 11 00 07 48 6F 6D 65 4E 65 74 08 31 32 33 34 35 36 37 38 D2 F9
```

#### `WIFI_FORGET` (0x2B)

Xóa mạng đã lưu và tắt WiFi. Không có payload.

#### `SET_PREVIEW` (0x2C)

Bật hoặc tắt gửi hình màn hình. App gửi mỗi khi kết nối, và khi bắt đầu hoặc ngừng hiện bản xem trước.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `enabled` | `u8` | 1: bật, box gửi lại cả hình. 0: tắt |

Mất kết nối thì box tự tắt. Box nghỉ ít nhất 100 ms giữa hai lần gửi để không chiếm hết đường truyền.

Ví dụ bật xem trước với `ACK_REQ`, `seq` 3:

```text
01 2C 01 00 03 00 01 00 01 2C E8
```

### 7.4. Display

#### `TIME` (0x40)

Giờ của PC. Gửi ngay sau khi kết nối, mỗi 10 phút, và khi giờ hoặc múi giờ trên PC đổi. Giữa hai lần nhận box tự chạy đồng hồ.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `utc_s` | `u32` | Số giây từ 00:00:00 ngày 1/1/1970, giờ UTC |
| 4 | `offset_min` | `i16` | Độ lệch của giờ địa phương so với UTC, phút. Việt Nam là 420 |

Ví dụ 07:00 ngày 31/12/2026 giờ Việt Nam, `seq` 2:

```text
01 40 00 00 02 00 06 00 00 9B 35 6B A4 01 42 26
```

#### `WEATHER` (0x41)

Thời tiết hiện tại. Gửi sau khi kết nối, mỗi lần app lấy được dữ liệu và khi người dùng đổi đơn vị.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `state` | `u8` | 0: nắng. 1: nhiều mây. 2: mưa. 3: dông. 4: đêm quang mây. 255: chưa có dữ liệu |
| 1 | `unit` | `u8` | Đơn vị của ba trường dưới. 0: °C. 1: °F |
| 2 | `temp` | `i16` | Nhiệt độ hiện tại |
| 4 | `high` | `i16` | Nhiệt độ cao nhất trong ngày |
| 6 | `low` | `i16` | Nhiệt độ thấp nhất trong ngày |
| 8 | `city` | `str` | Tên thành phố, tối đa 48 byte |

- App chọn `state`, kể cả việc đổi từ nắng sang đêm sau khi mặt trời lặn.
- App lấy dữ liệu mỗi 15 phút. Box giữ bản gần nhất kể cả khi mất kết nối, quá 1 giờ không nhận được bản mới thì coi như chưa có dữ liệu.

Ví dụ Hồ Chí Minh nắng, 31 °C, cao 34, thấp 26, `seq` 14:

```text
01 41 00 00 0E 00 17 00 00 00 1F 00 22 00 1A 00 0E 48 E1 BB 93 20 43 68 C3 AD 20 4D 69 6E 68 01 A2
```

#### `PC_INFO` (0x42)

Phần ít thay đổi của số liệu PC. Gửi sau khi kết nối và khi có trường đổi.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `metrics` | `u8` | Thông số được bật. Bit 0: CPU. Bit 1: GPU. Bit 2: bộ nhớ. Bit 3: mạng. Bit 4 – 7: reserved |
| 1 | `interval_s` | `u8` | Chu kỳ gửi `PC_STATS`: 1, 2 hoặc 5 giây |
| 2 | `uptime_s` | `u32` | Thời gian PC đã chạy, giây. Box tự đếm tiếp |
| 6 | `cpu_cores` | `u8` | Số nhân CPU |
| 7 | `ram_total_mb` | `u32` | Dung lượng RAM, MB |
| 11 | `vram_total_mb` | `u32` | Dung lượng VRAM, MB. 0: không có |
| 15 | `net_link_mbps` | `u32` | Tốc độ của card mạng, Mbps. 0: chưa biết |
| 19 | `pc_name` | `str` | Tên PC |
| - | `cpu_name` | `str` | Tên CPU |
| - | `gpu_name` | `str` | Tên GPU, rỗng nếu không có |
| - | `net_name` | `str` | Tên card mạng |

Mỗi chuỗi tối đa 64 byte. Thông số bị tắt thì box ẩn ô và trang tương ứng.

Ví dụ PC có 16 nhân, RAM 64 GB, VRAM 16 GB, mạng 1 Gbps, đã chạy 3 giờ 12 phút, `seq` 15:

```text
01 42 00 00 0F 00 38 00 0F 01 00 2D 00 00 10 00 00 01 00 00 40 00 00 E8 03 00 00 0A 44 45 53 4B 54 4F 50 2D 4D 42 07 52 79 7A 65 6E 20 39 08 52 54 58 20 34 30 38 30 08 45 74 68 65 72 6E 65 74 EA DA
```

#### `PC_STATS` (0x43)

Số liệu PC tại một thời điểm. Gửi theo chu kỳ `interval_s`.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `cpu_load` | `u8` | Tải CPU, 0 đến 100 |
| 1 | `cpu_temp` | `i16` | Nhiệt độ CPU, °C |
| 3 | `cpu_mhz` | `u16` | Xung nhịp CPU, MHz |
| 5 | `gpu_load` | `u8` | Tải GPU, 0 đến 100 |
| 6 | `gpu_temp` | `i16` | Nhiệt độ GPU, °C |
| 8 | `gpu_power_w` | `u16` | Công suất GPU, W |
| 10 | `ram_used_mb` | `u32` | RAM đang dùng, MB |
| 14 | `vram_used_mb` | `u32` | VRAM đang dùng, MB |
| 18 | `net_down` | `u32` | Tốc độ tải xuống, byte mỗi giây |
| 22 | `net_up` | `u32` | Tốc độ tải lên, byte mỗi giây |
| 26 | `ping_ms` | `u16` | Độ trễ mạng, ms |
| 28 | `loss` | `u8` | Tỉ lệ mất gói, 0 đến 100 |

- **Không đọc được:** dùng giá trị lớn nhất của kiểu, tức 255, 65535 hoặc 4294967295. Riêng `i16` dùng -32768. Box hiện `--`.
- **Biểu đồ:** box tự lưu 60 mẫu gần nhất, tự tính trung bình và cao nhất.
- **Tạm dừng gửi:** app chỉ cần ngừng gửi message này. Quá 3 chu kỳ không nhận được thì box hiện `--`.

Ví dụ CPU 41%, 56 °C, 4,6 GHz; GPU 37%, 61 °C, 138 W, `seq` 16:

```text
01 43 00 00 10 00 1D 00 29 38 00 F8 11 25 3D 00 8A 00 66 58 00 00 33 17 00 00 33 33 5B 00 00 D4 03 00 0A 00 00 99 D5
```

#### `PC_DISKS` (0x44)

Các ổ đĩa được chọn trong app. Gửi sau khi kết nối, mỗi 60 giây và khi đổi lựa chọn.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `count` | `u8` | Số ổ đĩa, 0 đến 3 |
| 1 | `disks` | `count` phần tử | Mỗi phần tử gồm ba trường dưới |

| Trường của `disks` | Kiểu | Nội dung |
|---|---|---|
| `used_mb` | `u32` | Dung lượng đã dùng, MB |
| `total_mb` | `u32` | Tổng dung lượng, MB |
| `name` | `str` | Tên ổ, ví dụ `C`, tối đa 16 byte |

Ví dụ ổ `C` dùng 500000 trên 1000000 MB, `seq` 17:

```text
01 44 00 00 11 00 0B 00 01 20 A1 07 00 40 42 0F 00 01 43 7D 37
```

#### `MEDIA` (0x45)

Bài đang phát. Gửi sau khi kết nối, khi có trường đổi, khi tua và mỗi 10 giây trong lúc phát.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `state` | `u8` | 0: không có bài. 1: đang phát. 2: tạm dừng |
| 1 | `switches` | `u8` | Xem bảng dưới |
| 2 | `repeat` | `u8` | 0: không lặp. 1: lặp danh sách. 2: lặp một bài |
| 3 | `position_s` | `u32` | Vị trí đang phát, giây. Khi đang phát box tự đếm tiếp |
| 7 | `duration_s` | `u32` | Độ dài bài, giây. 0: không biết |
| 11 | `cover_id` | `u32` | Mã ảnh bìa, xem [mục 8](#8-truyền-dữ-liệu-lớn). 0: không có |
| 15 | `title` | `str` | Tên bài, tối đa 96 byte. Rỗng: không biết |
| - | `artist` | `str` | Nghệ sĩ, tối đa 96 byte. Rỗng: không biết |
| - | `album` | `str` | Album, tối đa 96 byte. Rỗng: không biết |

| Bit của `switches` | Tên | Ý nghĩa khi bằng 1 |
|---|---|---|
| 0 | `SHUFFLE` | Đang trộn bài |
| 1 | `CAN_PREV` | Lùi bài được |
| 2 | `CAN_NEXT` | Chuyển bài được |
| 3 | `CAN_SEEK` | Tua được |
| 4 | `CAN_SHUFFLE` | Đổi trộn bài được |
| 5 | `CAN_REPEAT` | Đổi kiểu lặp được |
| 6 – 7 | Reserved | Gửi 0, bỏ qua khi nhận |

Nút của việc trình phát không hỗ trợ thì box làm mờ. Box chưa có ảnh bìa thì hiện ảnh mặc định và gửi [`OBJECT_REQUEST`](#object_request-0x94).

Ví dụ đang phát `Midnight Drive` ở 1:24 trên 3:40, `seq` 18:

```text
01 45 00 00 12 00 34 00 01 3E 01 54 00 00 00 DC 00 00 00 00 00 00 00 0E 4D 69 64 6E 69 67 68 74 20 44 72 69 76 65 09 4C 65 6E 61 20 48 61 72 74 0B 43 69 74 79 20 4C 69 67 68 74 73 C8 A8
```

#### `AUDIO` (0x46)

Âm lượng và mic của PC. Gửi sau khi kết nối, khi có giá trị đổi và để trả lời `SET_VOLUME`, `SET_MIC`.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `mic` | `u8` | 0: không có mic. 1: đang bật. 2: đang tắt tiếng |
| 1 | `count` | `u8` | Số kênh, 0 đến 5. 0: PC không có loa |
| 2 | `channels` | `count` phần tử | Mỗi phần tử gồm bốn trường dưới |

| Trường của `channels` | Kiểu | Nội dung |
|---|---|---|
| `channel_id` | `u8` | Mã kênh do app đặt. 0 luôn là âm lượng tổng và đứng đầu |
| `volume` | `u8` | Âm lượng, 0 đến 100 |
| `muted` | `u8` | 1: đang tắt tiếng |
| `name` | `str` | Tên kênh, tối đa 32 byte |

Ví dụ mic bật, âm lượng tổng 72, Discord 60 đang tắt tiếng, `seq` 19:

```text
01 46 00 00 13 00 17 00 01 02 00 48 00 06 54 E1 BB 95 6E 67 01 3C 01 07 44 69 73 63 6F 72 64 71 29
```

#### `NOTIFICATION` (0x47)

Một thông báo của Windows. Cùng `id` với thông báo đang có thì thay nội dung.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `id` | `u32` | Mã thông báo do app đặt, khác 0 |
| 4 | `utc_s` | `u32` | Thời điểm nhận, tính như `TIME` |
| 8 | `color` | `u32` | Màu đại diện của app, dạng `0x00RRGGBB` |
| 12 | `switches` | `u8` | Bit 0 `QUIET`: không phát âm báo. Bit 1 – 7: reserved |
| 13 | `app` | `str` | Tên app |
| - | `title` | `str` | Tiêu đề hoặc người gửi, rỗng nếu người dùng chọn ẩn nội dung |
| - | `body` | `str` | Nội dung, rỗng nếu người dùng chọn ẩn nội dung |

- App lọc trước theo danh sách app được gửi và giờ yên lặng. Box chỉ phát âm báo khi `QUIET` bằng 0 và cài đặt trên box cho phép.
- Chuỗi dài hơn 255 byte thì app cắt bớt, không cắt giữa một ký tự.
- Box giữ 20 thông báo mới nhất, không lưu vào flash.
- Sau khi kết nối, app gửi `NOTIFICATION_REMOVE` với `id` 0, rồi gửi lại các thông báo còn hiệu lực kèm `QUIET`.

Ví dụ tin nhắn Zalo từ Minh, `seq` 20:

```text
01 47 00 00 14 00 2F 00 01 00 00 00 00 9B 35 6B A8 47 5B 00 00 04 5A 61 6C 6F 04 4D 69 6E 68 17 54 E1 BB 91 69 20 6E 61 79 20 38 68 20 68 E1 BB 8D 70 20 6E 68 C3 A9 8C E8
```

#### `NOTIFICATION_REMOVE` (0x48)

Xóa thông báo khỏi box, khi thông báo đã bị đóng trên Windows hoặc để trả lời `CLEAR_NOTIFICATION`.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `id` | `u32` | Mã thông báo. 0: xóa tất cả |

Ví dụ xóa tất cả, `seq` 21:

```text
01 48 00 00 15 00 04 00 00 00 00 00 7C 12
```

#### `MACRO_STATE` (0x49)

Các nút macro đang ở trạng thái bật, ví dụ nút tắt mic khi mic đang tắt. Gửi sau `SET_MACRO_PAGE` và khi trạng thái đổi.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `count` | `u8` | Số nút đang bật, 0 đến 48 |
| 1 | `key_ids` | `count` × `u16` | Mã các nút đang bật. Nút không có trong danh sách là đang tắt |

Ví dụ nút 3 đang bật, `seq` 22:

```text
01 49 00 00 16 00 03 00 01 03 00 BD 41
```

#### `MACRO_RESULT` (0x4A)

Kết quả chạy một nút macro.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `key_id` | `u16` | Mã nút |
| 2 | `result` | `u8` | 0: đã chạy. 1: chạy bị lỗi. 2: không có nút này |

Ví dụ nút 3 đã chạy, `seq` 23:

```text
01 4A 00 00 17 00 03 00 03 00 00 20 73
```

#### `UPDATE_INFO` (0x4B)

Kết quả tìm firmware mới. Gửi sau khi kết nối và để trả lời `CHECK_UPDATE`.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `state` | `u8` | 0: đang dùng bản mới nhất. 1: có bản mới. 2: không kiểm tra được |
| 1 | `version` | `str` | Phiên bản mới, rỗng nếu `state` khác 1 |

Ví dụ có bản `1.1.0`, `seq` 24:

```text
01 4B 00 00 18 00 07 00 01 05 31 2E 31 2E 30 B4 C2
```

### 7.5. Event

Box luôn bật `ACK_REQ` cho nhóm này. Khi chưa kết nối, box làm mờ các nút điều khiển PC và không gửi gì.

#### `MACRO_PRESS` (0x70)

Người dùng chạm một nút macro.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `key_id` | `u16` | Mã nút trong `SET_MACRO_PAGE` |

Nhận `ACK` thì box báo "đã gửi". Nhận `MACRO_RESULT` có `result` khác 0 thì box báo lỗi.

Ví dụ nút 3, `seq` 30:

```text
01 70 01 00 1E 00 02 00 03 00 68 40
```

#### `MEDIA_COMMAND` (0x71)

Điều khiển nhạc.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `command` | `u8` | Xem bảng dưới |
| 1 | `value` | `u32` | Giá trị đi kèm, bằng 0 nếu không dùng |

| `command` | Việc | `value` |
|---|---|---|
| 1 | Phát | - |
| 2 | Tạm dừng | - |
| 3 | Bài tiếp theo | - |
| 4 | Bài trước | - |
| 5 | Tua | Vị trí mới, giây |
| 6 | Trộn bài | 0: tắt. 1: bật |
| 7 | Lặp lại | Như `repeat` của `MEDIA` |

Ví dụ tua tới 1:30, `seq` 31:

```text
01 71 01 00 1F 00 05 00 05 5A 00 00 00 29 BE
```

#### `SET_VOLUME` (0x72)

Đổi âm lượng một kênh của PC.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `channel_id` | `u8` | Mã kênh trong `AUDIO`. 0: âm lượng tổng |
| 1 | `volume` | `u8` | Âm lượng, 0 đến 100 |
| 2 | `muted` | `u8` | 1: tắt tiếng |

Khi kéo thanh trượt, box gửi nhiều nhất 10 lần mỗi giây và gửi giá trị cuối khi thả tay. Trong lúc kéo, box không cập nhật thanh trượt theo `AUDIO` để tránh bị giật.

Ví dụ âm lượng tổng 45, `seq` 32:

```text
01 72 01 00 20 00 03 00 00 2D 00 F0 16
```

#### `SET_MIC` (0x73)

Bật hoặc tắt mic của PC.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `muted` | `u8` | 1: tắt mic. 0: bật mic |

Ví dụ tắt mic, `seq` 33:

```text
01 73 01 00 21 00 01 00 01 BD B6
```

#### `CLEAR_NOTIFICATION` (0x74)

Người dùng xóa thông báo trên box. Box chỉ xóa khỏi màn hình khi nhận `NOTIFICATION_REMOVE`. Khi mất kết nối thì box tự xóa.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `id` | `u32` | Mã thông báo. 0: xóa tất cả |

Ví dụ xóa thông báo 1, `seq` 34:

```text
01 74 01 00 22 00 04 00 01 00 00 00 C7 86
```

#### `POWER_COMMAND` (0x75)

Lệnh nguồn cho PC. Box chỉ gửi sau khi người dùng nhấn giữ đủ lâu hoặc xác nhận trên hộp thoại.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `command` | `u8` | 1: khóa. 2: ngủ. 3: khởi động lại. 4: tắt máy |

App gửi xong `ACK` rồi mới thực hiện. Box **không** gửi lại lệnh này khi thiếu `ACK`, và không giữ lại để gửi sau khi kết nối lại.

Ví dụ khóa PC, `seq` 35:

```text
01 75 01 00 23 00 01 00 01 F5 72
```

#### `CHECK_UPDATE` (0x76)

Người dùng bấm nút kiểm tra bản mới ở Cài đặt: Thiết bị. Không có payload. App chờ kết quả từ mạng nên `UPDATE_INFO` có thể đến sau vài giây.

### 7.6. Transfer

Cách dùng nhóm này nằm ở [mục 8](#8-truyền-dữ-liệu-lớn). Không dùng `ACK_REQ`, vì `TRANSFER_STATUS` đã có vai trò xác nhận.

#### `TRANSFER_BEGIN` (0x90)

Bắt đầu gửi một khối dữ liệu.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `kind` | `u8` | 1: icon macro. 2: ảnh bìa. 3: firmware |
| 1 | `object_id` | `u32` | Mã của khối, xem [mục 8.2](#82-mã-của-khối) |
| 5 | `size` | `u32` | Tổng số byte |

Ví dụ icon 576 byte có mã `1A2B3C4D`, `seq` 40:

```text
01 90 00 00 28 00 09 00 01 4D 3C 2B 1A 40 02 00 00 53 54
```

#### `TRANSFER_DATA` (0x91)

Một phần của khối dữ liệu.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `offset` | `u32` | Vị trí của phần này trong khối, byte |
| 4 | `data` | n byte | Dữ liệu, 1 đến 1020 byte, tới hết payload |

Ví dụ bốn byte `00 11 22 33` ở đầu khối, `seq` 41:

```text
01 91 00 00 29 00 08 00 00 00 00 00 00 11 22 33 9B 58
```

#### `TRANSFER_STATUS` (0x92)

Tiến độ nhận. Gửi sau `TRANSFER_BEGIN`, sau mỗi `TRANSFER_DATA` và khi việc nhận kết thúc.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `object_id` | `u32` | Mã của khối |
| 4 | `state` | `u8` | 0: đang nhận. 1: xong. 2: lỗi, việc nhận đã dừng |
| 5 | `error` | `u8` | Xem bảng dưới, bằng 0 nếu không lỗi |
| 6 | `next_offset` | `u32` | Vị trí byte tiếp theo box đang chờ |

| `error` | Ý nghĩa |
|---|---|
| 1 | Đang nhận khối khác |
| 2 | `kind` không hỗ trợ hoặc `size` không đúng |
| 3 | Không đủ chỗ |
| 4 | Sai CRC-32 |
| 5 | Lỗi ghi bộ nhớ |
| 6 | Firmware không hợp lệ |
| 7 | Đã hủy hoặc quá thời gian chờ |

Ví dụ đã nhận xong 576 byte, `seq` 42:

```text
01 92 00 00 2A 00 0A 00 4D 3C 2B 1A 01 00 40 02 00 00 EE 70
```

#### `TRANSFER_CANCEL` (0x93)

Hủy khối đang gửi. Box bỏ phần đã nhận và trả lời với `error` 7.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `object_id` | `u32` | Mã của khối |

Ví dụ hủy icon trên, `seq` 43:

```text
01 93 00 00 2B 00 04 00 4D 3C 2B 1A 3E 06
```

#### `OBJECT_REQUEST` (0x94)

Box cần một icon hoặc ảnh bìa mà mình chưa có. App xếp hàng và gửi từng khối.

| Vị trí | Trường | Kiểu | Nội dung |
|---|---|---|---|
| 0 | `kind` | `u8` | 1: icon macro. 2: ảnh bìa |
| 1 | `object_id` | `u32` | Mã của khối |

App không có khối đó thì bỏ qua. Box hỏi mỗi khi nhận bộ nút hoặc `MEDIA` mà vẫn thiếu khối đó. Khối đang gửi hoặc đang chờ gửi thì app bỏ qua lần hỏi lại.

Ví dụ xin icon trên, `seq` 44:

```text
01 94 00 00 2C 00 05 00 01 4D 3C 2B 1A E9 B2
```

## 8. Truyền dữ liệu lớn

Icon, ảnh bìa và firmware lớn hơn một frame nên được chia thành nhiều `TRANSFER_DATA`.

### 8.1. Các loại dữ liệu

| `kind` | Định dạng | Kích thước | Box lưu ở đâu |
|---|---|---|---|
| 1, icon macro | 24 × 24 pixel, mỗi pixel 1 byte độ đậm (A8). Box tự tô màu | 576 byte | Flash |
| 2, ảnh bìa | 116 × 116 pixel, RGB565, byte thấp trước | 26912 byte | PSRAM |
| 3, firmware | File `.bin` do ESP-IDF tạo ra | Tùy bản | Phân vùng OTA |

Pixel xếp từ trái sang phải, từ trên xuống dưới, không có header. App chuyển ảnh về đúng định dạng trước khi gửi, nên box không phải giải mã ảnh.

### 8.2. Mã của khối

`object_id` là CRC-32 của toàn bộ dữ liệu, cùng loại với hàm `crc32` của zlib: đa thức `0x04C11DB7`, giá trị đầu và XOR cuối `0xFFFFFFFF`, đảo bit vào và ra. Kết quả với chuỗi `123456789` là `0xCBF43926`. CRC-32 nhỏ hơn 256 thì cộng thêm 256, vì 0 nghĩa là không có và 1 đến 255 là icon có sẵn trên box.

Mã phụ thuộc nội dung nên nội dung đổi thì mã đổi theo. Nhờ đó box biết mình đã có khối đó hay chưa, và app chỉ gửi những gì box thiếu.

### 8.3. Trình tự

```mermaid
sequenceDiagram
    participant A as App
    participant B as Box

    B->>A: OBJECT_REQUEST
    A->>B: TRANSFER_BEGIN
    B->>A: TRANSFER_STATUS (đang nhận, 0)
    loop Tới hết dữ liệu
        A->>B: TRANSFER_DATA
        B->>A: TRANSFER_STATUS (đang nhận, next_offset)
    end
    B->>A: TRANSFER_STATUS (xong)
```

Firmware bắt đầu từ `TRANSFER_BEGIN`, không có `OBJECT_REQUEST`.

- **Mỗi lúc chỉ một khối.** App xếp hàng các khối còn lại. Firmware được ưu tiên trước.
- **Gửi gối đầu:** app được gửi trước tối đa 4 phần mà chưa nhận `TRANSFER_STATUS`.
- **Đúng thứ tự:** box chỉ nhận phần có `offset` bằng vị trí đang chờ. Phần khác thì bỏ và trả lời `next_offset` hiện tại, app gửi tiếp từ đó.
- **Mất phần:** quá 5 giây không có `TRANSFER_STATUS` thì app gửi lại từ `next_offset` gần nhất. Sau 3 lần liền vẫn không có thì app hủy.
- **Kết thúc:** nhận đủ thì box so CRC-32 rồi trả lời xong hoặc lỗi.
- **Mất kết nối** hoặc quá 20 giây không có dữ liệu: box bỏ phần đã nhận. Kết nối lại thì gửi từ đầu.
- **Message khác** vẫn được gửi xen giữa các phần.

### 8.4. Cập nhật firmware

1. App kiểm tra file, hỏi lại người dùng, ngừng gửi `PC_STATS`, rồi gửi firmware.
2. Box hiện màn tiến độ và ghi vào phân vùng OTA đang không chạy. Bản đang chạy không bị đụng tới, nên mất điện hay rút cáp giữa chừng thì box vẫn khởi động bằng bản cũ.
3. Nhận đủ thì box so CRC-32, để ESP-IDF kiểm tra file firmware, chọn phân vùng mới để khởi động rồi báo xong.
4. App gửi `REBOOT`, chờ box kết nối lại và so phiên bản trong `INFO`.
5. Bản mới khởi động được giao diện và mở được kênh nối PC thì box xác nhận bản đó. Không xác nhận được thì bootloader quay về bản cũ.

Cách này chạy được cả khi app và box khác phiên bản giao thức, xem [mục 5.3](#53-khác-phiên-bản).

## 9. Kết nối qua WiFi

### 9.1. Kênh truyền

| Mục | Giá trị |
|---|---|
| Vai trò | Box là máy chủ WebSocket, app là máy khách |
| Địa chỉ | `ws://<ip của box>:8765/megabox` |
| Tìm box | mDNS, dịch vụ `_megabox._tcp`, có trường TXT `id` (mã box) và `name` (tên box) |
| Đơn vị gửi | Mỗi message nhị phân của WebSocket chứa đúng một frame, không mã hóa COBS |
| Số kết nối | Một. Có kết nối mới xác thực thành công thì box đóng kết nối cũ |

- **USB được ưu tiên.** Khi cả hai kênh cùng có, app dùng USB và đóng kênh WiFi. Rút cáp thì app chuyển sang WiFi.
- Sau khi xác thực, việc bắt tay `PING`, heartbeat và mọi message đều giống như trên USB.
- Trước khi xác thực, box chỉ xử lý các message `PAIR_*` và `AUTH_*`. Trên USB thì bỏ qua các message này, vì cắm được cáp đã là có quyền dùng box.

### 9.2. Ghép nối

Ghép nối tạo một khóa dài hạn mà chỉ app và box biết. Hai bên dùng EC-JPAKE (đường cong secp256r1, SHA-256) với mã 6 số làm mật khẩu. Cách này không gửi mã qua mạng và không để lộ dữ liệu giúp dò mã, nên mã ngắn vẫn an toàn. Cả firmware và app dùng mbedTLS, box giữ vai trò `server`, app giữ vai trò `client`.

```mermaid
sequenceDiagram
    participant A as App
    participant B as Box

    Note over B: Người dùng chọn Ghép PC mới,<br/>box hiện mã 6 số
    Note over A: Người dùng chọn box và nhập mã
    A->>B: PAIR_START
    B->>A: PAIR_DATA (bước 1)
    A->>B: PAIR_DATA (bước 1)
    B->>A: PAIR_DATA (bước 2)
    A->>B: PAIR_DATA (bước 2)
    Note over A,B: Tính khóa dài hạn K
    A->>B: PAIR_DATA (bước 3, xác nhận của app)
    B->>A: PAIR_DATA (bước 3, xác nhận của box)
    B->>A: PAIR_RESULT
```

| Giá trị | Cách tính |
|---|---|
| Mật khẩu EC-JPAKE | 6 chữ số dạng ASCII |
| `K` | HKDF-SHA256, đầu vào là khóa chung của EC-JPAKE, không có salt, info `megabox pair`, dài 32 byte |
| Xác nhận của app | HMAC-SHA256(`K`, `app`) |
| Xác nhận của box | HMAC-SHA256(`K`, `box`) |

- Mã được tạo ngẫu nhiên, có hiệu lực 3 phút. Sai 3 lần thì box đổi mã mới.
- Xác nhận của app sai thì box trả lời `PAIR_RESULT` với `result` 2 và không gửi xác nhận của mình.
- App thấy xác nhận của box sai thì đóng kết nối và không lưu khóa.
- Ghép xong, hai bên lưu `K`, đóng kết nối rồi kết nối lại theo mục 9.3. App lưu khóa theo mã box.
- Box chỉ nhớ một PC. Ghép PC mới thì khóa cũ bị xóa.

### 9.3. Xác thực và mã hóa

Mỗi lần kết nối WiFi:

1. App gửi `AUTH_START` với số ngẫu nhiên `Na`.
2. Box trả lời `AUTH_REPLY` với số ngẫu nhiên `Nb` và HMAC-SHA256(`K`, `box` + `Na` + `Nb`). App kiểm tra, sai thì đóng kết nối.
3. App gửi `AUTH_PROOF` với HMAC-SHA256(`K`, `app` + `Na` + `Nb`). Box kiểm tra, sai thì đóng kết nối.
4. Hai bên tính khóa phiên rồi chuyển sang mã hóa. App gửi `PING` để bắt tay như trên USB.

Dấu + là nối chuỗi byte. So sánh HMAC bằng hàm có thời gian chạy không đổi.

| Khóa phiên, 32 byte | Cách tính: HKDF-SHA256 với đầu vào `K`, salt `Na` + `Nb` |
|---|---|
| App → Box | info `megabox app to box` |
| Box → App | info `megabox box to app` |

Mỗi message WebSocket sau đó được mã hóa bằng AES-256-GCM:

```text
+-------------+-----------------------+----------+
|   counter   |   frame đã mã hóa     |   tag    |
|     8 B     |     10 + n byte       |   16 B   |
+-------------+-----------------------+----------+
```

- `counter` là số nguyên 8 byte little-endian, mỗi hướng đếm riêng từ 0, tăng 1 sau mỗi message.
- Nonce của GCM dài 12 byte, gồm 4 byte `00` rồi tới `counter`. Không có dữ liệu xác thực kèm theo.
- `counter` không đúng số đang chờ hoặc `tag` sai thì đóng kết nối ngay.

Box đóng kết nối kèm mã lý do của WebSocket:

| Mã | Lý do |
|---|---|
| 4001 | PC chưa ghép hoặc khóa đã bị xóa |
| 4002 | Xác thực hoặc giải mã sai |
| 4003 | Đang dùng USB hoặc có kết nối mới hơn |

## 10. Xử lý lỗi

| Trường hợp | Cách xử lý |
|---|---|
| COBS hỏng, CRC sai, sai độ dài, frame dở dang | Bỏ đoạn đó, ghi log, chờ `00` kế tiếp theo mục 4.4 |
| Không đạt một bước kiểm tra ở mục 4.5 | Bỏ frame, ghi log |
| Giá trị trong payload ngoài khoảng cho phép | Không áp dụng, ghi log. Message có trạng thái trả lời, như `SET_SETTINGS`, vẫn được trả lời bằng trạng thái hiện tại |
| Quá 1 giây không có `ACK` | Bên gửi coi như frame bị mất, ghi log, hiển thị lại trạng thái đã biết và không tự gửi lại |
| Lỗi khi truyền dữ liệu lớn | Theo mục 8.3 |
| Xác thực hoặc giải mã sai trên WiFi | Đóng kết nối theo mục 9.3 |
| `ACK` có `seq` lạ hoặc đến muộn | Bỏ qua, ghi log |

Giao thức không có message báo lỗi riêng. Message trạng thái luôn mang giá trị thật của bên gửi, nên bên ra lệnh so sánh là biết lệnh có tác dụng hay không.

## 11. Mở rộng giao thức

Chọn cách ít ảnh hưởng nhất đáp ứng được nhu cầu:

| Nhu cầu | Cách làm |
|---|---|
| Thêm chức năng | Thêm `type` mới trong đúng dải mã |
| Thêm công tắc cho cài đặt | Dùng bit reserved của `switches` |
| Đổi cách xử lý frame, ví dụ chia phần hay nén | Dùng bit reserved của `flags` |
| Thêm thông tin phụ cho mọi frame, bỏ qua cũng không sao | Dùng `reserved` |
| Thêm trường vào payload đang có | Đổi payload của `type` đó |

**Mọi thay đổi trên đều phải:**

1. Cập nhật tài liệu này, kèm frame ví dụ nếu có payload.
2. Tăng `version` và thêm một dòng vào lịch sử bên dưới.
3. Sửa firmware và app trong cùng đợt. Hai bên chỉ làm việc với nhau khi cùng phiên bản.

**Không được:**

- Đổi vị trí hay kích thước các trường của header, cách tính CRC, cách mã hóa COBS, cách ghép nối và mã hóa ở mục 9.
- Đổi mã, payload hay cách dùng của các [message nền](#53-khác-phiên-bản), hoặc dùng cờ mới trong chúng.
- Dùng lại mã của message, cờ hay màn đã bỏ.

Bản 1 mô tả trước mọi message, còn code được thêm dần theo từng mốc. Trong lúc phát triển, bên chưa hỗ trợ message nào thì bỏ qua và ghi log. Giao thức còn đang phát triển nên `version` giữ là 1, quy tắc tăng `version` áp dụng từ bản phát hành đầu tiên.

### Lịch sử phiên bản

| Phiên bản | Thay đổi |
|---|---|
| 1 | Frame, COBS, toàn bộ message ở mục 6, truyền dữ liệu lớn, kết nối WiFi |
