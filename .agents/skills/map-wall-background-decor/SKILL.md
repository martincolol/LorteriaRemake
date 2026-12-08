---
name: map-wall-background-decor
description: >-
  Cẩm nang và quy chuẩn toàn diện để thiết kế, vẽ vách đá (wall), nền đất/đáy biển (background),
  và sinh vật/thực vật trang trí (decor) trong Roff.io. Bao gồm nguyên lý đồ họa vector .io,
  bảng màu tone-sur-tone, thuật toán méo mó tự nhiên, hệ thống đa tầng địa chất, và đồng bộ
  100% hitbox vật lý giữa Client và Server.
---

# Hướng Dẫn & Quy Chuẩn Thiết Kế Wall, Background và Decor (Roff.io)

Tài liệu này đúc kết toàn bộ kinh nghiệm thực chiến từ các map **Hell Creek**, **Primeval Forest (Garden)** và **Mesozoic Sea (Ocean)** trong dự án Roff.io. Mọi lập trình viên hoặc AI assistant khi thêm mới hoặc nâng cấp Biome map đều phải tuân thủ nghiêm ngặt các quy chuẩn này.

---

## 1. Triết Lý Đồ Họa & Quy Chuẩn Thẩm Mỹ (Vector .io Style)

Game sử dụng engine vẽ vector 2D thuần túy qua `rr_renderer` (Canvas / WebGL wrapper), không dùng sprite ảnh bitmap raster. Vì vậy cần đảm bảo:

### Quy tắc 1: Tone-sur-Tone Border (TUYỆT ĐỐI KHÔNG DÙNG `#000000`)
- **Sai lầm phổ biến**: Dùng viền đen `#000000` bao quanh các vật thể hoặc tường. Điều này tạo cảm giác hoạt hình rẻ tiền và phá vỡ độ hòa quyện của môi trường.
- **Quy chuẩn**: Mọi viền (`stroke`) phải là phiên bản sẫm màu hơn 35% - 45% của màu ruột (`fill`), giữ nguyên cùng tông màu (Hue).
  - *Ví dụ Tường Biển*: Ruột sẫm `#143C4A` $\rightarrow$ Viền `#0F2E3A`.
  - *Ví dụ Khối Ngọc Thạch*: Ruột `#236279` $\rightarrow$ Viền `#164657`.
  - *Ví dụ Lá Dương Xỉ*: Ruột `#1E6838` $\rightarrow$ Viền `#144A26`.
  - *Ví dụ Thân San Hô*: Ruột cam đào `#E86B46` $\rightarrow$ Viền `#9E371A`.

### Quy tắc 2: Hình Dạng Méo Mó Tự Nhiên (Triệt Tiêu Hộp Chữ Nhật)
- **Sai lầm phổ biến**: Dùng `rr_renderer_round_rect` hoặc các hình học cơ bản vuông vức để vẽ phiến đá, thềm đá, vũng bùn. Trông sẽ rất nhân tạo và cứng nhắc.
- **Quy chuẩn**: Địa chất tiền sử luôn bị phong hóa và xói mòn. Mọi khối đá, vũng nước, đệm rêu phải là đa giác hữu cơ từ 6 đến 8 đỉnh bất đối xứng, biến dạng bằng các hàm điều hòa lượng giác kết hợp seed ô map:
  $$\text{perturb}(\theta) = 1.0 + A \cdot \sin(2\theta + \phi_1) + B \cdot \cos(3\theta + \phi_2)$$
  Có bóng chìm mờ phía dưới và đường nứt/sống đá tinh thể sáng màu chạy ngang bề mặt.

### Quy tắc 3: Màu Nền Tường Đồng Nhất (Triệt Tiêu Bàn Cờ Đậm Nhạt)
- **Sai lầm phổ biến**: Random sắc độ tường giữa các ô (`0xff1e5468` xen lẫn `0xff164454`), khiến tường trông như bàn cờ chắp vá.
- **Quy chuẩn**: Toàn bộ vách tường của một Biome phải dùng **duy nhất một màu nền sẫm đậm** (`COLOR_<BIOME>_WALL_FILL`).
- **Tạo sự đa dạng**: Độ phong phú về màu sắc không đến từ đổi màu nền ô, mà đến từ:
  1. Các dải trầm tích uốn lượn liên tục (`Strata`) chạy ngang qua các ô.
  2. Các khối đá phong hóa ngọc thạch méo mó mọc rải rác.
  3. Hóa thạch cổ sinh khảm chìm trên vách đá.

### Quy tắc 4: Sinh Vật & Cây Cối Decor Đỉnh Vách Phải To Bản, Mập Mạp
- **Sai lầm phổ biến**: Cành thân quá mảnh (stroke 1.5 - 2px) khiến decor nhìn xơ xác, nhợt nhạt ở khoảng cách camera xa.
- **Quy chuẩn**: Thân chính phải dày dặn (stroke 8.0 - 14.0px), các đầu mút cành phải có búp bo tròn (`rr_renderer_arc`), thùy lá ôm dày dặn.
- **Tận dụng Mob làm Decor**: Có thể tái sử dụng các hàm vẽ mob có sẵn (như `rr_kelp_draw`, `rr_sea_snail_body_draw`) làm decor đại cảnh, nhưng cần scale nhỏ lại (ví dụ $0.4\times - 0.5\times$) để không gây nhầm lẫn với quái thật.

### Quy tắc 5: Rải Nền Bất Đối Xứng Tự Nhiên (Không Xếp Hàng Thẳng)
- Sử dụng hàm hash 64-bit vị trí (`ocean_cell_hash` hoặc `rr_get_hash(pos)`) kết hợp jitter ngẫu nhiên trong phạm vi ô:
  $$x = \text{cell}_x \cdot G + (0.15 + 0.70 \cdot \text{rand}) \cdot G$$
  Tuyệt đối không vẽ decor ở tọa độ cố định giữa ô khiến chúng thẳng hàng như kẻ chỉ.

---

## 2. Đồng Bộ 100% Hitbox Vật Lý Giữa Client & Server (BÀI HỌC CỐT LÕI)

Đây là vấn đề nghiêm trọng nhất từng gặp phải: Client vẽ tường gồ ghề lượn sóng nhưng người chơi lại bị va chạm vào khoảng không tàng hình hoặc đi xuyên vách đá!

### Nguyên Nhân Gây Lỗi Desync
1. Client dùng một hàm bump riêng (ví dụ `rr_ocean_reef_bump_v`), trong khi Server không hề biết hàm này.
2. Server trong `Server/System/Velocity.c` quên thêm `biome == rr_biome_id_<new_biome>` vào biến cờ `is_rough`.
3. Khi `is_rough == false`, Server fallback về thuật toán kiểm tra lưới trơn cũ (`offset(a, b)->value`), hoàn toàn lệch pha với biên dạng Client vẽ.

### Quy Trình Đồng Bộ Chuẩn
Mỗi khi tạo map tường gồ ghề:
1. **File Chung (`Shared/<Biome>Wall.h` và `.c`)**:
   - Định nghĩa hàm bump chính xác:
     ```c
     float rr_<biome>_wall_bump_v(int32_t edge_x, int32_t cell_y, float world_y, float grid_size);
     float rr_<biome>_wall_bump_h(int32_t cell_x, int32_t edge_y, float world_x, float grid_size);
     ```
   - Biên dạng sóng bào mòn: Dùng hàm envelope $\sin(\pi t)$ kết hợp các hài bậc cao để hai đầu góc $t=0$ và $t=1$ luôn bằng $0$, triệt tiêu hở góc giữa các ô.

2. **Server (`Server/System/Velocity.c`)**:
   - Cập nhật `get_rough_wall_bump_v` và `get_rough_wall_bump_h`:
     ```c
     static inline float get_rough_wall_bump_v(uint8_t biome, int32_t edge_x, int32_t cell_y, float world_y, float grid_size)
     {
         if (biome == rr_biome_id_hell_creek || biome == rr_biome_id_garden || biome == rr_biome_id_ocean)
             return rr_hc_wall_bump_v(edge_x, cell_y, world_y, grid_size);
         return rr_desert_wall_bump_v(edge_x, cell_y, world_y, grid_size);
     }
     ```
   - Thêm biome vào **CẢ 2 VỊ TRÍ** kiểm tra `is_rough`:
     - Vị trí 1: Trong hàm `perform_internal_bound_check_custom_grid` (~dòng 196).
     - Vị trí 2: Trong hàm `system_velocity` (~dòng 537).
   - Kiểm tra ô tường: Dùng `rr_component_arena_get_grid(arena, gx, gy)->difficulty == 0` (tường) thay vì `value`.

3. **Client (`Client/Renderer/Render<Biome>Wall.c`)**:
   - Gọi trực tiếp hàm bump dùng chung từ `<Shared/<Biome>Wall.h>` hoặc ánh xạ qua wrapper inline.

---

## 3. Kiến Trúc 4-Pass Render Vách Tường (Wall Pipeline)

Quy trình chuẩn trong `render_<biome>_wall(...)` bao gồm 4 pass tách biệt:

```
Pass 1: Base Wall Fills & Geological Strata
   ↓
Pass 2: Ambient Occlusion & Deep Drop Shadow (Bóng đổ rìa vách)
   ↓
Pass 3: Tone-sur-tone Contour Stroke (Viền sắc nét 4.8px)
   ↓
Pass 4: Clifftop Canopy Decor (Cây cối, san hô, huệ biển nhô ra sàn)
```

### Chi Tiết Từng Pass:

#### Pass 1: Base Wall Fills & Đa Tầng Địa Chất
- **Xử lý khe hở sub-pixel**: Khi vẽ các cạnh không tiếp xúc với sàn (`!left_floor`), phải mở rộng cạnh tường ra `pad = 2.0f` (`x0 - pad`, `x1 + pad`) để triệt tiêu các vệt kẻ hở màu nền giữa 2 ô tường cạnh nhau.
- **Ô trong lòng vách (`!left && !right && !top && !bottom`)**: Vẽ `fill_rect` mở rộng bằng `COLOR_WALL_FILL`, sau đó vẽ các vỉa trầm tích và khối đá phong hóa.
- **Ô mép vách lượn sóng**: Bắt đầu path, chạy theo cạnh gồ ghề bằng vòng lặp `edge_steps` (từ 6 đến 16 điểm phụ thuộc LOD):
  ```c
  for (int k = 1; k <= edge_steps; ++k) {
      float px = x0 + (float)k * (G / (float)edge_steps);
      float py = y0 - bump_h(nx, ny, px, G);
      rr_renderer_line_to(r, px, py);
  }
  ```
- **Vẽ dải trầm tích liên tục (Geological Strata)**:
  - Dải 1: Đá phấn / Đá vôi sáng màu (Chalk layer) - nét dày 6px uốn lượn.
  - Dải 2: Trầm tích oxit sắt / San hô đỏ (Iron/Red sediment) - nét dày 5.5px.
  - Dải 3: Bazan sẫm đáy ngầm (Deep basalt) - nét dày 6.5px tạo bóng khối.

#### Pass 2: Deep Drop Shadow (Bóng Đổ Đáy Biển/Vách Núi)
- Chỉ chạy khi `detail_level > 1`.
- Thiết lập: `stroke = COLOR_SHADOW` (`0x4006151c`), nét rất dày `20.0f`, `line_cap = 1` (round), `line_join = 1`.
- Vẽ đè dọc theo các cạnh mép có tiếp giáp với sàn để tạo bóng râm tự nhiên hắt xuống mặt sàn.

#### Pass 3: Contour Stroke (Đường Viền Chuẩn)
- Thiết lập: `stroke = COLOR_WALL_STROKE`, nét dày `4.8f`, `line_cap = 1`, `line_join = 1`.
- Vẽ lại chính xác các đoạn đường cong mép tường. Độ dày 4.8px tạo viền sắc sảo, nổi bật ranh giới giữa vách tường và sàn di chuyển.

#### Pass 4: Sinh Vật & Decor Đỉnh Vách (Clifftop Flora)
- Chỉ bật ở `detail_level >= 3` và khi không bật `hide_decor`.
- Tận dụng hạt giống cố định theo ô để phân phối các loài thực vật đặc trưng:
  - San hô cành sừng hươu cam đào mập mạp.
  - Huệ biển Crinoid tím oải hương với đài calyx to tròn.
  - Khối san hô não ngọc lam với rãnh xoắn ốc.
  - Tảo bẹ Kelp đại thụ.
  - Vỏ ốc Sea Snail & vỏ sò xòe quạt xà cừ.

---

## 4. Kiến Trúc Render Nền Sàn (Floor / Background Pipeline)

Nền sàn cung cấp không gian di chuyển cho người chơi và quyết định không khí của Biome.

### 1. Nền Sàn Lưới To (Grid 512px Tile vs Full Procedural)
- Phân chia bản đồ thành các ô lớn `512.0f` hoặc vẽ toàn màn hình với culling theo camera viewport (`leftX, topY, rightX, bottomY`).
- Màu nền cơ sở (`COLOR_BG_BASE`) phải có độ tương phản vừa đủ với người chơi và mob:
  - *Mesozoic Sea*: `#0E3745` (Bùn cát đáy biển sâu thẳm).
  - *Hell Creek*: `#54391F` (Bùn đất phù sa kỷ Phấn trắng).
  - *Primeval Forest*: `#2D4726` (Thảm mùn rừng nguyên sinh).

### 2. Dòng Trầm Tích & Thủy Lưu Uốn Lượn (Currents / Sediment Ribbons)
- Dùng `bezier_curve_to` để vẽ các dải lụa mềm mại vắt ngang map (rãnh vực thẳm, dải cát phù sa, dòng hải lưu ngọc lam).
- Tránh đường thẳng tắp; luôn có ít nhất 2 điểm kiểm soát (control points) uốn lượn.

### 3. Hiệu Ứng Ánh Sáng Xuyên Nước (Caustics / Sun Shafts)
- Vẽ các dải nắng cong khúc xạ màu ngọc lam trong suốt với alpha thấp (`0x1838bdf8`), tạo chiều sâu nước biển không gian 3 chiều.

### 4. Rải Nền Vật Thể Nhỏ (Scatter Props)
- Bao gồm: Sỏi bazan, sao biển đuôi rắn cam đỏ, nhím biển gai xanh rêu, xương hóa thạch, vết chân khủng long.
- Kỹ thuật:
  - Kiểm tra khoảng cách `rr_fast_dist(cx, cy, cam_x, cam_y) <= load_dist_decor`.
  - Tính toán tọa độ trực tiếp không gọi dư thừa `context_state_init`/`free` khi vẽ các chi tiết nhỏ để tối ưu FPS.

---

## 5. Tối Ưu Hóa Hiệu Năng & Hệ Thống Cấp Độ Chi Tiết (LOD)

| Cấp Độ (`detail_level`) | Khoảng Cách Tải | Chi Tiết Hiển Thị |
| :--- | :--- | :--- |
| **1 - Low** | 4,200px | Base fill + Contour viền cơ bản, tắt bóng đổ, tắt toàn bộ decor |
| **2 - Medium** | 4,800px | Thêm Drop Shadow + Vỉa trầm tích + Khối đá phong hóa |
| **3 - High** | 6,000px | Thêm Hóa thạch khảm + Decor đỉnh vách + Rải nền scatter |
| **4 - Ultra** | 8,500px | Đầy đủ hiệu ứng, tăng độ mượt mẫu cạnh `edge_steps = 10` |

### Các Quy Tắc Code Tối Ưu:
1. **Dùng `rr_fast_dist` thay vì `hypotf` hoặc `sqrtf`**:
   ```c
   static inline float rr_fast_dist(float x1, float y1, float x2, float y2) {
       float dx = fabsf(x1 - x2);
       float dy = fabsf(y1 - y2);
       return (dx > dy) ? (dx + 0.5f * dy) : (dy + 0.5f * dx);
   }
   ```
2. **Hạn chế lạm dụng `context_state_init / free`**:
   - Chỉ dùng khi cần `translate`, `rotate`, `scale` cho cụm phức tạp.
   - Đối với các hình học đơn giản (phiến đá, vũng bùn), hãy tính toán trực tiếp tọa độ xoay bằng `cos_a` và `sin_a` trên tọa độ thế giới.
3. **Culling nghiêm ngặt theo Viewport**:
   - Luôn tính toán `nx0, ny0, nx1, ny1` từ `leftX, topY, rightX, bottomY` và chỉ lặp qua các ô nằm trong khung nhìn camera cộng biên đệm an toàn.

---

## 6. Checklist Từng Bước Khi Triển Khai Map Mới

- [ ] **Bước 1: Bảng Màu**: Định nghĩa toàn bộ hằng số màu vào `Render<Biome>Wall.h`, kiểm tra độ tương phản và tuân thủ tone-sur-tone.
- [ ] **Bước 2: Sóng Bào Mòn**: Viết hàm bump vào `Shared/<Biome>Wall.c` và khai báo tại `Shared/<Biome>Wall.h`.
- [ ] **Bước 3: Hitbox Server**: Thêm biome vào `is_rough` và `get_rough_wall_bump_v/h` trong `Server/System/Velocity.c`.
- [ ] **Bước 4: Vách Tường Client**: Viết `Render<Biome>Wall.c` theo kiến trúc 4-pass, liên kết hàm bump chuẩn.
- [ ] **Bước 5: Nền Sàn Client**: Viết các hàm tile và nền background trong `Client/Assets/Tile/<Biome>.c`.
- [ ] **Bước 6: Dispatcher**: Khai báo và gọi trong `Client/Renderer/RenderArena.c` (cả hàm render background lẫn render vách).
- [ ] **Bước 7: Biên Dịch & Xác Minh**: Chạy `./build_server.sh` và `./build_client.sh`, kiểm tra va chạm tường trong game để đảm bảo 0% desync.
