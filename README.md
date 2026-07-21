# EPD-4.2-Calender E — Reference Firmware v2.5.0

Firmware và Web Bluetooth Studio cho màn E-Paper 4.2 inch 400×300 đen/đỏ/trắng, dùng nRF51822 QFAC, SoftDevice S130 v2.0.1 và controller UC8176/UC8276C-compatible.

> **Designed for learning, modification and long-term evolution.**
>
> Calendar-E là reference firmware mã nguồn mở. Bạn có thể học, fork, thay giao diện, đổi phần cứng hoặc thương mại hóa bản phát triển của mình theo giấy phép MIT.

## v2.5 có gì mới?

- Giao diện đồng hồ được thiết kế lại hoàn toàn:
  - giờ cực lớn, căn giữa và lệch lên trên;
  - tên thiết bị và trạng thái BLE ở góc trên trái;
  - ngày âm ở góc trên phải;
  - đường chia bố cục mảnh;
  - ngày dương căn giữa, có hai ribbon đối xứng;
  - footer nhẹ theo phong cách reference firmware.
- Đồng hồ luôn đúng phút:
  - partial update **mỗi phút**;
  - chỉ ghi lại chữ số hàng đơn vị của phút;
  - full clean tại mỗi phút tròn chục để xóa ghosting;
  - sang giờ/ngày mới luôn full refresh.
- Màn hình chờ landscape mới, hướng dẫn người mới dùng mà không cần đọc source.
- Hỗ trợ giao diện thiết bị **Tiếng Việt và English** ngay trong firmware.
- Calendar-E Studio v2.5 có nút **Dùng ngay / Quick start**:
  - kết nối BLE;
  - chọn ngôn ngữ;
  - bật cập nhật mỗi phút;
  - đồng bộ thời gian;
  - hiển thị đồng hồ.
- LED P0.03/P0.04/P0.05 dùng pulse ngắn, duty thấp khoảng 110/250 thay vì sáng chói trong toàn bộ thời gian refresh.
- Lịch tháng được polish nhẹ, giữ bố cục cũ nhưng thêm header, divider, khung ngày hiện tại và footer.
- Protocol nâng lên v5, thêm lệnh Standby và Language.
- Tích hợp bộ chuyển ngày âm Việt Nam theo múi giờ của thiết bị.

## Dùng ngay, không sửa code

1. Build và nạp `firmware_merged.hex` bằng ST-Link.
2. Chạy Web Studio:

```powershell
python tools\serve_web.py
```

3. Mở `http://localhost:8000` bằng Chrome hoặc Edge.
4. Nhấn **Dùng ngay / Quick start** và chọn `EPD-4.2-Calender E`.

Không cần sửa tên BLE, pin, protocol hoặc dịch source. Thiết bị vẫn cần đồng bộ thời gian sau khi mất nguồn vì board không có RTC dự phòng độc lập.

## Các màn hình

### Standby

Hiện tự động sau khi cấp nguồn:

- tên `EPD-4.2-Calender E`;
- E-Paper 4.2 inch, 400×300;
- trạng thái Bluetooth;
- năm bước sử dụng cơ bản;
- thông báo không cần sửa code.

### Clock

```text
EPD-4.2-Calender E                         AM 18/06
BLE READY
────────────────────────────────────────────────

                 04:48

──────────       20 / 07 / 2026       ──────────

                 MA NGUON MO THAM KHAO
```

### Calendar

Lịch tháng hỗ trợ nhãn thứ Tiếng Việt hoặc English. Chủ nhật và ngày hiện tại dùng plane đỏ.

## Cập nhật E-Paper

```text
04:40 -> full clean
04:41 -> partial chữ số 1
...
04:49 -> partial chữ số 9
04:50 -> full clean
```

Cửa sổ partial v2.5:

```text
x = 296..351
y = 61..164
```

Firmware không giữ framebuffer 30 KiB trong RAM MCU. Renderer sinh từng dòng 50 byte và stream vào RAM UC8276C.

## Gửi ảnh

- 400×300, hai plane, tổng 30.000 byte;
- RAW hoặc PackBits tự động;
- 17 byte payload mỗi BLE packet;
- ACK theo cửa sổ 16 packet trên nRF51822;
- CRC32 trên dữ liệu sau giải nén;
- không ghi bitmap người dùng vào Flash MCU;
- mất kết nối giữa chừng sẽ abort mà không refresh ảnh lỗi.

## Phần cứng

| Chức năng | GPIO |
|---|---:|
| LED OTA | P0.03, active-low |
| LED lệnh/BLE | P0.04, active-low |
| LED EPD | P0.05, active-low |
| Wakeup/coil | P0.09 |
| MOSI | P0.10 |
| SCLK | P0.11 |
| CS | P0.12 |
| D/C | P0.13 |
| RST | P0.14 |
| BUSY | P0.15 |
| BS | P0.16, LOW |

## Build trên Windows

```powershell
cd "<thu-muc>\EPD-4.2-Calender-E-v2.5.0"
$env:Path="$env:USERPROFILE\.platformio\penv\Scripts;$env:Path"
$SDK="C:\Nordic\nRF5_SDK_12.3.0_d7731ad"

powershell -ExecutionPolicy Bypass `
  -File ".\tools\build.ps1" `
  -SdkPath "$SDK" `
  -Clean
```

File nạp đầy đủ:

```text
.pio\build\nrf51822_qfac_s130\firmware_merged.hex
```

## Test host

```powershell
python tests\run_tests.py
```

Test suite kiểm tra calendar/timekeeper, lunar conversion, CRC32, EPD full/partial, direct stream, PackBits, renderer Standby/Clock và đồng bộ protocol giữa Web với firmware.

## OTA

Web và protocol đã có capability gate cho OTA. `APP_OTA_ENABLED` mặc định bằng `0` cho tới khi bootloader target-aware được nạp và kiểm thử trên board thật. Việc giữ gate này đóng là chủ ý an toàn: application đang hoạt động không được phép tự nhận OTA khi chưa có đường rollback chắc chắn.

Xem `docs/OTA_PLAN.md` và `docs/FLASH_LAYOUT.md`.

## Giấy phép

MIT. Fork, sửa đổi và thương mại hóa đều được phép, miễn giữ thông báo bản quyền và giấy phép.

---

Good firmware is not measured by how many features it has.

It is measured by how long it can evolve without being rewritten.

**Leave the code better than you found it.**

Designed with care.
