# EPD42 Desk Calendar v2.4.0 RC1

Firmware và Web Bluetooth cho màn E-Paper 4.2 inch 400×300 đen/đỏ/trắng, driver UC8276C/UC8176-compatible.

Bản này ưu tiên board đã mod **nRF51822 QFAC — 256 KiB Flash, 32 KiB RAM**. Source đã tách profile để sau này thêm nRF51802 16 KiB mà không phải viết lại protocol, Web hoặc driver EPD.

## Thay đổi chính so với v2.3

- Hiệu ứng khởi động ba LED P0.03 → P0.04 → P0.05 chạy khoảng 1 giây.
- Ba LED có nhiệm vụ riêng:
  - P0.03: dành cho OTA/DFU.
  - P0.04: nháy khi nhận lệnh, báo trạng thái BLE.
  - P0.05: sáng khi đang truyền dữ liệu hoặc refresh EPD.
- Ảnh được stream trực tiếp từ Web qua BLE vào RAM của UC8276C; **không lưu ảnh người dùng vào Flash MCU**.
- Packet ảnh dùng Write Without Response, 17 byte payload/gói, cửa sổ 16 gói trên profile nRF51822.
- Web tự thử PackBits và chỉ gửi bản nén khi nhỏ hơn RAW; firmware giải nén trực tiếp vào EPD, không cần framebuffer.
- CRC32 toàn ảnh; chỉ refresh khi đã nhận đủ 30.000 byte và CRC đúng.
- Nếu BLE đứt giữa chừng, firmware hủy stream mà không phát lệnh refresh; hình cũ trên E-Paper vẫn giữ nguyên.
- Dithering Web mới phân biệt tốt hơn đỏ sáng, đỏ đậm và xám bằng pattern đỏ/trắng, đỏ/đen và đen/trắng.
- Đồng hồ mặc định cập nhật mỗi 5 phút, local refresh vùng hàng đơn vị hoặc cả hai chữ số phút; full refresh định kỳ sau 12 lần partial để giảm ghosting.
- RTC chỉ đánh thức CPU ở mốc phút thay vì mỗi giây.
- BLE advertising tự dừng sau 60 giây; P0.09 có thể mở lại advertising.
- Có nút System OFF trên Web dành cho ảnh tĩnh. E-Paper vẫn giữ ảnh khi MCU ngủ sâu.
- Protocol v4 có Device Info để Web đọc profile, RAM, Flash, chunk và capability.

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
| BS | P0.16, giữ LOW |

P0.09 luôn là input, không bị dùng làm nguồn/enable EPD. `PIN_EPD_EN` mặc định không sử dụng.

## Build trên Windows

```powershell
cd "<thu-muc>\epd42-nrf51822-v2.4.0-rc1"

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

Nạp bằng ST-Link:

```powershell
powershell -ExecutionPolicy Bypass `
  -File ".\tools\build.ps1" `
  -SdkPath "$SDK" `
  -Flash
```

## Mở Web Bluetooth

```powershell
python tools\serve_web.py
```

Mở `http://localhost:8000` bằng Chrome/Edge. **Phải dùng Web trong gói v2.4 cùng firmware**, vì protocol đã đổi từ v3 sang v4.

Trình tự test đề xuất:

1. Cấp nguồn: ba LED chạy qua lại khoảng 1 giây.
2. Kết nối `EPD42-CALENDAR`; Web phải báo `nRF51822`, RAM 32 KiB.
3. Đồng bộ giờ và hiện đồng hồ.
4. Chọn tự cập nhật 5 hoặc 10 phút để test partial refresh.
5. Chọn ảnh, dùng Floyd/Atkinson/Bayer rồi bấm stream trực tiếp.
6. Thử System OFF; dùng coil P0.09 hoặc reset/cấp nguồn lại để thức.

## OTA

Nút OTA và target profile đã được đặt sẵn trong Web/protocol nhưng **OTA chưa được bật ở RC1**. Firmware trả `UNSUPPORTED` để tránh ghi nhầm Flash khi chưa có bootloader rollback an toàn.

Để OTA hoạt động cần một lần nạp ST-Link cuối cùng nhằm cài bootloader. Sau đó Web sẽ gửi application image có target ID; bootloader của nRF51822 chỉ nhận image nRF51822 hoặc universal. Phần này dự kiến ở nhánh tiếp theo.

## Bitmap trực tiếp

Ảnh sau giải nén luôn là 30.000 byte:

```text
0..14999       black plane
15000..29999   red plane
```

Web chọn tự động giữa `RAW` và `PackBits`. CRC32 được tính trên 30.000 byte đã giải nén; dữ liệu được giải nén theo dòng và ghi thẳng vào RAM UC8276C. Hai plane active-low: bit `0` tạo màu tương ứng, bit `1` không tô màu.

## Test host

```powershell
python tests\run_tests.py
```

SDK Nordic không được đóng trong ZIP. Build ARM thật phải chạy trên máy có nRF5 SDK 12.3.0.
