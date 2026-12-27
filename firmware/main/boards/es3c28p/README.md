# Board: ES3C28P

## Nguồn tham khảo

| Tài liệu | Link |
|---|---|
| Trang wiki | https://www.lcdwiki.com/2.8inch_ESP32-S3_Display |
| Schematic | https://www.lcdwiki.com/res/ES3C28P/2.8inch_ESP32-S3_Display_Schematic.pdf |
| Datasheet ES8311 | https://www.lcdwiki.com/res/PublicFile/ES8311_DS.pdf |
| Datasheet FT6336G | https://www.lcdwiki.com/res/PublicFile/D-FT6336G-DataSheet-V1.0.pdf |

## Thông số chính

| Mục | Giá trị |
|---|---|
| SoC | ESP32-S3R8, tối đa 240 MHz |
| PSRAM | 8 MB |
| Flash | 16 MB QSPI (25VQ128) |
| Màn hình | IPS 2.8", 240x320, ILI9341V, SPI 4 dây |
| Cảm ứng | Điện dung FT6336G |
| Âm thanh | Codec ES8311 và khuếch đại SC8002B |
| Micro | MEMS analog LMA2718B381 -> MIC1P/N của ES8311 |
| USB | Type-C nối thẳng vào USB native của chip, không có chip chuyển USB-UART |
| Pin | Đo qua GPIO9 (ADC1) |
| Sạc | TP4054, dòng sạc thực tế khoảng 290 mA. Chân CHRG chỉ nối LED, không vào GPIO |
