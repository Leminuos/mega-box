# Quy ước comment

Áp dụng cho mọi file `.c` và `.h` trong code firmware của dự án. Không áp dụng cho code của bên thứ ba và code do công cụ sinh ra.

## 1. Nguyên tắc chung

1. Comment giải thích tại sao, không lặp lại những gì code đã thể hiện.
2. Sửa code thì sửa luôn comment liên quan trong cùng commit.
3. Dùng một ngôn ngữ thống nhất trong toàn dự án.
4. Lưu file ở UTF-8.
5. Luôn ghi đơn vị cho đại lượng vật lý: ms, us, mV, Hz, bps.

## 2. Kiểu comment

| Vị trí | Kiểu |
|---|---|
| Hàm, kiểu dữ liệu | `/** ... */` (Doxygen) |
| Thành phần struct/enum, macro | `/**< ... */` cùng dòng |
| Comment một dòng trong thân hàm | `// ...` |
| Comment nhiều dòng trong thân hàm | `//` mỗi dòng hoặc `/* ... */` |

## 3. Hàm

- Hàm public: comment đặt tại khai báo trong file `.h`, không lặp lại trong `.c`.
- Hàm `static`: comment đặt tại file `.c`. Hàm ngắn, tên đã rõ nghĩa thì không cần comment.

```c
/**
 * @brief Đọc nhiệt độ từ cảm biến.
 *
 * Hàm blocking, chờ tối đa timeout_ms.
 *
 * @note Thread-safe: truy cập bus được bảo vệ bằng mutex.
 * @warning Không gọi trong ISR.
 *
 * @param[in]  handle      Handle từ temp_sensor_init()
 * @param[out] out_temp    Nhiệt độ, đơn vị 0.01 độ C
 * @param[in]  timeout_ms  Thời gian chờ tối đa, ms
 *
 * @return
 *      - ESP_OK: đọc thành công
 *      - ESP_ERR_INVALID_ARG: handle hoặc out_temp là NULL
 *      - ESP_ERR_TIMEOUT: cảm biến không phản hồi
 */
esp_err_t temp_sensor_read(temp_sensor_handle_t handle, int32_t *out_temp, uint32_t timeout_ms);
```

| Tag | Khi nào dùng |
|---|---|
| `@brief` | Bắt buộc |
| `@param[in]`, `[out]`, `[in,out]` | Bắt buộc với mỗi tham số, kèm đơn vị và khoảng giá trị |
| `@return` | Bắt buộc nếu hàm có giá trị trả về |
| `@warning` | Dùng sai có thể gây lỗi hệ thống, thêm khi thực sự cần |
| `@note` | Thông tin bổ sung, thêm khi thực sự cần |
| `@code{c}` ... `@endcode` | Ví dụ sử dụng cho API phức tạp |

Ghi thêm nếu có liên quan: blocking hay non-blocking, gọi được trong ISR không, thread-safe không hoặc reentrant không.

## 4. Struct, enum, macro

```c
#define TEMP_SENSOR_I2C_FREQ_HZ   (400000)   /*!< Tần số SCL, Hz */

/**
 * @brief Cấu hình cảm biến nhiệt độ
 */
typedef struct {
    uint8_t  i2c_addr;    /*!< Địa chỉ I2C 7 bit */
    uint32_t period_ms;   /*!< Chu kỳ đo, ms, tối thiểu 100 */
} temp_sensor_config_t;
```

## 5. Trong thân hàm

```c
/* Không tốt: lặp lại code */
delay_ms(15);   /* delay 15 ms */

/* Tốt: nêu lý do */
delay_ms(15);   /* LCD cần >= 15 ms sau khi cấp nguồn (theo datasheet) */
```

Phải có comment khi gặp:

- Hằng số delay, timeout, số lần retry
- Thứ tự thao tác hay khởi tạo bắt buộc
- Critical section hoặc mutex: đang bảo vệ dữ liệu gì
- Công thức hoặc phép tính fixed-point
- Vòng lặp rỗng hoặc vòng lặp chờ cờ
