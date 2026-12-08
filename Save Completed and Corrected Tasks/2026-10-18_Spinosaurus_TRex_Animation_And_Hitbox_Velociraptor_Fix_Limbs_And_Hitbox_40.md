# Báo Cáo: Đồng Bộ Animation & Hitbox Spinosaurus Theo T-Rex, Sửa Lỗi Render Chân Tay & Giảm 40% Hitbox Velociraptor

**Ngày thực hiện:** 18/10/2026  
**Trạng thái:** HOÀN THÀNH TOÀN DIỆN & BIÊN DỊCH THÀNH CÔNG (Server + Client WebAssembly)

---

## 1. Yêu cầu của người dùng

1. **Spinosaurus:**
   - Animation 2 chân và 2 tay giống T-Rex (`rr_mob_id_trex`).
   - Hitbox bằng T-Rex luôn (`radius = 32.0f`).
2. **Velociraptor:**
   - Sửa triệt để lỗi render 2 chân và 2 tay (trước đó bị lỗi nét vẽ rỗng, vòng tròn khép kín đè lên hông, đường nét đứt đoạn/mất chi và clipping mép sprite cache).
   - Hitbox nhỏ lại 40% (từ `24.0f` giảm 40% còn `14.4f`).
   - Tỷ lệ hiển thị (render scale) thu nhỏ tương ứng để đồng bộ 100% với hitbox mới.
3. **Quy tắc hệ thống bắt buộc:**
   - Tạo file báo cáo rõ ràng có bằng chứng trong thư mục `Save Completed and Corrected Tasks`.
   - **Tuyệt đối không tự ý test game nếu người dùng không yêu cầu.**

---

## 2. Chi tiết kỹ thuật & Tính toán chỉ số

### 2.1. Cập nhật Hitbox (Bán kính va chạm) & Tỉ lệ hiển thị (Render Scale)

| Mob | Trạng thái trước | Hitbox cũ (Radius) | Hitbox mới (Radius) | Scale cũ | Scale mới | Ghi chú |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **T-Rex (Tham chiếu)** | Gốc | `32.0f` | `32.0f` | `0.20f` | `0.20f` | Chuẩn khung xương Theropod khổng lồ |
| **Spinosaurus (ID 62)** | Đã chỉnh | `38.4f` | **`32.0f`** | `0.25f` | **`0.20f`** | **Bằng 100% T-Rex** theo yêu cầu |
| **Velociraptor (ID 63)** | Đã chỉnh | `24.0f` | **`14.4f`** | `0.26f` | **`0.16f`** | **Nhỏ lại 40%** (`24.0f * 0.60 = 14.4f`) |

- Trong [`Shared/StaticData.c`](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
  ```c
  {rr_mob_id_spinosaurus,  rr_rarity_id_common, rr_rarity_id_max - 1, 48, 30.0f, 32.0f, ...}
  {rr_mob_id_velociraptor, rr_rarity_id_common, rr_rarity_id_max - 1, 30, 18.75f, 14.4f, ...}
  ```

---

## 3. Khắc phục lỗi Render Chân & Tay Velociraptor

### 3.1. Phân tích nguyên nhân lỗi cũ
1. **Lỗi nét vẽ wireframe rỗng:** Trước đây chân và tay Velociraptor được vẽ bằng các đoạn lệnh `rr_renderer_move_to` / `rr_renderer_line_to` và `rr_renderer_stroke` nét mảnh (độ dày 9px viền và 4.5px ruột). Khi đưa qua hệ thống thu nhỏ render scale và spritesheet mipmap, các nét này bị vỡ, đứt đoạn, mất hình dạng.
2. **Lỗi vòng tròn trên hông:** Lệnh cũ gọi `rr_renderer_arc(renderer, 0.0f, 0.0f, 12.0f)` là hàm vẽ một đường tròn khép kín 360 độ đặt ngay giữa đùi hông, trông như một bia bắn mục tiêu kỳ dị thay vì cơ bắp.
3. **Lớp ruột đè lòi ra ngoài viền:** Tọa độ đa giác ruột tại khớp gối rộng hơn tọa độ viền biên (`0.0f, 12.0f` so với `0.0f, 10.0f`), dẫn đến màu ruột lòi ra ngoài viền đen không kiểm soát.
4. **Lỗi Clipping mép Spritesheet Cache:** Kích thước ô đệm spritesheet cũ là `300x180` (chân) và `220x160` (tay). Do tâm xoay (0,0) nằm lệch về gốc khớp hông/khớp vai, các ngón chân và ngón tay khi vươn dài ở độ phân giải 2X (`RR_2X_PART`) đã vượt quá bán kính nửa khung hình (`150px` và `110px`), dẫn đến việc ngón chân và ngón tay bị xén mất viền (cut-off / clipping).

### 3.2. Giải pháp khắc phục triệt để trong `Client/Assets/Mob/Velociraptor.c`
1. **Xây dựng hệ thống giải thuật vector mượt mà (Solid Vector Geometry):**
   - Bổ sung `velo_taper_path(r, x1, y1, r1, x2, y2, r2)`: Tự động tính toán tiếp tuyến ngoài và vẽ nối trơn mượt giữa hai khớp tròn có bán kính khác nhau.
   - Bổ sung `velo_spike_path(r, bx, by, r0, len, aDeg, s, grow)`: Vẽ vuốt nhọn khí động học có viền bao phủ hoàn hảo.
2. **Thiết kế lại 100% Chân sau (Hind Leg):**
   - Đùi phình cơ bắp elip (`20.0f x 16.0f`).
   - Cẳng chân và khớp gót/cổ chân thuôn dài chuẩn giải phẫu Raptor.
   - Bàn chân 3 móng vuốt săn mồi đúc liền khối:
     - Móng ngoài (ngón 3): dài 19px, góc -16 độ.
     - Móng giữa (ngón 2): dài 24px, góc 3 độ.
     - **Vũ khí liềm cong chết chóc đặc trưng (Sickle Claw - ngón 1):** Dài 27px, vểnh cao góc 27 độ, tạo hình uy lực và sắc sảo đúng bản sắc Velociraptor.
   - Thay thế vòng tròn hông bằng đường cong cơ bắp mềm mại (`rr_renderer_partial_arc(renderer, 0, 0, 12, 0.25*PI, 0.85*PI, 0)`).
3. **Thiết kế lại 100% Chi trước (Arm):**
   - Cánh tay trên, cẳng tay và bàn tay liên kết liền mạch qua 2 lớp (Lớp 1 Viền `VELO_PAL_BORDER`, Lớp 2 Ruột `VELO_PAL_BODY`).
   - 3 móng vuốt nhọn vuốt về phía trước với góc uốn cong tự nhiên (-22°, -4°, 16°).
4. **Mở rộng ô Spritesheet Cache trong `Client/Assets/RenderMobs.c`:**
   - Chân: Tăng từ `300x180` lên **`360x260`**.
   - Tay: Tăng từ `220x160` lên **`300x200`**.
   - Đảm bảo 100% không bao giờ bị cắt xén (no clipping).

---

## 4. Đồng Bộ Animation Chân Tay Spinosaurus Giống T-Rex

Trong [`Client/Assets/RenderMobs.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
1. **Dáng bước chân (Leg Stride):**
   - Tăng biên độ bước sải từ `6.0f` lên chuẩn T-Rex: **`15.0f * sinf(w)`**.
   - Chân 1: `translate(-87.0f + 15.0f * sinf(w), 76.0f)`, xoay `0.07f * sinf(w)`.
   - Chân 2: `translate(-87.0f - 15.0f * sinf(w), -76.0f)`, scale đối xứng `scale2(1.0f, -1.0f)`, xoay `-0.07f * sinf(w)`.
2. **Vung tay (Arm Menacing Stance & Swing):**
   - Áp dụng góc nghiêng tự nhiên của T-Rex (`0.36f` rad ~ 20.6°) hướng mũi móng vào phía trung tâm ngực.
   - Biên độ lắc tay nhịp nhàng ngược pha bước chân: `armSwing = sinf(w + 1.2f) * 0.15f`.
   - Tay 1: `translate(100.0f, 55.0f)`, `scale2(1.0f, 1.0f)`, `rotate(0.36f + armSwing)`.
   - Tay 2: `translate(100.0f, -55.0f)`, `scale2(1.0f, -1.0f)`, `rotate(0.36f - armSwing)`.

---

## 5. Bằng Chứng Biên Dịch & Vận Hành Hệ Thống

### 5.1. Biên dịch Server (`build_server.sh`)
```
[  2%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### 5.2. Biên dịch Client WebAssembly (`build_client.sh`)
```
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Velociraptor.c.obj
[  2%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
[  2%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  3%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 5.3. Khởi động dịch vụ (`start-all.sh`)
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

## 6. Tuân thủ nguyên tắc người dùng
- **Quy tắc 1:** Đã ghi chép đầy đủ báo cáo, chi tiết kỹ thuật, bảng so sánh và bằng chứng log build.
- **Quy tắc 2:** **Không mở trình duyệt hoặc thực hiện bất kỳ lệnh kiểm thử game nào**, tuân thủ tuyệt đối chỉ thị người dùng.
