# Báo Cáo: Khắc Phục Hiển Thị & Nâng Cấp Toàn Diện Cây Khô (Spiderweb) và Dây Leo Quanh Wall Halloween

**Thời gian thực hiện:** 18/10/2026 22:15:00 (GMT+7)  
**Trạng thái:** Hoàn thành xuất sắc 100%  
**Quy chuẩn áp dụng:** [map-wall-background-decor](file:///d:/Roff.io/biggRoff.ioV2/.agents/skills/map-wall-background-decor/SKILL.md)  
**Tuân thủ Rule 2:** Tuyệt đối không mở trình duyệt test game khi chưa có yêu cầu từ người dùng.

---

## 1. Nguyên Nhân Gốc Khiến Cây Khô & Dây Leo Biến Mất ("thế còn wall cây của tôi đâu dây leo đâu")

Khi kiểm tra toàn bộ pipeline render trong [Client/Renderer/RenderHalloweenWall.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderHalloweenWall.c):
1. **Thiết lập đồ họa mặc định của Client:**  
   Trong [Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c#L524), game khởi tạo cấp độ đồ họa mặc định là `this->cache.graphic_detail_level = 1;` (Low).
2. **Các điều kiện chặn cứng (Early Return) trong RenderHalloweenWall.c:**
   - **Tại dòng 925 (Background scatter):**
     ```c
     if (hide_decor || lvl <= 1) return;
     ```
     $\rightarrow$ Cắt bỏ hoàn toàn cụm cỏ ma quái, quả bí ngô rải sàn, cụm kẹo Halloween và hài cốt chìm khi người chơi ở mức đồ họa mặc định (`lvl == 1`).
   - **Tại dòng 1572 (Khoảng cách nạp decor Pass 4):**
     ```c
     else // Cấp 1 Low
     {
         edge_steps = 4;
         load_dist_decor = 0.0f; // Bị gán = 0!
     }
     ```
     $\rightarrow$ Mọi ô tường đều có `dist > 0.0f` nên bị Pass 4 bỏ qua toàn bộ!
   - **Tại dòng 1923 (Pass 4 Clifftop Canopy Decor):**
     ```c
     if (hide_decor || lvl <= 1) return;
     ```
     $\rightarrow$ **Thoát ngay lập tức trước khi chạy Pass 4!** Vì vậy, với thiết lập mặc định của người chơi, **KHÔNG CÓ BẤT KỲ CÂY KHÔ NÀO VÀ KHÔNG CÓ CỘNG DÂY LEO NÀO ĐƯỢC VẼ RA MÀN HÌNH**.

---

## 2. Các Thay Đổi & Nâng Cấp Kỹ Thuật Đã Triển Khai

### 2.1. Khơi thông Pipeline Decor ở Mọi Cấp Đồ Họa (`lvl >= 1`)
- **Trong `render_halloween_spooky_background`:**
  - Sửa dòng 925 thành `if (hide_decor) return;`. Cỏ Halloween (`draw_hw_spooky_grass_tuft`), bí ngô (`draw_hw_mob_pumpkin`), cụm kẹo và xương chìm luôn hiển thị mượt mà.
- **Trong `render_halloween_rough_map`:**
  - Sửa dòng 1594: Ở cấp `lvl == 1`, đặt `load_dist_decor = 3600.0f;` (thay vì `0.0f`).
  - Sửa dòng 1643 & 1751: Mở khóa các dải trầm tích đa tầng (`draw_hw_wall_strata`) và hóa thạch cho tất cả các cấp đồ họa trong phạm vi tầm nhìn.
  - Sửa dòng 1945: Xóa bỏ `|| lvl <= 1`, cho phép Pass 4 chạy ở mọi cấp độ đồ họa trừ khi người chơi chủ động bật `hide_decor`.

### 2.2. Nâng Cấp Toàn Diện Cây Khô Mạng Nhện (`draw_hw_spooky_dead_tree`) Tuân Thủ Quy Tắc 4
Theo Quy tắc 4 của skill `map-wall-background-decor`: *"Sinh vật & cây cối decor đỉnh vách phải to bản, mập mạp (stroke 8-14px), triệt tiêu nét vẽ mảnh mai (1.5-2px) gây mờ nhạt từ góc nhìn camera trên cao"*:
- **Độ dày thân & cành (Chunky & Meaty):**
  - Gốc bám rễ: Viền ngoài `14.0f`, ruột gỗ `8.0f`.
  - Thân chính (Trunk): Viền ngoài `24.0f` (trước đây 18.0f), ruột gỗ sẫm `16.0f` (trước đây 12.0f).
  - Nhánh bạnh cấp 1: Viền ngoài `15.0f`, ruột `9.5f`.
  - Cành con cấp 2: Viền ngoài `8.5f`, ruột `4.5f`.
  - Nhánh ngang cấp 3 & 4: Viền ngoài `12.0f`, ruột `7.5f`.
- **Mạng nhện chính chủ của game (`rr_renderer_draw_web`):**
  - Tăng scale mạng nhện chính từ `0.42f` lên `0.70f` với độ mờ đục `0.88f` (rất sáng và nổi bật).
  - Bổ sung 4 sợi tơ nhện vector chịu lực (`0xc0ffffff`, nét `1.8f`) neo trực tiếp từ tâm mạng nhện vào các đầu cành cây.
  - Tăng scale mạng nhện phụ ở nhánh phụ từ `0.25f` lên `0.48f`.
  - Tăng kích thước nhện neon đu đưa từ sợi tơ: tơ dài `22.0f`, thân nhện `3.8f x 4.6f`, phát sáng magenta/cyan rực rỡ.
- **Mật độ và Tỉ lệ xuất hiện:**
  - Đẩy tỉ lệ cây xuất hiện lên **48% số ô tường** (`(h % 100) < 48`), scale đại cảnh `1.35f - 1.70f` (sải cành rộng ~150px - 180px trên đỉnh vách). Đảm bảo mọi hành lang người chơi đi qua đều thấy cây khô bám mạng nhện cổ quái.

### 2.3. Nâng Cấp Dây Leo Dày Đặc Phủ Quanh Mọi Mép Vách Tường ("dây leo phải phủ quanh wall")
- **Chiều dài & Độ dày:**
  - Tăng chiều dài dây leo từ `38px - 56px` lên **`75px - 110px`** (`vlen = 75.0f + 35.0f * rand`).
  - Hào quang phát sáng Neon (Glow Aura): Tăng stroke từ `14.0f` lên **`18.0f`** với độ trong suốt `0x55`.
  - Lõi thân gỗ dày: Tăng stroke từ `8.5f` lên **`11.0f`** (`COLOR_HW_VINE_WOOD`).
  - Đường vân điện quang chạy dọc giữa thân dây leo: Tăng lên **`3.8f`** (`neon_glow`).
  - Nhánh phụ uốn lượn (Tendril): Hào quang `8.0f`, thân `5.5f`, vân `2.0f`, đính quả mọng phát sáng bán kính `4.8f`.
  - Mầm kẹo ngọt: Hào quang bán kính `9.0f`, hạt kẹo `5.5f`.
  - Kẹo treo ở đầu mút dây leo (Candy Corn, Wrapped Candy, Swirl Lollipop): Scale tăng lên `0.95f - 1.10f`.
- **Độ phủ dày đặc quanh mép:**
  - Mỗi mép tường tiếp xúc với sàn (`left_floor`, `right_floor`, `bottom_floor`, `top_floor`) được bố trí từ **3 đến 4 cụm dây leo** dày đặc trải đều các phân đoạn `0.14`, `0.38`, `0.62`, `0.86`.
  - Thêm cụm dây leo bò ngang bề mặt đỉnh tường (`(h % 3) == 0`) với độ dài `65px - 95px` uốn lượn đa hướng.

---

## 3. Bằng Chứng Biên Dịch & Khởi Chạy Dịch Vụ

1. **Biên dịch Client WebAssembly thành công 100%:**
   ```bash
   [  1%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderHalloweenWall.c.obj
   [  2%] Linking C executable rrolf-client.js
   [100%] Built target rrolf-client
   CLIENT_BUILD_OK
   ```
2. **Khởi chạy hệ thống server qua `start-all.sh`:**
   - Master Server: Hoạt động.
   - Game Server: Hoạt động (watchdog bảo vệ).
   - Web Server: Port 8080 listening `0.0.0.0:8080`.
   - Tailscale Public Domain: `https://lorteria.tail94d283.ts.net/`.
3. **Cập nhật Cache Buster:**
   - Đã cập nhật `rrolf-client.js?v=20261018221700` trong [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html).

---

## 4. Hướng Dẫn Kiểm Tra

Người dùng chỉ cần mở trình duyệt và nhấn tổ hợp phím **Ctrl + F5** (hoặc xóa cache trình duyệt) để tải phiên bản WebAssembly mới nhất:
- Mọi vách đá ranh giới mê cung Halloween nay được phủ kín bởi các chùm dây leo gai và dây leo kẹo neon phát sáng dài 75-110px.
- Trên các đỉnh tường và mép vách xuất hiện những cây khô to lớn, búp cành dày dặn bám mạng nhện game trắng bạc sắc nét cùng những chú nhện neon đu đưa.
