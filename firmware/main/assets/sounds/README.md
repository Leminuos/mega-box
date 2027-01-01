# Âm thanh

Các file ở đây được nhúng vào firmware lúc build.

| File | Dùng khi | Nguồn |
|---|---|---|
| `startup.wav` | Khởi động | Tự tạo cho dự án |
| `touch.wav` | Bấm nút | Tự tạo cho dự án: sóng sine 1500 Hz tắt dần trong 20 ms |
| `chime_ting.wav` | Âm báo "Ting" | `Unphased` của [akx/Notifications](https://github.com/akx/Notifications), giấy phép CC0 |
| `chime_tap.wav` | Âm báo "Tap tap" | `Taptap` của [akx/Notifications](https://github.com/akx/Notifications), giấy phép CC0 |

Định dạng bắt buộc: **WAV PCM 16 bit, 1 kênh, 24000 Hz**. Đổi từ file khác bằng ffmpeg:

```bash
ffmpeg -i input.mp3 -ac 1 -ar 24000 -c:a pcm_s16le startup.wav
```

- Mỗi giây chiếm 48 KB flash, nên giữ file ngắn.
- Tiếng nên bắt đầu và kết thúc êm, nếu không loa sẽ kêu "tách".
- Chỉ dùng file có giấy phép rõ ràng, và ghi nguồn vào bảng trên.

Thay file cùng tên thì chỉ cần build lại.
