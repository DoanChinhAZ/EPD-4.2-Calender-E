# BLE protocol v5

## UUID

```text
Service  7f510000-1b15-4fdb-8c6f-2f09b1d00001
Command  7f510001-1b15-4fdb-8c6f-2f09b1d00001
Data     7f510002-1b15-4fdb-8c6f-2f09b1d00001
Status   7f510003-1b15-4fdb-8c6f-2f09b1d00001
```

## Command

| Mã | Ý nghĩa |
|---:|---|
| 0x01 | Ping/version |
| 0x02 | Set time, 9 byte |
| 0x03 | Show clock |
| 0x04 | Show calendar |
| 0x05 | Legacy show-image; trả NO_IMAGE |
| 0x06 | Clock update: 0 manual, 1 mỗi phút |
| 0x07 | Device Info/profile |
| 0x08 | System OFF |
| 0x09 | Enter DFU; gated bởi OTA capability |
| 0x0A | Show standby |
| 0x0B | Set language: 0 Vietnamese, 1 English |
| 0x10 | Image begin |
| 0x11 | Image finish + refresh |
| 0x12 | Image abort |

## Capabilities

| Bit | Ý nghĩa |
|---:|---|
| 0 | Direct image stream |
| 1 | Partial clock |
| 2 | System OFF |
| 3 | Verified OTA bootloader |
| 4 | PackBits |
| 5 | Bilingual UI |
| 6 | Standby screen |

## Data packet

```text
sequence_le16 | payload_length_u8 | payload[1..17]
```

Status packet giữ kích thước 10 byte như v4. Image pipeline vẫn dùng decoded length, wire length, encoding và CRC32.
