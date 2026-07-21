# Clock partial refresh — v2.5

## Quy tắc

- Đồng hồ phải hiển thị đúng từng phút.
- Mỗi phút không tròn chục chỉ cập nhật chữ số hàng đơn vị phút.
- Phút `00, 10, 20, 30, 40, 50` dùng full clean.
- Đổi giờ hoặc ngày cũng dùng full clean.
- Nếu partial update lỗi, firmware fallback sang full clock render.

## Cửa sổ v2.5

```text
Unit minute digit:
x = 296
width = 56
y = 61
height = 104
```

Cửa sổ nằm đúng byte boundary nên driver không chạm chữ số hàng chục.

## Chuỗi UC8176/UC8276C

```text
PTIN (0x91)
PWR/window (0x90)
DTM1 black (0x10)
DTM2 red   (0x13)
DRF        (0x12)
wait BUSY
PTOUT      (0x92)
```

Renderer vẫn tạo row 50 byte. Driver chỉ stream các byte nằm trong cửa sổ đã căn chỉnh.
