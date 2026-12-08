# Báo Cáo: Hoàn Thiện Thân Nguyên Khối Liền Mạch 100% Cho Elasmosaurus & Mosasaurus & Khắc Phục Lỗi Xếp Nếp Thân

**Ngày thực hiện:** 18/10/2026  
**Mục tiêu:** 
1. Thực hiện theo quyết định dứt khoát của người dùng (*"thôi animation đuôi ko cần đâu"*). Hủy bỏ hoàn toàn việc phân cắt thân (khớp cổ và khớp đuôi), quy tụ toàn bộ thân hình của **Elasmosaurus (ID 49)** và **Mosasaurus (ID 53)** về dạng **nguyên khối liền mạch 100% (1-piece solid body)** từ chóp mõm đến đỉnh chóp đuôi. Toàn bộ hiệu ứng bơi lội trong môi trường nước được tái hiện chân thực, uyển chuyển độc quyền thông qua **4 mái chèo (flippers)** đập nhịp độc lập.
2. Khắc phục triệt để lỗi thân Elasmosaurus bị biến dạng thành các dải lụa chéo gấp khúc / răng cưa (như trên ảnh người dùng gửi).

---

## 1. Nguyên Nhân Sự Cố "Thân Gấp Khúc / Xếp Nếp" & Cách Khắc Phục

### 1.1. Phân Tích Hình Ảnh Của Người Dùng
- Trên ảnh chụp màn hình thực tế, Elasmosaurus xuất hiện trong trạng thái thân bị cắt thành nhiều lát chéo hình tam giác uốn lượn xiên vẹo (hiệu ứng accordion/ribboning), đầu và mắt bị kéo lệch, các vằn lưng biến dạng khổng lồ.

### 1.2. Nguyên Nhân Kỹ Thuật (Root Cause)
1. **Lỗi công thức tính tọa độ Bézier trong hàm `add_bezier_segment` ([Elasmosaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Elasmosaurus.c#L62)):**
   ```c
   // Code lỗi cũ:
   float px = u3 * x0 + 3.0f * u2 * t * x1 + 3.0f * u * t2 * x2 + t3 * x3;
   float py = u3 * y0 + 3.0f * u2 * t * y1 + 3.0f * u * t2 * y2 + t3 * x3; // <-- LỖI: t3 * x3 thay vì t3 * y3!
   ```
   - Tọa độ $x_3$ là điểm mút $X$ của mỗi phân đoạn (có giá trị từ $+581$ đến $-432$). Do bị gõ nhầm thành `x3` trong công thức tính `py`, ở cuối mỗi đoạn cong, tọa độ $Y$ bị phóng đại vọt lên hàng trăm pixel theo trục $X$.
   - Điều này làm bảng tra cứu bề rộng nửa thân `s_half_w` tính sai từ $22\text{px}$ vọt lên $200\text{px} \sim 260\text{px}$, khiến các dải trăng khuyết hoa văn (crescents) nở to khổng lồ chém ngang dọc toàn bộ cơ thể.
2. **Đường viền thân chưa dùng Native Bézier:**
   - Phiên bản trước dùng mảng rời rạc `s_outline_pts` với các đoạn thẳng nối thô sơ.

### 1.3. Khắc Phục Triệt Để
1. Sửa chuẩn xác công thức tọa độ Bézier:
   ```c
   float px = u3 * x0 + 3.0f * u2 * t * x1 + 3.0f * u * t2 * x2 + t3 * x3;
   float py = u3 * y0 + 3.0f * u2 * t * y1 + 3.0f * u * t2 * y2 + t3 * y3;
   ```
2. Chuyển hàm `elasmo_full_body_path` sang gọi trực tiếp `rr_renderer_bezier_curve_to` phần cứng (Hardware-accelerated cubic Bézier), chuẩn xác 100% theo bản mẫu gốc vector [Elasmosaurus.html](file:///d:/Roff.io/biggRoff.ioV2/NewMob(Late)/Elasmosaurus.html).
3. Bảng `s_half_w` trả về bề rộng chuẩn: ngực $99\text{px}$, cổ $21\text{px}$, đuôi $22\text{px}$, 39 trăng khuyết vằn lưng thuôn vuốt nhỏ dần về 0 hoàn hảo.

---

## 2. Chi Tiết Thay Đổi Mã Nguồn

### 2.1. [Elasmosaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Elasmosaurus.c) (ID 49)
- **Tâm toàn thân:** `ELASMO_FULL_MID = 75.0f`.
- **Biên dạng thân:** Trải dài từ mõm $x = 581.0f$ đến chóp đuôi $x = -432.0f$, trong tọa độ cục bộ nằm cân bằng từ $x' \in [-507.0f, +506.0f]$.
- **Hoa văn:** Hàm `elasmo_draw_crescents_range` chạy dọc toàn thân từ $x = 460.0f$ đến $x = -415.0f$ liền mạch, bị clip bên trong đường viền thân chính và stroke ngược 20px với màu thân để tạo khoảng cách biên hoàn hảo.
- **Mắt vàng Florr.io:** Được vẽ ngay trên thân tại vị trí mõm $x = 513.0f - 75.0f = 438.0f$, $y = \pm 11.0f$.
- **Khử bỏ hoàn toàn:** `rr_elasmosaurus_tail_draw` và `rr_elasmosaurus_neck_draw` được giữ lại dưới dạng hàm rỗng (dummy) để duy trì tính tương thích linking.

### 2.2. [Mosasaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Mosasaurus.c) (ID 53)
- **Tâm toàn thân:** `MOSA_FULL_MID = -110.0f`.
- **Biên dạng thân (`draw_mosa_full_body_path`):**
  - Mạn trên: Xuất phát từ chóp mõm ($x = 480 + 110 = 590$), qua 8 đoạn Bézier `SEGS` về khớp chậu ($x = -240 + 110 = -130$), nối tiếp mượt mà vào mảng `s_tail` chạy thẳng về chóp đuôi ($x = -700 + 110 = -590$).
  - Mạn dưới: Đảo ngược từ chóp đuôi về khớp chậu và quay về chóp mõm, tạo thành một đường bao kín 100% duy nhất.
- **Hoa văn sống lưng toàn thân (`draw_mosa_full_dorsal_pattern`):**
  - Dải sóng sin: $h = sp\_w \times 0.5 \times \sqrt{head \times tail} \times (1 + 0.14 \sin(d \cdot 2\pi / 46))$, vuốt nhọn tự nhiên cả ở đầu mõm và đỉnh đuôi.
  - Chuỗi đốm tròn sẫm màu: Chạy liên tục từ $d = 30.0f$ đến $d = D\_END - 40.0f$, không bị đứt đoạn bởi bất kỳ khớp nối nào.
- **Vây đuôi cá mập:** 2 tam giác vây được dịch chuyển $+110.0f$ và gắn trực tiếp vào hai bên sống đuôi.
- **Khử bỏ hoàn toàn:** `rr_mosasaurus_tail_draw` trở thành hàm rỗng `(void)renderer;`.

### 2.3. [RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c)
- **Trường hợp Elasmosaurus (`case rr_mob_id_elasmosaurus`):**
  - Vẽ 2 mái chèo sau (pos 1) với góc xoay đập nước $-0.401f \pm flapR$.
  - Vẽ 2 mái chèo trước (pos 0) với góc xoay đập nước $-0.337f \pm flapF$.
  - Vẽ thân nguyên khối hoàn chỉnh (pos 3) tại `translate(75.0f, 0.0f)` đè lên gốc 4 mái chèo.
  - Loại bỏ hoàn toàn khối xoay đuôi `tailSway` và `render_sprite_2x(renderer, id, 2, flags)`.
- **Trường hợp Mosasaurus (`case rr_mob_id_mosasaurus`):**
  - Vẽ 2 mái chèo trước (pos 0) tại $x = 115.0f$, $y = \pm 62.0f$ với góc đập $0.78f \pm flapF$.
  - Vẽ 2 mái chèo sau (pos 1) tại $x = -175.0f$, $y = \pm 50.0f$ với góc đập $0.70f \pm flapR$.
  - Vẽ thân nguyên khối hoàn chỉnh (pos 3) tại `translate(-90.0f, 0.0f)` (vì $20.0f + MOSA\_FULL\_MID = 20 - 110 = -90$).
  - Loại bỏ hoàn toàn khối xoay đuôi `tailSway` và `render_sprite_2x(renderer, id, 2, flags)`.
- **Cấu hình Spritesheet Cache 2X (`rr_renderer_spritesheet_init`):**
  - **Elasmosaurus (Mob 49):**
    - Pos 0 (Front flipper): $600 \times 1700$
    - Pos 1 (Rear flipper): $600 \times 1700$
    - Pos 2 (Tail dummy): $100 \times 100$
    - Pos 3 (Solid full body): $2200 \times 520$
    - Pos 4 (Neck dummy): $100 \times 100$
  - **Mosasaurus (Mob 53):**
    - Pos 0 (Front flipper): $300 \times 900$
    - Pos 1 (Rear flipper): $260 \times 700$
    - Pos 2 (Tail dummy): $100 \times 100$
    - Pos 3 (Solid full body): $2500 \times 580$

---

## 3. Bằng Chứng Biên Dịch & Triển Khai (Verification Evidence)

### 3.1. Client Compilation (`./build_client.sh`)
```text
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Elasmosaurus.c.obj
emcc: warning: linker flag ignored during compilation: '--closure=1' [-Wunused-command-line-argument]
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 3.2. Server Compilation & Running
```text
rrolf-server PID 3633 running on port 1234
python3 http.server running on port 8080
connected to api server
```

### 3.3. Cache-Busting & Web Server
- Đã nâng version tag cache-busting trong cả `Client/public/index.html` và `public/index.html` lên:
  - `rrolf-client.js?v=20261018164600`
  - `rrolf-client.wasm?v=20261018164600`
- Sao chép toàn bộ bản build mới nhất sang `Client/public/` và `public/`.
- Tuân thủ tuyệt đối quy tắc: **Không tự ý mở trình duyệt test game.**
