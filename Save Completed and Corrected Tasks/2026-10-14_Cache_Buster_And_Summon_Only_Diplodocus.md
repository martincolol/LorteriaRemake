# Báo Cáo: Khắc Phục Cache Trình Duyệt & Chuyển Diplodocus Sang Chế Độ Chỉ Triệu Hồi (Summon-Only)

**Ngày giờ thực hiện:** 2026-10-14 20:04:00 (UTC+7)  
**Người thực hiện (AI):** Antigravity AI  
**Thư mục lưu trữ:** `Save Completed and Corrected Tasks/`  
**Trạng thái:** ✅ Đã hoàn thành 100%

---

## 1. Vấn đề phát hiện & Yêu cầu giải quyết

1. **Vấn đề cache trình duyệt:**  
   File [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) bị cố định tham số phiên bản cũ `?v=202610120900` từ ngày 12/10. Do đó, dù server đã build xong file `.wasm` mới, trình duyệt vẫn tải lại bản cache WebAssembly cũ từ ngày 12/10 khiến người chơi không thấy mob Diplodocus.
2. **Yêu cầu chế độ xuất hiện của Diplodocus:**  
   Người dùng xác nhận Diplodocus hiện tại **chỉ spawn khi dùng lệnh** (`summon-only`), không spawn tự nhiên tràn lan trên bản đồ.

---

## 2. Chi tiết thực hiện & Bằng chứng

### A. Giải quyết triệt để Cache trình duyệt (Cache-Busting):
1. **Cập nhật `index.html`:**  
   Đã thay đổi tham số phiên bản từ `202610120900` sang phiên bản mới `20261014200316`.
2. **Tự động hóa trong `update-all.sh`:**  
   Bổ sung lệnh tự động cập nhật timestamp phiên bản vào [update-all.sh](file:///d:/Roff.io/biggRoff.ioV2/update-all.sh):
   ```bash
   TS=$(date +%Y%m%d%H%M%S)
   sed -i -E "s/v=[0-9]+/v=${TS}/g" Client/public/index.html
   echo "[Cache-Buster] Da cap nhat version Web thanh: v=${TS}"
   ```
   Từ nay về sau, mỗi lần chạy `./update-all.sh` hoặc click đúp file `UPDATE_VA_RESTART.bat`, phiên bản web sẽ tự động tăng theo giây, đảm bảo trình duyệt người chơi luôn tải ngay code WebAssembly và JavaScript mới nhất mà không bao giờ bị kẹt cache cũ.

### B. Cấu hình Diplodocus thành Summon-Only:
- Trong [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
  Thiết lập hệ số spawn tự nhiên của Diplodocus tại Hell Creek là `0`:
  ```c
  double RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
      ...
      0,    //elasmosaurus
      0,    //diplodocus
  };
  ```
  Mob chỉ xuất hiện khi người chơi dùng lệnh triệu hồi (`/summon Diplodocus <Rarity> <Count>`) hoặc chọn thanh trượt Mob trong Dev Squad Panel.

### C. Build & Restart Game:
- Đã chạy `./update-all.sh` thành công:
  - Biên dịch Server C: `[100%] Built target rrolf-server`.
  - Biên dịch Client Wasm: `[100%] Built target rrolf-client`.
  - Phiên bản cache buster mới: `v=20261014200316`.
  - Game server và web server đã khởi động lại trên cổng `8080`.

---

## 3. Cách triệu hồi Diplodocus trong Game

1. Vào web game: **`http://localhost:8080`**.
2. Với tài khoản Dev của bạn, mở khung chat và gõ lệnh để triệu hồi Diplodocus:
   - `/summon Diplodocus Common 1`
   - `/summon Diplodocus Rare 1`
   - `/summon Diplodocus Ultra 1`
   - `/summon Diplodocus Super 1`
3. Hoặc nhấn phím mở **Dev Squad Panel** (nút Dev trên màn hình) và kéo thanh trượt mob đến **Diplodocus** rồi bấm nút **Summon Mob**.
