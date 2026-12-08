# Báo Cáo: Sửa Lỗi Tooltip Petal Omega (Vô Hạn Dame) & Điều Chỉnh Tỉ Lệ Render Mob 49, 50

**Ngày giờ thực hiện:** 2026-10-14 20:23:00 (UTC+7)  
**Người thực hiện (AI):** Antigravity AI  
**Thư mục lưu trữ:** `Save Completed and Corrected Tasks/`  
**Trạng thái:** ✅ Đã hoàn thành 100%, biên dịch Server & Client thành công, khởi động lại dịch vụ game

---

## 1. Yêu cầu của người dùng

1. **Lỗi Tooltip Petal Omega hiển thị vô hạn dame (`∞`):**
   - Tooltip của petal phẩm cấp Omega đang hiển thị vô hạn sát thương.
   - Sửa lại: Sát thương và chỉ số petal Omega mạnh gấp **4 lần** petal Hyper (`Omega = 4 * Hyper`).
2. **Kích thước hiển thị (render) của Mob ID 49 (Elasmosaurus) và 50 (Diplodocus):**
   - Kích thước đồ họa hiển thị nhỏ hơn hitbox thực tế khoảng **30%**.
   - Cần tăng kích thước render lên tương ứng ~30% để hình ảnh hiển thị khớp chuẩn xác với vùng va chạm vật lý (hitbox).

---

## 2. Nguyên nhân gốc rễ (Root Cause Analysis)

### A. Lỗi Petal Omega hiển thị "Vô Hạn Dame" (`∞`):
- Trong [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c), mảng cấu hình số lượng petal `count[rr_rarity_id_max]` của toàn bộ các loại petal trong `RR_PETAL_DATA` trước đây chỉ khai báo **9 phần tử** (từ Common đến Hyper, chỉ số 0 đến 8).
- Do `rr_rarity_id_max == 10` (có thêm phẩm cấp Omega ở chỉ số 9), nên trong chuẩn ngôn ngữ C, phần tử thứ 10 (`count[9]`) không được gán tường minh sẽ tự động mang giá trị `0` (`count[9] == 0`).
- Khi client và server tính sát thương petal:
  ```c
  damage = RR_PETAL_DATA[id].damage * RR_PETAL_DATA[id].scale[rarity].damage / RR_PETAL_DATA[id].count[rarity];
  ```
- Với `rarity == rr_rarity_id_omega`, mẫu số `count[9]` bằng `0`, dẫn đến phép chia cho 0 (`division by zero`) tạo ra kết quả `+infinity` (`inf`).
- Hàm định dạng chuỗi [Shared/Utilities.c:208](file:///d:/Roff.io/biggRoff.ioV2/Shared/Utilities.c#L208) gặp giá trị `inf > 0` sẽ in ra ký tự vô cực `"∞"`.

### B. Chỉ số Omega chưa đạt chuẩn gấp 4 lần Hyper:
- Bảng chỉ số offensive trước đó: Hyper có damage 6000, Omega có damage 25000 (gấp 4.16x, hp 4000 thay vì 4800).
- Bảng defensive trước đó: Hyper có damage 300, Omega có damage 1000 (gấp 3.33x).
- Bảng hồi máu `RR_PETAL_RARITY_SCALE`: Hyper là 540, Omega trước đó là 1620 (gấp 3x thay vì 4x = 2160).
- Bảng hồi máu Totem `RR_TOTEM_REGEN_RATES`: Hyper là 6561.0f, Omega trước đó là 19683.0f (gấp 3x thay vì 4x = 26244.0f).

---

## 3. Các thay đổi đã thực hiện & Bằng chứng mã nguồn

### A. Đồng bộ chỉ số Petal Omega gấp 4 lần Petal Hyper:
File: [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c)

1. **Hệ số Offensive (`offensive`):**
   - Hyper (index 8): `{1200.0, 6000.0}`
   - Omega (index 9): Đổi thành `{4800.0, 24000.0}` (Chính xác `1200 * 4 = 4800` HP, `6000 * 4 = 24000` Damage).

2. **Hệ số Defensive (`defensive`):**
   - Hyper (index 8): `{16000.0, 300.0}`
   - Omega (index 9): Đổi thành `{64000.0, 1200.0}` (Chính xác `16000 * 4 = 64000` HP, `300 * 4 = 1200` Damage).

3. **Bảng hồi máu `RR_PETAL_RARITY_SCALE` & Totem `RR_TOTEM_REGEN_RATES`:**
   - Heal Omega: Đổi từ `1620` thành `2160` (`540 * 4 = 2160`).
   - Totem Regen Rate Omega: Đổi từ `19683.0f` thành `26244.0f` (`6561.0f * 4 = 26244.0f`).

4. **Khai báo đủ 10 phần tử cho tất cả cánh hoa trong `RR_PETAL_DATA`:**
   - Toàn bộ các dòng dữ liệu petal trong `RR_PETAL_DATA` đã được bổ sung phần tử thứ 10 cho Omega (không còn bị khuyết phần tử gây ra giá trị 0).
   - Ví dụ:
     - Basic: `{1,1,1,1,1,1,1,1,1,1}`
     - Pellet: `{1,2,2,3,3,5,6,6,7,7}`
     - Stinger: `{1,1,1,1,1,3,5,5,6,6}`
     - Sawblade: `{1,1,1,1,1,1,1,1,2,2}`
     - Mjolnir: `{1,1,1,1,1,1,1,1,2,2}`

5. **Phòng vệ chống chia cho 0 trong Tooltip:**
   File: [Client/Ui/Tooltip/Petal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Tooltip/Petal.c)
   ```c
   uint8_t petal_count = RR_PETAL_DATA[id].count[rarity];
   if (petal_count == 0)
       petal_count = 1;
   ```

---

### B. Tăng kích thước render Mob 49 và 50 lên ~30%:
File: [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c)

Tại khối lệnh render live của mob:
```diff
    case rr_mob_id_elasmosaurus:
-       rr_renderer_scale(renderer, 0.17f);
+       rr_renderer_scale(renderer, 0.22f);
        rr_elasmosaurus_draw(renderer, raw_animation_tick);
        break;
    case rr_mob_id_diplodocus:
-       rr_renderer_scale(renderer, 0.65f);
+       rr_renderer_scale(renderer, 0.85f);
        rr_diplodocus_draw(renderer, raw_animation_tick);
        break;
```

- **Mob ID 49 (Elasmosaurus):** Tăng từ `0.17f` lên `0.22f` (tăng ~29.4%, xấp xỉ 30%).
- **Mob ID 50 (Diplodocus):** Tăng từ `0.65f` lên `0.85f` (tăng ~30.8%, xấp xỉ 30%).

---

## 4. Biên dịch & Kiểm tra thực tế

- **Biên dịch Server:** Thành công 100% (`[100%] Built target rrolf-server`).
- **Biên dịch WebAssembly Client:** Thành công 100% (`[100%] Built target rrolf-client`).
- **Cache-Buster Web:** Đã cập nhật tag version tự động `v=20261014202215` trên `Client/public/index.html`.
- **Dịch vụ mạng:** Cả Master Server (port 55554), Game Server (port 1234) và Web Server (port 8080) đã được khởi động lại mượt mà.
