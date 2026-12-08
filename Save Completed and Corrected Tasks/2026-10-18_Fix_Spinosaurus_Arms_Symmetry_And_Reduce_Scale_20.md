# Báo Cáo: Sửa Lỗi Bất Đối Xứng Hai Tay & Giảm 20% Tỷ Lệ Render Spinosaurus

**Ngày thực hiện:** 18/10/2026  
**Trạng thái:** HOÀN THÀNH TOÀN DIỆN & BIÊN DỊCH THÀNH CÔNG (Client WebAssembly)

---

## 1. Yêu cầu của người dùng

1. **Sửa lại 2 tay của Spinosaurus:** Hai tay trước đó bị lệch, không giống nhau (bất đối xứng góc xoay).
2. **Giảm tỷ lệ hiển thị (render scale) của Spinosaurus nhỏ lại 20%:** Từ `0.20f` giảm 20% còn `0.16f`.
3. **Quy tắc bắt buộc:**
   - Tự tạo file báo cáo việc đã làm có bằng chứng trong folder `Save Completed and Corrected Tasks`.
   - **Tuyệt đối không tự ý test game nếu người dùng không yêu cầu.**

---

## 2. Nguyên nhân kỹ thuật & Giải pháp khắc phục

### 2.1. Phân tích nguyên nhân lỗi bất đối xứng 2 tay
- Trước đó, khi đồng bộ animation theo T-Rex, code đã áp dụng góc xoay tĩnh `0.36f` (~20.6°):
  - Tay 1: `rr_renderer_rotate(renderer, 0.36f + armSwing);`
  - Tay 2: `rr_renderer_scale2(renderer, 1.0f, -1.0f); rr_renderer_rotate(renderer, 0.36f - armSwing);`
- **Vấn đề toán học ma trận biến đổi:**
  - `rr_spinosaurus_arm_draw` trong [`Client/Assets/Mob/Spinosaurus.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Spinosaurus.c) đã được thiết kế sẵn góc gập tự nhiên của Spinosaurus (`elbow_y = 2.72f`, `wrist_y = -3.09f`, cẳng tay hướng vào trong -14°).
  - Khi áp dụng góc xoay `+0.36f` vào Tay 1, cánh tay 1 bị xoay theo chiều kim đồng hồ (+20.6°) khiến cẳng tay duỗi thẳng/chĩa ra ngoài.
  - Trong khi đó ở Tay 2, do đã bị lật trục $y \to -y$ qua `scale2(1.0f, -1.0f)`, phép xoay `+0.36f` trong không gian đối xứng lại tương đương với xoay ngược chiều kim đồng hồ (-20.6°) trong không gian thực, khiến Tay 2 bị gập sâu bất thường vào sát thân sườn.
  - Kết quả: **Một tay thì duỗi ra ngoài, một tay thì gập sát vào sườn**, hai tay hoàn toàn không giống nhau.

### 2.2. Giải pháp đối xứng tuyệt đối 100% (Bilateral Symmetry)
- Trong [`Client/Assets/RenderMobs.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
  - Loại bỏ hoàn toàn góc lệch tĩnh `0.36f`.
  - Giữ lại thuần túy góc vung tự nhiên `armSwing = sinf(w + 1.2f) * 0.12f`:
    - **Tay 1 (Bên phải):**
      ```c
      rr_renderer_translate(renderer, 100.0f, 55.0f);
      rr_renderer_scale2(renderer, 1.0f, 1.0f);
      rr_renderer_rotate(renderer, armSwing);
      ```
    - **Tay 2 (Bên trái):**
      ```c
      rr_renderer_translate(renderer, 100.0f, -55.0f);
      rr_renderer_scale2(renderer, 1.0f, -1.0f);
      rr_renderer_rotate(renderer, -armSwing);
      ```
  - **Chứng minh đối xứng:**
    - Khi đứng yên (`armSwing = 0`): Mọi điểm $(x, y)$ trên Tay 1 nằm tại $(100 + x, 55 + y)$, và trên Tay 2 nằm tại $(100 + x, -55 - y)$ qua trục đối xứng $y = 0$. Hai tay đối xứng gương tuyệt đối 100% về độ dài, góc gập khuỷu tay và 3 móng vuốt.
    - Khi di chuyển (`armSwing != 0`): Hai tay vung nhịp nhàng ngược pha nhau qua trục đối xứng, tạo dáng bước đi sống động tự nhiên.

---

## 3. Giảm 20% Tỷ Lệ Render Spinosaurus

- Tỷ lệ cũ: `scale = 0.20f`
- Tỷ lệ mới: `0.20f * (1 - 0.20) = 0.20f * 0.80 =` **`0.16f`**
- Cập nhật trong [`Client/Assets/RenderMobs.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
  ```c
  case rr_mob_id_spinosaurus:
      rr_renderer_scale(renderer, 0.16f);
  ```
- Kết quả: Kích thước Spinosaurus thon gọn hơn 20%, cân đối hoàn hảo với hitbox bán kính `32.0f`.

---

## 4. Bằng Chứng Biên Dịch & Khởi Động Dịch Vụ

### 4.1. Biên dịch Client WebAssembly (`build_client.sh`)
```
[  0%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Spinosaurus.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 4.2. Khởi động lại dịch vụ (`start-all.sh`)
```
Starting master server...
Starting game server (with auto-restart watchdog)...
Starting web server on port 8080...
Ports:
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   
LISTEN 0      4096             [::]:1234          [::]:*   
LISTEN 0      511                 *:55554            *:*   

Access:
  Local:   http://localhost:8080
  Public:  https://lorteria.tail94d283.ts.net/
Logs: /tmp/master.log /tmp/rrolf-server.log /tmp/http8080.log
```

---

## 5. Tuân thủ nguyên tắc
- Báo cáo rõ ràng có bằng chứng được lưu tại `Save Completed and Corrected Tasks/`.
- Không thực hiện bất kỳ hành vi test game nào trong trình duyệt.
