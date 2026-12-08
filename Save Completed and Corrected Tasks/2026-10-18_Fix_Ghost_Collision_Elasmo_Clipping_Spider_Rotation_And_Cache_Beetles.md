# Báo Cáo Kỹ Thuật: Sửa Lỗi Va Chạm Ghost, Đo Đạc Kích Thước Bộ Phận Elasmosaurus, Sửa Lỗi Xoay Miệng/Chân Spider, Tối Ưu Render Cache Beetle Mummy & King

**Ngày thực hiện:** 18/10/2026  
**Thư mục lưu trữ:** `Save Completed and Corrected Tasks/`  
**Tuân thủ quy định:**
1. Tạo file báo cáo rõ ràng có đầy đủ bằng chứng kỹ thuật trong `Save Completed and Corrected Tasks/`.
2. Không test game trên trình duyệt vì người dùng không yêu cầu.
3. Không can thiệp mob Jack (ID 58).

---

## 1. Phân Tích & Nguyên Nhân Kỹ Thuật

### 1.1 Lỗi Ghost đi xuyên qua Ghost khác
- **Hiện tượng:** Mob Ghost (ID 56) đi xuyên qua các mob Ghost khác.
- **Nguyên nhân:** Trong [Server/System/CollisionResolution.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/CollisionResolution.c) (dòng 40-49), nhánh kiểm tra mob Ghost trước đây chỉ kiểm tra:
  ```c
  if (rr_simulation_has_flower(this, b) || rr_simulation_has_mob(this, b)) return 0;
  ```
  Khi thực thể `b` cũng là một mob Ghost, biểu thức `rr_simulation_has_mob(this, b)` trả về `true` và hàm return `0` ngay lập tức, khiến Ghost đi xuyên qua nhau.
- **Giải pháp:** Bổ sung điều kiện `&& rr_simulation_get_mob(this, other)->id != rr_mob_id_ghost`. Nhờ đó, Ghost vẫn đi xuyên qua hoa và các mob thường, nhưng khi chạm phải mob Ghost khác thì sẽ va chạm vật lý đẩy nhau theo đúng quy tắc.

---

### 1.2 Lỗi cắt cụt vây và mõm của Elasmosaurus (Mob ID 49) & Mosasaurus (Mob ID 53)
- **Hiện tượng:** Hình ảnh người dùng chụp cho thấy Elasmosaurus bị cắt ngang phẳng lì ở chóp đầu và cả 4 vây bơi.
- **Đo đạc tọa độ thực tế trong [Elasmosaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Elasmosaurus.c):**
  1. **Vây trước (`frontFlipperPath`):** Gốc vây tại `(0, 0)`, vây trải dài về phía $Y$ dương từ $y = 0$ đến $y = 356.0f$, $X \in [-85.0f, +54.0f]$.
     - Khi bake ở độ phân giải 2x, tọa độ cực đại $Y = 356 \times 2 = 712\text{ px}$.
     - Do hệ thống spritesheet đặt gốc tọa độ `(0, 0)` tại **chính giữa canvas** `(W/2, H/2)`, với chiều cao cũ là $600\text{ px}$, nửa chiều cao chỉ có $300\text{ px}$.
     - Do đó, bất kỳ phần nào có $Y > 300\text{ px}$ (tương đương $y > 150$ ở tỷ lệ 1x) đều bị cắt cụt một nửa!
  2. **Vây sau (`rearFlipperPath`):** Gốc vây tại `(0, 0)`, vây trải dài đến $y = 371.0f$ ($742\text{ px}$ ở 2x). Chiều cao cũ $600\text{ px}$ cũng làm vây bị cắt cụt tương tự.
  3. **Thân và Mõm (`bodyPath`):** Chóp mõm nằm tại $x = 581.0f$, với độ dày viền $9.5f \implies x \approx 586.0f$.
     - Ở tỷ lệ 2x, khoảng cách từ tâm đến chóp mõm là $586 \times 2 = 1172\text{ px}$.
     - Chiều rộng canvas cũ là $2200\text{ px}$, nửa chiều rộng chỉ có $1100\text{ px}$.
     - Do $1172 > 1100$, chóp mõm bị tràn ra ngoài canvas $72\text{ px}$ và bị cắt cụt một đường thẳng phẳng!
- **Giải pháp:**
  - Vây trước & Vây sau Elasmosaurus: Đổi kích thước canvas từ `320, 600` thành `600, 1700` (đảm bảo $H/2 = 850 > 742$, có dư $108\text{ px}$ lề an toàn).
  - Thân & Cổ & Đầu Elasmosaurus: Đổi kích thước canvas từ `2200, 480` thành `2800, 700` (đảm bảo $W/2 = 1400 > 1172$, lề an toàn $228\text{ px}$, $H/2 = 350 > 216$).
  - Đồng thời đo đạc và nâng cấp luôn vây Mosasaurus: Vây trước `300, 900`, Vây sau `260, 700`, Thân `2600, 720`.

---

### 1.3 Lỗi xoay sai miệng và chân của Spider (Mob ID 61 - Halloween Spider)
- **Hiện tượng:** Nhện bị lỗi góc xoay miệng và chân, chân vặn lệch hướng và miệng không hướng theo chiều di chuyển.
- **Nguyên nhân:**
  1. **Miệng/Đầu:** Trong [HalloweenSpider.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/HalloweenSpider.c), hàm `trace_spider_body` vẽ hốc miệng và 6 răng đỏ tại tâm `(23.5f, -26.5f)`, tương ứng góc nghiêng `SPIDER_HEAD_ANGLE = -0.745f` rad ($-42.7^\circ$).
     - Hàm live draw gốc `rr_halloween_spider_draw` luôn gọi `rr_renderer_rotate(renderer, -SPIDER_HEAD_ANGLE)` ($+0.745f$ rad) để quay miệng thẳng về phía trước $+X$ (góc 0).
     - Tuy nhiên, trong `RenderMobs.c`, sprite thân (pos 0) lại được vẽ trực tiếp không có góc bù $+0.745f$, làm miệng nhện bị lệch chéo $-42.7^\circ$ so với hướng di chuyển!
  2. **8 Chân nhện:** Đoạn mã cũ trong `RenderMobs.c` áp dụng `scale2(1.0f, -1.0f)` kết hợp các góc xoay tự do không đối xứng (`0.25`, `0.70`, `1.15`, `1.60`) và nhầm lẫn sprite `leg_pos` / `leg_neg`, làm khớp chân bị lật ngược trục $Y$, uốn khớp gối sai hướng.
- **Giải pháp:**
  - Pre-rotate thân nhện trong `rr_spider_body_2x`: `rr_renderer_rotate(renderer, 0.745f)` để đưa miệng và 6 răng đỏ quay thẳng hướng $+X$.
  - Đồng bộ góc chân 100% với `draw_spider_internal`:
    - Các góc chuẩn: `offsets[4] = {0.55f, 1.07f, 1.59f, 2.11f}` kết hợp dao động `{s, c, -s, c}`.
    - Phía Phải (`side = +1`): 2 chân trước gập âm (pos 2 `leg_neg`), 2 chân sau gập dương (pos 1 `leg_pos`).
    - Phía Trái (`side = -1`): 2 chân trước gập dương (pos 1 `leg_pos`), 2 chân sau gập âm (pos 2 `leg_neg`).
    - Bỏ hoàn toàn `scale2(1.0f, -1.0f)` gây đảo ngược chiều quay.

---

### 1.4 Áp dụng kiểu render 2x Multi-Part Spritesheet Cache cho Beetle Mummy (47) & Beetle King (48)
- **Hiện tượng trước đây:**
  - Mob 47 & 48 vẽ thân LIVE mỗi frame (`rr_beetle_mummy_body_draw` / `rr_beetle_king_body_draw`), tiêu tốn hàng chục lệnh Bézier/ellipse mỗi frame.
  - Càng kìm dùng sprite 1x độ phân giải cũ (`RR_ANT_PART`, 390x390).
  - Không nằm trong danh sách khóa cache trong `RenderMob.c`.
- **Giải pháp mới:**
  - Tạo 2x wrapper cho 2 càng kìm: `rr_mummy_pincer1_2x`, `rr_mummy_pincer2_2x` với scale $10.0f$, canvas $800 \times 700$.
  - Tạo 4 biến thể thân pre-baked (seed % 4: `11u`, `29u`, `47u`, `71u`) với scale $10.0f$, canvas $1000 \times 800$ cho cả Beetle Mummy (4 mẫu băng gạc quấn khác nhau) và Beetle King (4 mẫu kèm vương miện Ai Cập & vòng ngọc).
  - Trong `RenderMobs.c`, chuyển cả càng và thân sang `render_sprite_2x`, chọn biến thể thân `2 + (seed % 4)`.
  - Trong `RenderMob.c`, bổ sung `beetle_mummy` và `beetle_king` vào danh sách `use_cache = !(is_hell && is_friendly);` để khóa cache mượt mà, giữ độ sắc nét đỉnh cao khi trúng đòn.

---

## 2. Bằng Chứng Biên Dịch & Chạy Dịch Vụ

### 2.1 Biên dịch Client (WebAssembly / Emscripten)
```bash
[  0%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderMob.c.obj
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 2.2 Biên dịch Server
```bash
[  2%] Building C object CMakeFiles/rrolf-server.dir/System/CollisionResolution.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### 2.3 Khởi động lại Server & Kiểm tra Cổng Lắng Nghe
```bash
root        1979 96.6  8.4 761264 504768 ?       R    14:49   0:00 ./rrolf-server

State  Recv-Q Send-Q  Local Address:Port  Peer Address:Port
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   
LISTEN 0      511                 *:55554            *:*   
```
Toàn bộ 3 cổng mạng 1234 (HTTP Web Server), 8080 (Game WebSocket), 55554 (MasterServer) hoạt động ổn định và sẵn sàng tiếp nhận kết nối.

### 2.4 Cập nhật Cache-Buster
- `Client/public/index.html`: `?v=20261018144800`
- `public/index.html`: `?v=20261018144800`

---

## 3. Tổng Hợp Các File Đã Chỉnh Sửa

| STT | File Đã Sửa | Mô Tả Chi Tiết Thay Đổi |
|:---:|:---|:---|
| 1 | [CollisionResolution.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/CollisionResolution.c) | Sửa logic va chạm để Ghost không đi xuyên qua các Ghost khác (`id != rr_mob_id_ghost`). |
| 2 | [RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c) | Thêm `beetle_mummy` và `beetle_king` vào rule khóa cache `use_cache = !(is_hell && is_friendly)`. |
| 3 | [RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c) | - Cập nhật kích thước canvas spritesheet cho Elasmosaurus (vây $600 \times 1700$, thân $2800 \times 700$) và Mosasaurus (vây $300 \times 900$, $260 \times 700$).<br>- Sửa góc quay miệng Spider (`rotate 0.745f`) và chuẩn hóa 8 góc chân tự nhiên.<br>- Triển khai 2x multi-part cache cho Beetle Mummy & Beetle King (càng 2x, 4 biến thể thân 2x). |
| 4 | [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) | Cập nhật cache-buster query parameter `?v=20261018144800`. |
| 5 | [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html) | Cập nhật cache-buster query parameter `?v=20261018144800`. |
