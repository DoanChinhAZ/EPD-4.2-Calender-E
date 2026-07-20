# Partial refresh đồng hồ

UC8276C dùng:

```text
PTL    0x90  partial window
PTIN   0x91  enter partial mode
PTOUT  0x92  leave partial mode
DRF    0x12  display refresh
```

Đối với cửa sổ partial, RC1 giữ PTIN trong lúc ghi RAM **và trong lúc chạy waveform**, chỉ gửi PTOUT sau khi BUSY trở về idle. Full-screen vẫn thoát PTIN trước DRF theo chuỗi đã chạy ổn trên board ở v2.3.

## Vùng cập nhật

- Hàng đơn vị phút: x≈288..336, y=62..152.
- Cả hai số phút: x≈230..336, y=62..152.
- Driver tự căn x theo biên byte.

Logic:

- Cùng giờ và cùng hàng chục phút: chỉ cập nhật số hàng đơn vị.
- Hàng chục phút thay đổi: cập nhật cả hai số phút.
- Sang giờ/ngày hoặc đã đủ 12 partial: full refresh.
- Nếu partial lỗi/timeout: tự fallback về full clock.

Web cho chọn 0/5/10/15/30 phút. Vì panel BWR vẫn có thể ghost tùy revision, nên bắt đầu test ở 5 hoặc 10 phút.
