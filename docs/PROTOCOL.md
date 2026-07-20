# BLE protocol v4

## UUID

```text
Service  7f510000-1b15-4fdb-8c6f-2f09b1d00001
Command  7f510001-1b15-4fdb-8c6f-2f09b1d00001
Data     7f510002-1b15-4fdb-8c6f-2f09b1d00001
Status   7f510003-1b15-4fdb-8c6f-2f09b1d00001
```

Command/Data hỗ trợ Write Without Response; Status dùng notification.

## Command

| Mã | Ý nghĩa |
|---:|---|
| 0x01 | Ping/version |
| 0x02 | Set time, 9 byte |
| 0x03 | Show clock |
| 0x04 | Show calendar |
| 0x05 | Legacy show-image; trả NO_IMAGE vì không lưu Flash |
| 0x06 | Auto refresh interval |
| 0x07 | Device Info/profile |
| 0x08 | System OFF |
| 0x09 | Enter DFU; RC1 trả UNSUPPORTED |
| 0x10 | Image begin: decoded length + CRC32 + encoding + wire length |
| 0x11 | Image finish + refresh |
| 0x12 | Image abort |

## Data packet

```text
sequence_le16 | payload_length_u8 | payload[1..17]
```

Profile nRF51822 nhận theo cửa sổ 16 packet. ACK mang `next_sequence` đã ghi trực tiếp vào EPD RAM và tổng số byte **đã giải nén**.

### Image begin — 14 byte

```text
0       command = 0x10
1..4    decoded_length_le32 = 30000
5..8    crc32_le32 của bitmap đã giải nén
9       encoding: 0 = RAW, 1 = PackBits
10..13  wire_length_le32
```

Web tự chọn PackBits khi ngắn hơn RAW. Decoder giữ trạng thái qua ranh giới packet nên không cần buffer lớn.

## Status packet — 10 byte

```text
code | protocol | state | flags | sequence_le16 | value_le32
```

Device Info dùng:

```text
state    = target profile (2 = nRF51822)
flags    = capabilities (bit 4 = PackBits)
sequence = RAM KiB
value    = flashKiB << 16 | chunk << 8 | window
```

Gói này chỉ dài 10 byte; không có runtime serializer hay bộ phát hiện MCU nặng.

## Tính toàn vẹn ảnh

Web gửi decoded length 30.000, wire length, encoding và CRC32 trước. Firmware giải nén trực tiếp, cập nhật CRC trên dữ liệu đã giải nén và chỉ display-refresh khi cả wire length, decoded length lẫn CRC đều đúng. Abort/mất BLE không refresh màn.
