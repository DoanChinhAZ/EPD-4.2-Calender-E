# Flash/RAM layout — v2.4 RC1

## Flash 256 KiB

```text
0x00000000 ─ S130/MBR
0x0001AFFF
0x0001B000 ─ Application RC1
0x0002FFFF ─ Giới hạn linker hiện tại
0x00030000 ─ Vùng để trống cho OTA staging/bootloader tương lai
0x0003FFFF
```

RC1 không lưu bitmap người dùng vào Flash. Vùng `0x30000..0x3FFFF` vẫn để trống để thiết kế bootloader/rollback ở bản sau.

## RAM 32 KiB

```text
0x20000000..0x20001FE7  S130
0x20001FE8..0x20007FFF  application
```

Firmware không giữ framebuffer 30 KiB. Những vùng chính là BLE RX queue, notification queue, row buffer 50 byte và trạng thái stream/CRC nhỏ. Bitmap đi thẳng vào RAM của UC8276C.

## Profile tương lai

Source có `APP_TARGET_PROFILE`. Bản nRF51802 sau này sẽ dùng linker 16 KiB và queue nhỏ hơn; protocol/Web không đổi.
