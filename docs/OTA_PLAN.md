# OTA safety gate — v2.5

OTA là phần duy nhất chưa được bật mặc định trong reference firmware.

## Vì sao vẫn khóa?

nRF51822 không thể nhận OTA an toàn chỉ bằng một command trong application. Cần bootloader nằm ngoài vùng application, xác minh target/size/CRC, copy image từ staging và có đường khôi phục khi mất nguồn.

Nếu bật command trước khi bootloader tồn tại, một lần ghi Flash lỗi có thể brick board và vẫn phải dùng ST-Link để cứu.

## Gate hiện tại

```c
#define APP_OTA_ENABLED 0u
```

Khi bằng 0:

- capability OTA không được quảng bá;
- Web giữ nút OTA disabled;
- command Enter DFU trả `UNSUPPORTED`.

Chỉ đổi thành 1 trong build đi kèm bootloader đã kiểm thử trên board thật.

## Flash dự kiến

```text
0x00000000..0x0001AFFF  MBR + S130
0x0001B000..0x0002FFFF  Application
0x00030000..0x0003BFFF  OTA staging, 48 KiB
0x0003C000..0x0003FFFF  Bootloader, 16 KiB
```

Image OTA phải chứa header: magic, format version, target profile, application size, firmware version và CRC32.
