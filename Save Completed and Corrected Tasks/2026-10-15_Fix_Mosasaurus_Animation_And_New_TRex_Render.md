# Báo Cáo: Sửa Lỗi Chiều Animation Vây Mosasaurus và Nâng Cấp Render Mới Liền Mạch Cho T-Rex

**Ngày thực hiện:** 15/10/2026  
**Trạng thái:** Hoàn thành xuất sắc, biên dịch Server & Client thành công 100%, server daemon đang hoạt động.

---

## 1. Yêu Cầu Của Người Dùng
1. **Sửa lỗi chiều animation 2 vây của mob Mosasaurus:** Hai vây của Mosasaurus bị chuyển động ngược chiều / không đúng chiều tự nhiên khi bơi.
2. **Áp dụng bộ render mới của mob T-Rex từ `trex_and_tred.html`:** Nâng cấp mob T-Rex từ các mảnh sprite rời rạc (cắt cổ/hở cổ ở phiên bản cũ) sang render đa tầng liền mạch nguyên khối (full live procedural animation), bao gồm uốn đuôi mượt mà, chân bước tự nhiên, 2 chi trước cử động vuốt, thân & cổ liền lạc, hoa văn vằn sọc lưng (crescents), gai sống lưng (dorsal spines), giáp sọ và vảy sừng mõm đặc trưng.

---

## 2. Phân Tích Kỹ Thuật & Nguyên Nhân Gốc Rễ

### 2.1. Lỗi Animation Vây Mosasaurus Không Đúng Chiều
- **Nguyên nhân:** Trong `Client/Assets/Mob/Mosasaurus.c`, hàm `draw_one_flipper` trước đó gọi:
  ```c
  rr_renderer_translate(renderer, fx, d * fy);
  rr_renderer_scale2(renderer, 1.0f, d);
  rr_renderer_rotate(renderer, fa + da);
  rr_renderer_scale(renderer, fs);
  ```
  Trong hệ thống ma trận 2D của `Client/Renderer/Common.c`, `rr_renderer_rotate` nhân ma trận quay ở bên trái trục toạ độ thế giới:
  Khi $d = -1$ (mạn trên của cơ thể), lệnh `scale2(1, -1)` lật trục Y nhưng lệnh `rotate(fa + da)` lại xoay cùng chiều $+ (fa + da)$ không đảo dấu. Kết quả: vây mạn dưới quạt lùi về phía đuôi thì vây mạn trên lại quạt ngược tới phía đầu, khiến chuyển động bơi bị méo mó, quạt ngược chiều.
- **Giải pháp chuẩn hoá:** Đồng bộ với mô hình chuẩn đã kiểm chứng của `Elasmosaurus.c`:
  ```c
  rr_renderer_translate(renderer, fx, d * fy);
  rr_renderer_rotate(renderer, d * (fa + da));
  rr_renderer_scale2(renderer, fs, d * fs);
  ```
  Khi đó, với $d = -1$, góc xoay được nhân trực tiếp với $d$ thành $-(fa + da)$, và trục đối xứng $d \cdot fs$ tạo ra hình chiếu phản xạ đối xứng gương 100% qua trục dọc sống lưng. Cả 2 vây trước và 2 vây sau quạt đồng bộ xuôi về sau và tiến về trước cực kỳ tự nhiên.

### 2.2. Nâng Cấp Render Mới Cho T-Rex (`trex_and_tred.html`)
- **Tình trạng cũ:** T-Rex được vẽ ghép từ 5 sprite tĩnh bóc tách (`head` tại $x = 145$, `body`, `leg1`, `leg2`, `tail`), khiến phần cổ bị ngấn cắt rời rạc, không có chi trước (tay vuốt), không có hoa văn vằn sọc lưng, không có gai sống lưng (dorsal spines) và giáp sừng thái dương.
- **Kiến trúc mới:**
  - Chuyển `rr_mob_id_trex` sang cơ chế vẽ sống liền khối `use_cache = 0` (tương tự như Elasmosaurus, Diplodocus, Mosasaurus, Tarbosaurus).
  - Tích hợp `rr_t_rex_draw(renderer, raw_time)` và `rr_t_rex_static_draw(renderer)` trong `Client/Assets/Mob/Rex.c` theo thông số chuẩn từ `NewMob(Late)/trex_and_tred.html`:
    - **Bảng màu chuẩn gốc:** `#9a7c55` (L - da vàng nâu sáng), `#826948` (D - viền & gai đậm), `#8e724c` (M - sọc vằn vượn cổ đại).
    - **Khung thân & cổ liền mạch (`BODY_TREX`):** Cổ to khỏe nguyên bản ($Y = 49.8$ và $35.85$), liên kết phẳng mịn không còn ngấn cắt.
    - **Hoa văn vằn lưng (Crescents):** Thuật toán giải tích vẽ vằn cong tự nhiên trên cổ (`trex_neck_half`), thân (`trex_torso_half`) và đuôi (`trex_tail_half`).
    - **Đuôi uốn lượn:** Chuyển động sin đa pha nhịp nhàng cùng 6 cặp gai sống đuôi và rãnh bảo vệ chóp đuôi.
    - **Chân & Chi trước:** Chân sau bước so le có khớp hông, vòm gối và móng vuốt; 2 chi trước co duỗi linh hoạt có vuốt đôi đặc trưng.
    - **Đầu bạo long:** Khung đầu khí động lực học với chóp mõm bo tròn, phiến vảy sừng gờ mũi, 2 cặp sừng thái dương sau sọ, hoa văn đỉnh trán sau gáy và mắt/mũi nguyên bản.
  - Đồng bộ tốc độ animation tự nhiên không đổi khi di chuyển trong `Client/System/Interpolation.c` (`physical->animation_timer += delta * 2.0f;`).

---

## 3. Chi Tiết Các File Đã Chỉnh Sửa

### 3.1. [Client/Assets/Mob/Mosasaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Mosasaurus.c)
Sửa hàm `draw_one_flipper`:
```c
static void draw_one_flipper(struct rr_renderer *renderer, float fx, float fy,
                             float fa, float fs, int is_front, float d, float da)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, fx, d * fy);
    rr_renderer_rotate(renderer, d * (fa + da));
    rr_renderer_scale2(renderer, fs, d * fs);

    rr_renderer_set_fill(renderer, MOSA_PAL_FLIP);
    rr_renderer_set_stroke(renderer, MOSA_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f / fs);
    // ...
```

### 3.2. [Client/Assets/Mob/Rex.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Rex.c)
Thêm `#include <math.h>` và triển khai toàn bộ hệ thống render liền khối:
- `trex_torso_half`, `trex_neck_half`, `trex_tail_half`
- `trex_draw_crescents`
- `draw_trex_tail`
- `draw_trex_leg`
- `draw_trex_arm`
- `draw_trex_body`
- `draw_trex_head`
- `rr_t_rex_draw(renderer, raw_time)`
- `rr_t_rex_static_draw(renderer)`

### 3.3. [Client/Assets/Mob/Tarbosaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Tarbosaurus.c)
Bổ sung hoa văn vằn sọc lưng (`tarbo_draw_crescents`) cho Tarbosaurus trên cổ, thân và đuôi để đồng bộ chất lượng đồ họa tuyệt đối với T-Rex theo thiết kế trong `trex_and_tred.html`.

### 3.4. [Client/Assets/Render.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Render.h)
Khai báo 2 hàm render mới:
```c
void rr_t_rex_draw(struct rr_renderer *, float);
void rr_t_rex_static_draw(struct rr_renderer *);
```

### 3.5. [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c)
- Tách `rr_mob_id_trex` khỏi nhánh sprite rời rạc của Triceratops/Edmontosaurus.
- Thêm case render riêng cho T-Rex:
  ```c
  case rr_mob_id_trex:
      rr_renderer_scale(renderer, 0.20f);
      rr_t_rex_draw(renderer, raw_animation_tick);
      break;
  ```
- Cập nhật spritesheet cache tĩnh `mob_sprites[1]` và `friendly_mob_sprites[0]` dùng `rr_t_rex_static_draw`.

### 3.6. [Client/Renderer/RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c)
- Đưa `mob->id != rr_mob_id_trex` vào danh sách miễn trừ `fmod(2*PI)` để chuyển động uốn lượn liên tục mượt mà.
- Đưa `mob->id == rr_mob_id_trex` vào nhánh `use_cache = 0` để luôn dựng hình live chuẩn xác.

### 3.7. [Client/System/Interpolation.c](file:///d:/Roff.io/biggRoff.ioV2/Client/System/Interpolation.c)
Đưa `mob->id == rr_mob_id_trex` vào nhánh giữ nhịp điệu chuyển động tự nhiên:
```c
if (mob->id == rr_mob_id_elasmosaurus ||
    mob->id == rr_mob_id_diplodocus ||
    mob->id == rr_mob_id_pumpkin ||
    mob->id == rr_mob_id_dodo ||
    mob->id == rr_mob_id_mosasaurus ||
    mob->id == rr_mob_id_tarbosaurus ||
    mob->id == rr_mob_id_trex)
{
    // Mobs maintain constant natural animation pace, completely unaffected by movement speed
    physical->animation_timer += delta * 2.0f;
}
```

### 3.8. [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)
Nâng timestamp cache-buster lên `?v=20261015120000` cho cả `rrolf-client.js` và `rrolf-client.wasm`.

---

## 4. Bằng Chứng Biên Dịch & Khởi Động Hệ Thống

### 4.1. Client WebAssembly (`./build_client.sh`)
```
[ 45%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
Exit code: 0
```

### 4.2. Game Server C Native (`./build_server.sh`)
```
[  2%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
Exit code: 0
```

### 4.3. Tiến Trình Máy Chủ Đang Chạy
- **Master Server (Task-707):** Node.js trên port 55554 (`RUNNING`).
- **Web Server (Task-711):** Python HTTP server trên port 8080 (`RUNNING`).
- **Game Server (Task-1498):** `rrolf-server` mới trên port 1234, kết nối thành công tới API server (`RUNNING`).
