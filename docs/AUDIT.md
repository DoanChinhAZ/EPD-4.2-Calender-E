# Audit v2.4 RC1

- Target hiện tại được khóa là nRF51822 QFAC 256 KiB/32 KiB.
- Một source tree có profile nRF51822/nRF51802/universal; chưa phát hành linker 51802.
- Không còn `image_store`, `flash_hal`, image slot A/B hay `sd_flash_write` cho bitmap.
- BLE data được xử lý ngoài IRQ qua RX queue.
- 17 byte payload/gói, Write Without Response, ACK theo cửa sổ.
- RAW/PackBits dùng chung decoder streaming; PackBits không cấp phát ảnh trong RAM.
- CRC32 trên 30 KiB dữ liệu đã giải nén trước refresh.
- Disconnect/abort đóng stream và không refresh.
- EPD deep sleep luôn tắt SPI và trả GPIO high-impedance.
- Cửa sổ partial chỉ PTOUT sau khi BUSY hoàn tất; full-screen giữ chuỗi lệnh đã kiểm chứng ở v2.3.
- RTC đánh thức theo phút.
- Advertising có timeout; P0.09 mở lại advertising.
- System OFF chỉ dùng khi người dùng chủ động chọn vì RTC không tiếp tục chạy ở chế độ này.
- OTA chưa được quảng cáo là hoạt động; capability bit OTA chưa bật.
