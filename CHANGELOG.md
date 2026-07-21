# Changelog

## v2.5.0 — Reference Firmware

- Đổi tên BLE chính thức thành `EPD-4.2-Calender E`.
- Nâng protocol từ v4 lên v5.
- Thêm lệnh Show Standby và Set Language.
- Thêm màn hình chờ landscape tự hiển thị khi cấp nguồn.
- Thiết kế lại clock UI với header, lunar date, divider, clock lớn, solar date, ribbon và footer.
- Cập nhật đúng mỗi phút bằng partial window chỉ chứa chữ số hàng đơn vị phút.
- Full clean tại phút 00/10/20/30/40/50 và khi đổi giờ/ngày.
- Thêm chuyển đổi ngày âm Việt Nam theo timezone.
- Thêm Tiếng Việt/English trong firmware và Web Studio.
- Thêm Quick start: connect + language + one-minute update + time sync + show clock.
- Giảm độ chói LED bằng low-duty soft pulse, mặc định 110/250.
- Polish lịch tháng và thêm renderer test.
- OTA vẫn dùng capability gate an toàn; chỉ bật khi bootloader đã được kiểm thử.

## v2.4.0 RC1 — nRF51822 fast/direct-stream

- Protocol v4 và Device Info/profile target.
- Stream 30 KiB trực tiếp BLE → UC8276C, CRC32 trước refresh.
- PackBits streaming, partial window clock, RTC wake theo phút và System OFF.
