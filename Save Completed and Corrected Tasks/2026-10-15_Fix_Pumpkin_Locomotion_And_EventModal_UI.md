# Báo Cáo: Cập Nhật Mob Pumpkin Đứng Yên, Khóa Tốc Độ Animation, Đồng Bộ UI Event Modal & Daily Streak

**Thời gian thực hiện**: 15/10/2026  
**Người thực hiện**: Antigravity Assistant  
**Trạng thái**: Hoàn thành 100% (Build Server OK, Build Client WASM OK, Service 8080 & Public Tailscale Online)

---

## 1. Yêu Cầu Của Người Dùng

1. **Mob Pumpkin (ID 51)**: Đứng yên không di chuyển như mob `Tree` (tốc độ = 0, không AI wander/chase), và không bị tăng tốc animation khi tăng tốc độ (bị đẩy, knockback).
2. **Mob Elasmosaurus (ID 49) & Diplodocus (ID 50)**: Không bị tăng tốc độ animation khi di chuyển (khóa nhịp bơi vây/quẫy đuôi/bước chân cố định tự nhiên, không bị xoắn tít khi bơi/chạy nhanh).
3. **Nút Đóng 'X' của Panel Event**: Sửa lại giống hệt nút đóng 'X' của Panel Setting (`Client/Ui/CloseButton.c`): hình vuông bo góc màu đỏ san hô mờ (`0x80fc3434`), hiệu ứng hover làm tối 20%, 2 vạch chéo bo tròn màu trắng sữa (`0xcfffffff`).
4. **Không Dùng Icon Emoji Trong Panel Event**:
   - Loại bỏ hoàn toàn emoji `🎃` và `🔒`.
   - Tiêu đề header tự render vector mob Pumpkin kế bên chữ "SPECIAL EVENT EXPEDITIONS".
   - Card 1 tự render mob Pumpkin thực tế (`rr_pumpkin_draw`).
   - Nút "COMING SOON" tự vẽ ổ khóa vector (shackle hình vòm chữ U, thân khóa bo góc, lỗ khóa keyhole).
5. **Panel Event Bo Góc Đúng 5%**: Đặt `corner_radius = h * 0.05f = 18.0f` (đúng 5% chiều cao modal 360px).
6. **Sửa Lỗi Nút Select Đè Lên Text Trong Panel Event**: Mở rộng bề ngang khả dụng của text card, căn chỉnh lại lề và nút bấm sang mép phải, để trống biên độ an toàn >70px, hoàn toàn triệt tiêu tình trạng đè chữ.
7. **Đồng Bộ Tên Mob**: Sửa toàn bộ tên mob 51 từ "Jack-o'-Lantern" thành **"Pumpkin"** (trong `RR_MOB_NAMES`, `RR_MOB_DESCRIPTIONS`, spawner metadata, v.v.). Không có mob nào tên là Jack-o'-Lantern.
8. **Daily Streak Dùng Render Mob Pumpkin**: Cập nhật hàm `draw_pumpkin` trong `DailyStreak.c` chuyển sang gọi trực tiếp render mob Pumpkin (`rr_pumpkin_draw(renderer, 0.0f, 1)`).

---

## 2. Chi Tiết Các File Đã Chỉnh Sửa

### 2.1. [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c)
- **Đổi tên mob 51 thành Pumpkin**:
  ```c
  // Dòng 297 trong RR_MOB_NAMES:
  "Elasmosaurus","Diplodocus","Pumpkin"
  ```
- **Cấu hình AI đứng yên như mob Tree**:
  ```c
  // Dòng 284 trong RR_MOB_DATA:
  {rr_mob_id_pumpkin, rr_rarity_id_common, rr_rarity_id_max - 1, 120, 5.0f, 32.0f,
   rr_rarity_id_max, rr_rarity_id_max, rr_rarity_id_max, {{0, 0}}},
  ```
  Đặt cả `ai_passive_rarity`, `ai_neutral_rarity`, `ai_aggro_rarity` thành `rr_rarity_id_max` (giống y hệt `rr_mob_id_tree`). Nhờ đó `ai->ai_type` luôn duy trì `rr_ai_type_none`.
- **Cập nhật mô tả & Spawner**:
  - Dòng 505: Đổi tiêu đề mô tả thành `// 51: Pumpkin` và sửa câu thành *"Stands peacefully in the mist with animated playful and spooky expressions."*
  - Dòng 1408: Đổi comment spawner thành `// 11: Omega Pumpkin Sanctum`.

### 2.2. [Server/System/Ai.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Ai.c)
- Bỏ lệnh gọi `tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.70f);` đối với `rr_mob_id_pumpkin`. Thay bằng `break;` (hoàn toàn đứng yên như Tree/Fern).

### 2.3. [Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c)
- Thêm `mob->id != rr_mob_id_pumpkin` vào điều kiện kiểm tra kích hoạt AI aggro khi bị dính đòn cánh hoa/uranium, đảm bảo Pumpkin bị đánh vẫn đứng im như Tree/Cactus.

### 2.4. [Client/System/Interpolation.c](file:///d:/Roff.io/biggRoff.ioV2/Client/System/Interpolation.c)
- Thêm `#include <Shared/StaticData.h>`.
- Khóa nhịp tăng animation timer cho Mob 49, 50, 51:
  ```c
  struct rr_component_mob *mob = rr_simulation_get_mob(this, entity);
  if (mob->id == rr_mob_id_elasmosaurus ||
      mob->id == rr_mob_id_diplodocus ||
      mob->id == rr_mob_id_pumpkin)
  {
      // Nhịp animation cố định tự nhiên, hoàn toàn không bị ảnh hưởng bởi tốc độ di chuyển
      physical->animation_timer += delta * 2.0f;
  }
  else
  {
      physical->animation_timer +=
          (2 * (physical->parent_id % 2) - 1) * delta *
          (fmin(rr_vector_get_magnitude(&physical->lerp_velocity), 20) *
               0.5 +
           1) *
          2;
  }
  ```

### 2.5. [Client/Renderer/RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c)
- Thêm `mob->id != rr_mob_id_pumpkin` vào điều kiện miễn trừ reset modulo `2 * M_PI` để nhịp chớp mắt và nhấp nháy đèn bí ngô chạy liên tục không bị giật khung hình.

### 2.6. [Client/Ui/TitleScreen/EventModal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/EventModal.c)
- **Độ bo góc 5%**: `float corner_radius = h * 0.05f; // 18.0f` áp dụng cho khung panel chính.
- **Dấu 'X' chuẩn Settings Panel**:
  - Vẽ nút `25x25` bo góc `25/4 = 6.25px`, nền đỏ san hô mờ `0x80fc3434`, hover tối `0xff000000, 0.2f`.
  - 2 nét gạch chéo round-cap màu trắng sữa `0xcfffffff`, độ dày nét `25/6 = 4.16px`.
- **Loại bỏ Emoji & Render Procedural Vector**:
  - Tiêu đề header: Vẽ mob Pumpkin thật kế bên dòng chữ `"SPECIAL EVENT EXPEDITIONS"`.
  - Card 1: Gọi `rr_pumpkin_draw(renderer, 0.0f, 1)` với scale `0.32f` hiển thị bí ngô thật sống động.
  - Card 2: Hàm `draw_vector_padlock` tự vẽ ổ khóa vector (vòm quai uốn bezier `0xff8a9ba8`, thân khóa bo góc `0xff4f5d6b`, lỗ khóa keyhole `0xff1c242a`). Nút bấm hiển thị `"COMING SOON"`.
- **Sửa Lỗi Đè Chữ (Text Overlap Fix)**:
  - Mở rộng Card lên `card_w = 484.0f`, dịch text sang `text_x = -card_w * 0.5f + 84.0f`.
  - Nút Action dịch sát lề phải `btn_x = card_w * 0.5f - btn_w * 0.5f - 14.0f`.
  - Chữ mô tả: `"Face wild Pumpkins in the eerie marsh"`. Khoảng cách an toàn giữa text và nút là >70px, hoàn toàn không bị đè lên nhau.

### 2.7. [Client/Ui/TitleScreen/DailyStreak.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/DailyStreak.c)
- Thêm `#include <Client/Assets/Render.h>`.
- Thay thế hàm `draw_pumpkin` cũ bằng việc gọi trực tiếp mob render:
  ```c
  static void draw_pumpkin(struct rr_renderer *renderer, float cx, float cy, float r)
  {
      struct rr_renderer_context_state state;
      rr_renderer_context_state_init(renderer, &state);
      rr_renderer_translate(renderer, cx, cy);
      rr_renderer_scale(renderer, r / 70.0f);
      rr_pumpkin_draw(renderer, 0.0f, 1);
      rr_renderer_context_state_free(renderer, &state);
  }
  ```
  Tất cả các vị trí vẽ Pumpkin trên bảng Daily Streak (rương mốc, icon header, footer badge) đều tự động hiển thị mô hình mob Pumpkin chân thực và đúng tỉ lệ với các thành phần xung quanh.

### 2.8. [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)
- Tăng chuỗi cache-buster lên `?v=20261015110000` cho cả file `.wasm` và `.js` để trình duyệt người chơi luôn nạp mã mới nhất mà không bị lưu cache cũ.

---

## 3. Bằng Chứng Biên Dịch & Trạng Thái Dịch Vụ

### Biên Dịch Server:
```bash
$ ./build_server.sh
[  2%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### Biên Dịch Client WASM:
```bash
$ ./build_client.sh
[  0%] Building C object CMakeFiles/rrolf-client.dir/Ui/TitleScreen/DailyStreak.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/TitleScreen/EventModal.c.obj
[  2%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  3%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### Kiểm Tra Dịch Vụ Mạng:
```powershell
PS> Invoke-WebRequest -Uri https://lorteria.tail94d283.ts.net -UseBasicParsing | Select-Object StatusCode, StatusDescription

StatusCode StatusDescription
---------- -----------------
       200 OK
```

- **Local Port 8080**: Active & Healthy (Python HTTP Server)
- **Game Server Port 1234**: Active & Connected to API Master Server (WebSocket)
- **API Master Server Port 55554**: Active & Healthy (Node.js)
- **Tailscale Funnel Public**: `https://lorteria.tail94d283.ts.net` trả về HTTP 200 OK
