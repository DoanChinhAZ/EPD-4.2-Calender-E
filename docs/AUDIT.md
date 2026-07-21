# Audit v2.5

## Giữ nguyên từ v2.4

- Target nRF51822 QFAC 256 KiB Flash / 32 KiB RAM.
- BLE RX queue xử lý ngoài IRQ.
- Direct image stream BLE → UC8276C, không có framebuffer 30 KiB.
- RAW/PackBits streaming, CRC32 trước refresh.
- Disconnect/abort không refresh ảnh lỗi.
- EPD deep sleep tắt SPI và trả chân về high-impedance.
- RTC1 đánh thức theo phút trong System ON low-power.
- Advertising timeout và wake monitor P0.09.

## Đã thay đổi ở v2.5

- Clock renderer được thay mới, không vá layout cũ.
- Cửa sổ minute-unit đổi sang `296,61,56,104`.
- Bỏ logic mặc định 5 phút và bộ đếm 12 partial.
- Full clean được quyết định trực tiếp bởi phút chia hết cho 10 hoặc đổi giờ/ngày.
- Thêm Standby renderer không phụ thuộc thời gian hợp lệ.
- Thêm lunar conversion và bilingual UI.
- LED dài/full-bright được thay bằng short low-duty pulse.
- Protocol v5 thêm Standby/Language nhưng giữ image protocol v4 tương thích về transport.

## Giới hạn có chủ ý

- Không có RTC backup độc lập: mất nguồn cần Quick start/time sync lại.
- Cấu hình ngôn ngữ chưa ghi Flash để tránh thêm flash-wear layer trước khi OTA/storage design hoàn tất.
- OTA capability vẫn khóa cho tới khi bootloader được kiểm thử trên board thật.
