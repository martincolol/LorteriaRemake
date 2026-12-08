# Báo Cáo: Sửa Lỗi Đường Thẳng Vắt Ngang Màn Hình & Sử Dụng Render Mob Bí Ngô Làm Decor (Bản Đồ Halloween)

**Ngày thực hiện:** 18/10/2026  
**Dự án:** Roff.io (biggRoff.ioV2)  
**Tập tin chỉnh sửa chính:**
- [RenderHalloweenWall.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderHalloweenWall.c)
- [RenderHalloweenWall.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderHalloweenWall.h)

---

## 1. Nguyên Nhân Gây Ra Các Đường Thẳng (Bug Investigation & Analysis)

Qua hình ảnh chụp thực tế màn hình game do người dùng cung cấp (`media_1792330921840.png`), đã phát hiện 3 nguyên nhân cốt lõi gây ra các đường thẳng vắt ngang/dọc màn hình:

1. **Lỗi nhân toạ độ thế giới trong `draw_hw_corner_cobweb`:**
   - Trong hàm vẽ mạng nhện góc vách đá, điểm uốn cong cung tròn `quadratic_curve_to` trước đó đã nhân trực tiếp `p2x * 1.1f, p2y * 1.1f`.
   - Vì `cx, cy` là toạ độ bản đồ thế giới (ví dụ `cx ≈ 4000.0f`), phép tính `4000 * 1.1 = 4400` đã khiến điểm điều khiển nhảy vọt ra xa hơn **400 pixel**, phóng thẳng các nan mạng nhện xuyên qua toàn bộ vách đá ra giữa không gian.
2. **Lỗi thiếu tham số Y trong hàm `rr_renderer_line_to` tại Pass 1 cạnh đáy:**
   - Dòng 1617 trước đây: `rr_renderer_line_to(r, x1 + bump);` thiếu tham số trục tung `y`, truyền 1 float thay vì 2 float theo khai báo nguyên mẫu `(struct rr_renderer *, float, float)`. Trong WebAssembly/C, giá trị tung độ rơi vào thanh ghi rác hoặc 0, kéo các đỉnh đa giác vách đá thành đường thẳng cắt ngang.
3. **Lỗi ô nhiễm đường dẫn (Path Pollution) và biến ma trận khi lồng ghép Transform:**
   - Trong `draw_hw_neon_candy_vine` trước đây, hàm vẽ đường dây leo neon bằng toạ độ thế giới không đóng gói cô lập `rr_renderer_context_state_init`/`free`. Sau đó ở cuối nhánh dây, hàm gọi `draw_hw_candy_corn` (vốn có `translate(p2x, p2y)` và `save`/`restore`).
   - Theo đặc tả HTML5 Canvas 2D, `restore()` **không khôi phục default path stack**. Khi ma trận được đưa về gốc nhưng đường dẫn vẫn còn điểm neo dở dang, lệnh `stroke()` hoặc `line_to()` kế tiếp bị giật thẳng về toạ độ gốc `(0, 0)` của cả bản đồ, tạo ra vệt dây neon màu xanh cyan (`COLOR_HW_NEON_CYAN`) chạy dọc 100% chiều cao màn hình và vệt neon đỏ magenta (`COLOR_HW_NEON_MAGENTA`) chạy ngang màn hình.

---

## 2. Các Thay Đổi & Giải Pháp Đã Thực Hiện

### 2.1. Đóng Gói Toàn Diện Hệ Toạ Độ Cục Bộ (Local Space Isolation)
- **`draw_hw_corner_cobweb`**:
  - Dùng `rr_renderer_context_state_init(r, &st)` và `rr_renderer_translate(r, cx, cy)`.
  - Mọi nan nhện và cung uốn cong đều tính toán từ gốc `(0.0f, 0.0f)` với kích thước nhỏ 36px. Độ cong `p2x * 0.75f, p2y * 0.75f` võng vào trong tự nhiên và hoàn toàn giải phóng trạng thái khi vẽ xong.
- **`draw_hw_neon_candy_vine`**:
  - Đóng gói trong `context_state`, tịnh tiến đến `(x0, y0)`.
  - Toạ độ dây uốn lượn tính hoàn toàn cục bộ từ `(0.0f, 0.0f)` đến `(p2x, p2y)` với độ dài 40-44px.
  - Vòng hào quang neon (14px), thân dây gỗ đậm tone-sur-tone (8.5px), vỉa phát sáng rực rỡ bên trong (2.6px).
  - Các mầm nụ kẹo tròn phát sáng neon magenta, neon cyan, vàng chanh dọc thân.
  - Đính quả kẹo rơi ở ngọn dây (kẹo bắp 3 tầng màu, kẹo bọc giấy xoắn sọc neon, kẹo mút xoắn ốc) ở toạ độ cục bộ an toàn.
- **`draw_hw_clifftop_briar_vine`**:
  - Tương tự, đóng gói cục bộ, gai nhọn briar thorn và lá phong mục cam ở ngọn dây.
- **Dọn dẹp trạng thái cuối hàm `render_halloween_rough_map`**:
  - Luôn khôi phục màu viền vách đá chuẩn `COLOR_HW_WALL_BORDER`, độ dày 4.8px và khởi tạo lại `begin_path` để không bao giờ rò rỉ nét vẽ sang các thành phần khác.

### 2.2. Sử Dụng Trực Tiếp Mã Render Mob Chính Thức Cho Bí Ngô & Rổ Kẹo Bí Ngô Làm Decor
Theo đúng yêu cầu của người dùng, toàn bộ decor bí ngô và rổ kẹo trên bản đồ Halloween giờ đây sử dụng trực tiếp hàm vẽ chính thức của Mob:
- **Mob 51 (Pumpkin)**: `#include <Client/Assets/Mob/Pumpkin.h>` -> `rr_pumpkin_draw(r, 0.0f, variant % 8);`
  - Đầy đủ 8 biểu cảm khuôn mặt sống động (mặt ngầu, mặt cười ác quỷ, mặt thè lưỡi, mắt hình sao,...) cùng múi quả 3D sắc nét.
- **Mob 59 (Pumpkin Candy Bucket)**: `#include <Client/Assets/Mob/PumpkinCandyBucket.h>` -> `rr_pumpkin_candy_bucket_draw(r, 0.0f, (variant % 2) + 1);`
  - Quai xách gỗ, miệng khoét rỗng đựng đầy ắp các loại kẹo ngọt (kẹo bắp, kẹo xoắn, kẹo xương, kẹo mút) và biểu cảm khắc bí ngô ma quái chuẩn của Mob 59.
- Đã thay thế và tích hợp vào:
  1. Cụm decor vương vãi trên nền đất đầm lầy (`render_halloween_spooky_background`).
  2. Bờ vách đá phía nam và gờ đá phía bắc của toàn bộ hệ thống vách đá hầm mộ Halloween (`render_halloween_rough_map` Pass 4).

---

## 3. Bằng Chứng Biên Dịch & Khởi Động Hệ Thống

### 3.1. Biên dịch Client WebAssembly (Emscripten)
```bash
[  1%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderHalloweenWall.c.obj
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```
Biên dịch thành công 100%, không phát sinh bất kỳ cảnh báo hay lỗi cú pháp nào.

### 3.2. Khởi động lại các dịch vụ máy chủ (`start-all.sh`)
```bash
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

## 4. Tuân Thủ Quy Tắc (Rules Compliance)
- **Quy tắc 1:** Đã lập báo cáo chi tiết đầy đủ bằng chứng vào thư mục `Save Completed and Corrected Tasks/`.
- **Quy tắc 2:** **Tuyệt đối không tự ý mở trình duyệt test game.**
