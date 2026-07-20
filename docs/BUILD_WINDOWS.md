# Build và nạp trên Windows

## 1. Cài công cụ

- Visual Studio Code.
- PlatformIO IDE extension.
- Python 3.
- Driver ST-Link.

PlatformIO tự cài GCC ARM và OpenOCD khi chạy lần đầu.

## 2. SDK bắt buộc

Dùng đúng `nRF5 SDK 12.3.0` và `S130 2.0.1` nằm trong SDK.

Kiểm tra các file:

```text
components\toolchain\gcc\gcc_startup_nrf51.S
components\toolchain\gcc\nrf5x_common.ld
components\softdevice\s130\hex\s130_nrf51_2.0.1_softdevice.hex
```

## 3. Build

```powershell
cd <thu-muc-project>
.\tools\build.ps1 -SdkPath 'C:\Nordic\nRF5_SDK_12.3.0_d7731ad' -Clean
```

Script tự đặt `NRF5_SDK_PATH`, chạy preflight và build. Lệnh tương đương thủ công:

```powershell
$env:NRF5_SDK_PATH = 'C:\Nordic\nRF5_SDK_12.3.0_d7731ad'
python tools\preflight.py --sdk $env:NRF5_SDK_PATH
pio run
```

Không thêm `framework = cmsis`, `arduino` hoặc `zephyr` vào `platformio.ini`.
Project dùng builder bare-metal của PlatformIO và startup/linker của SDK 12.3.

## 4. Nạp

Đấu ST-Link:

| ST-Link | Board |
|---|---|
| SWDIO | SWDIO |
| SWCLK | SWCLK |
| GND | GND |
| VTref/3.3V sense | 3.3V |
| NRST | RESET nếu có |

Sau đó:

```powershell
.\tools\build.ps1 -SdkPath 'C:\Nordic\nRF5_SDK_12.3.0_d7731ad' -Flash
```

Hoặc khi biến môi trường SDK đã được đặt:

```powershell
pio run -t upload
```

Script dùng OpenOCD:

```text
interface/stlink.cfg
transport select hla_swd
target/nrf51.cfg
adapter speed 1000
nrf51 mass_erase
program firmware_merged.hex verify reset
```

## 5. Khi build lỗi

- `NRF5_SDK_PATH is not set`: đặt biến môi trường trong đúng cửa sổ PowerShell.
- `missing ...`: đường dẫn đang trỏ sai SDK hoặc SDK giải nén thiếu.
- `Application HEX escapes reserved app region`: code vượt vùng application; không được ghi đè image slot.
- `HEX overlap conflict`: linker app sai địa chỉ hoặc dùng sai SoftDevice.
- ST-Link không thấy chip: kiểm tra nguồn 3.3 V, GND chung, SWDIO/SWCLK và firmware ST-Link.
