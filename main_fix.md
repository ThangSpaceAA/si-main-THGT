# Main STM32F407 — Sửa lỗi lưu cấu hình Card

| Đã sửa | Vị trí trong src/main.cpp |
|---|---|
| Xếp hàng CMD27 để lệnh sau không ghi đè slot đang xử lý. | [receive() · dòng 1607](src/main.cpp#L1607) |
| Sửa lệch slot. Với CM4 gửi đủ 8 slot, đổi 0–7 thành 1–8. Lệnh gửi từng slot 1–8 giữ nguyên. Không đổi số pha. | [receive() · dòng 1638](src/main.cpp#L1638) |
| Sửa lỗi kẹt CS1. Giữ đúng CS khi chờ CMD5, nhả toàn bộ CS khi xong, sai pha hoặc hết hạn. | [process() · dòng 1705](src/main.cpp#L1705), [finish() · dòng 1677](src/main.cpp#L1677) |
| Chỉ cập nhật khe xác nhận đúng pha. Ghi Flash khi xử lý hết hàng đợi. | [finish() · dòng 1689](src/main.cpp#L1689), [ghi Flash · dòng 578](src/main.cpp#L578) |
