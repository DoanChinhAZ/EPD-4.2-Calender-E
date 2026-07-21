# Flash/RAM layout — v2.5

## Flash 256 KiB

```text
0x00000000 ─ S130/MBR
0x0001AFFF
0x0001B000 ─ Application v2.5
0x0002FFFF ─ Application linker limit
0x00030000 ─ OTA staging reserved
0x0003BFFF
0x0003C000 ─ Future verified bootloader
0x0003FFFF
```

Application không lưu bitmap người dùng. Lunar conversion, bilingual UI và Standby renderer chỉ dùng code/constants; renderer vẫn giữ row buffer 50 byte thay vì framebuffer 30 KiB.

## RAM 32 KiB

```text
0x20000000..0x20001FE7  S130
0x20001FE8..0x20007FFF  application
```

Vùng RAM chính: BLE RX queue, notification queue, image stream state, CRC32 state và row buffer.
