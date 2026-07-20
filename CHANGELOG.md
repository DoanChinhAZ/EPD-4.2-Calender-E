# Changelog

## v2.4.0 RC1 — nRF51822 fast/direct-stream

- Nâng protocol lên v4 và thêm Device Info/profile target.
- Thêm khung build profile nRF51822/nRF51802/universal; RC1 xuất nRF51822 trước.
- Thêm startup animation ba LED trong khoảng một giây.
- Phân vai LED P0.03 OTA, P0.04 command/BLE, P0.05 EPD.
- Bỏ hoàn toàn image-store A/B và các lần ghi Flash khi gửi ảnh.
- Stream 30 KiB trực tiếp BLE → UC8276C, CRC32 trước refresh.
- Tăng payload lên 17 byte và cửa sổ nRF51822 lên 16 packet.
- Thêm PackBits tự động; decoder chạy streaming và không cần framebuffer MCU.
- Thêm Floyd–Steinberg/Atkinson/Bayer dựa trên khoảng cách palette để mô phỏng đỏ sáng, đỏ tối và xám.
- Thêm partial window cho hàng đơn vị phút hoặc cả hai chữ số phút; mặc định chu kỳ 5 phút.
- Giữ PTIN đến hết waveform đối với cửa sổ partial; full-screen vẫn dùng chuỗi PTIN/PTOUT đã chạy ổn ở v2.3.
- Full refresh sau 12 partial nhằm hạn chế ghosting.
- RTC wake theo phút; advertising timeout 60 giây; wake monitor P0.09.
- Thêm lệnh System OFF.
- Đặt sẵn command/nút OTA nhưng khóa cho tới khi bootloader an toàn được tích hợp.

## v2.3.0 RC3

- Sửa callback SCons 4.8 cho bước merge HEX.
- Sửa RTC1 nRF51 không có thanh ghi SHORTS.
- Thêm include SoftDevice-safe NVIC và BLE HCI.
- Build, merge S130 và nạp ST-Link thành công trên board nRF51822 QFAC thực tế.
