# Hardware — board ESL đã mod nRF51822

PCB gốc có thể được bán với nRF51802, nhưng board mục tiêu của v2.5 đã thay MCU bằng nRF51822 QFAC 256 KiB/32 KiB. Pin PCB không đổi.

| Chức năng | GPIO |
|---|---:|
| LED OTA | P0.03 |
| LED command/BLE | P0.04 |
| LED EPD | P0.05 |
| Wake/coil | P0.09 |
| EPD MOSI | P0.10 |
| EPD SCLK | P0.11 |
| EPD CS | P0.12 |
| EPD DC | P0.13 |
| EPD RST | P0.14 |
| EPD BUSY | P0.15 |
| EPD BS | P0.16 LOW |

Ba LED mặc định active-low. v2.5 dùng short low-duty pulse (mặc định khoảng 110/250) để giảm chói. Nếu một LED không sáng thì kiểm tra polarity/phần cứng trước khi đổi pin.

## BUSY

`APP_EPD_BUSY_ACTIVE_HIGH = 0`: BUSY LOW trong khi panel chạy waveform và HIGH khi idle. Chỉ đảo macro sau khi đo thực tế.

## Wake và sleep

- System ON low-power: RTC tiếp tục chạy, CPU ngủ bằng `sd_app_evt_wait()`.
- System OFF: RTC/BLE dừng; P0.09 được cấu hình GPIO SENSE để đánh thức bằng reset từ trạng thái OFF.
- Sau EPD deep sleep, SPI bị tắt và các chân EPD chuyển input-disconnected để giảm rò.

Không gán P0.09 làm EPD enable. Board chưa xác nhận chân EN riêng nên `PIN_EPD_EN = 0xFF`.
