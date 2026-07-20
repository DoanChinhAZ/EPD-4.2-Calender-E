# OTA plan — chưa bật trong RC1

Mục tiêu là chỉ cần dùng ST-Link thêm một lần để cài bootloader, sau đó cập nhật bằng Web Bluetooth.

## Không cần bộ đọc MCU nặng

Mỗi binary được build với target ID cố định:

- 0: universal/16K-safe
- 1: nRF51802
- 2: nRF51822

Ứng dụng trả target ID trong Device Info. Bootloader của từng board cũng được build với target ID tương ứng và từ chối image sai profile. Vì vậy không cần nhận dạng phức tạp ở runtime; chi phí chỉ là vài hằng số và header nhỏ.

## Luồng dự kiến

```text
Web chọn firmware OTA
→ kiểm tra header/version/target
→ app reset vào bootloader
→ bootloader nhận image vào staging
→ CRC32 + size + target hợp lệ
→ activate
→ reset vào app mới
```

OTA cần dùng Flash tạm thời, nhưng bitmap người dùng vẫn không bao giờ được ghi vào Flash.

RC1 để nút OTA ở trạng thái khóa và command trả UNSUPPORTED để không có nguy cơ brick trước khi rollback/bootloader được kiểm thử trên board thật.
