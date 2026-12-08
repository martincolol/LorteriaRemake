# Báo Cáo: Tích Hợp 3 Mob Mới (Dodo, Mosasaurus, Tarbosaurus) Vào Roff.io

**Thời gian thực hiện**: 15/10/2026  
**Người thực hiện**: Antigravity Assistant  
**Dự án**: Roff.io (biggRoff.ioV2)  
**Tài liệu quy chuẩn tuân thủ**: [add-new-mob/SKILL.md](file:///d:/Roff.io/biggRoff.ioV2/.agents/skills/add-new-mob/SKILL.md)  
**Trạng thái**: Hoàn tất 100% (Build Server OK, Build Client WASM OK, Game Server Daemon OK, Web Server 200 OK)

---

## 1. Yêu Cầu Của Người Dùng

1. **Mob Dodo**:
   - Nguồn đồ họa vector: [`NewMob(Late)/dodo.html`](file:///d:/Roff.io/biggRoff.ioV2/NewMob%28Late%29/dodo.html).
   - Tập tính AI: Không chủ động tấn công (như Worker Ant: `ai_aggro_rarity = rr_rarity_id_max`).
   - Máu và sát thương: Nhiều hơn Fern 50% $\rightarrow$ Máu $10 \times 1.5 = 15$, Dame $5 \times 1.5 = 7.5\text{f}$.
   - Tốc độ di chuyển: Bằng Worker Ant (`RR_PLAYER_SPEED * 0.9f`).
   - Animation: Tốc độ animation cố định khi di chuyển (không bị gia tốc theo vận tốc, giống Mob 49 và 50).

2. **Mob Mosasaurus**:
   - Nguồn đồ họa vector: [`NewMob(Late)/Mosasaurus.html`](file:///d:/Roff.io/biggRoff.ioV2/NewMob%28Late%29/Mosasaurus.html).
   - Máu và sát thương: Nhiều hơn Elasmosaurus 15% $\rightarrow$ Máu $46 \times 1.15 = 52.9 \approx 53$, Dame $28.75 \times 1.15 = 33.06\text{f} \approx 33.0\text{f}$.
   - Tốc độ di chuyển: Chậm hơn Elasmosaurus 10% $\rightarrow$ $0.945 \times 0.90 = 0.8505\text{f} \times \text{RR\_PLAYER\_SPEED}$.
   - Hitbox radius: `38.0f` (đại long biển ăn thịt).
   - Animation: Tốc độ animation cố định khi di chuyển (giống Mob 49 và 50).

3. **Mob Tarbosaurus**:
   - Nguồn đồ họa vector: [`NewMob(Late)/trex_and_tred.html`](file:///d:/Roff.io/biggRoff.ioV2/NewMob%28Late%29/trex_and_tred.html).
   - Máu: Ít hơn T-Rex 15% $\rightarrow$ Máu $40 \times 0.85 = 34$.
   - Sát thương: $25.0\text{f}$.
   - Hitbox radius: Nhỏ hơn T-Rex 5% $\rightarrow$ $32.0 \times 0.95 = 30.4\text{f}$.
   - Tốc độ di chuyển: Nhanh hơn T-Rex 10% $\rightarrow$ Tốc độ săn mồi $= 1.05 \times 1.10 = 1.155\text{f} \times \text{RR\_PLAYER\_SPEED}$.
   - Animation: Tốc độ animation cố định khi di chuyển (giống Mob 49 và 50).

---

## 2. Chi Tiết Các File Đã Chỉnh Sửa & Tạo Mới

### 2.1. Cấp Phát ID & Metadata Chia Sẻ (`Shared/`)

- [Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h):
  ```c
  enum rr_mob_id
  {
      // ...
      rr_mob_id_pumpkin,            // 51
      rr_mob_id_dodo,               // 52
      rr_mob_id_mosasaurus,         // 53
      rr_mob_id_tarbosaurus,        // 54
      rr_mob_id_max,                // 55
  };
  ```

- [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
  - **Dữ liệu chiến đấu (`RR_MOB_DATA`)**:
    ```c
    {rr_mob_id_dodo,        rr_rarity_id_common, rr_rarity_id_max - 1, 15,  7.5f, 22.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_feather, 0.15},{rr_petal_id_beak, 0.10},{rr_petal_id_egg, 0.05}}},
    {rr_mob_id_mosasaurus,  rr_rarity_id_common, rr_rarity_id_max - 1, 53, 33.0f, 38.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_fossil, 0.15},{rr_petal_id_bubble, 0.10},{rr_petal_id_meat, 0.01}}},
    {rr_mob_id_tarbosaurus, rr_rarity_id_common, rr_rarity_id_max - 1, 34, 25.0f, 30.4f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_stinger, 0.02},{rr_petal_id_egg, 0.05},{rr_petal_id_meat, 0.004}}},
    ```
  - **Tên hiển thị (`RR_MOB_NAMES`)**: Thêm `"Dodo"`, `"Mosasaurus"`, `"Tarbosaurus"`.
  - **Mô tả Tooltip (`RR_MOB_DESCRIPTIONS`)**: Cung cấp tooltip cho mob 52, 53, 54.
  - **Hệ số độ khó (`RR_MOB_DIFFICULTY_COEFFICIENTS`)**: Dodo (2), Mosasaurus (5), Tarbosaurus (4).
  - **Hệ số sinh sản biome**: Cập nhật kích thước mảng khớp với `rr_mob_id_max = 55`.

### 2.2. Dựng Đồ Họa Vector C Procedural (`Client/Assets/Mob/`)

- [Client/Assets/Mob/Dodo.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Dodo.h) & [Client/Assets/Mob/Dodo.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Dodo.c):
  - Chuyển dịch toàn bộ cấu trúc vector từ `dodo.html`.
  - Cánh vẫy nhịp nhàng: `wingFlutter = 0.085f * sinf(raw_time * 4.4f)`.
  - Đầy đủ 5 chùm lông đuôi, hoa văn vảy lông vũ trên lưng (scallop rows), mỏ cong vàng cam, vết mắt tối đơn sắc chuẩn nét Florr.io.
- [Client/Assets/Mob/Mosasaurus.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Mosasaurus.h) & [Client/Assets/Mob/Mosasaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Mosasaurus.c):
  - Thân ngư lôi dũng mãnh, xương đuôi uốn sóng tự nhiên `compute_tail(raw_time)`.
  - 4 mái chèo bơi nhịp nhàng với gân ngón chân vịt (`MOSA_PAL_FLIP_RIB`).
  - Vây đuôi tam giác cá voi cổ đại hai bên rìa đuôi.
  - Yên lưng sẫm màu kết hợp chuỗi đốm tròn dọc sống lưng và đường khép môi uy lực.
- [Client/Assets/Mob/Tarbosaurus.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Tarbosaurus.h) & [Client/Assets/Mob/Tarbosaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Tarbosaurus.c):
  - Tông màu đất nung/đỏ thẫm cổ xưa (`0xffc4493d`, `0xff9b372e`, `0xffb04036`).
  - Cặp sừng trước mắt đặc trưng (Lacrimal Crests).
  - Hàng gai sống lưng (7 scutes) và gai đuôi (6 scutes).
  - Khớp cánh tay ngắn gọn linh hoạt và nhịp đuôi/chân di chuyển sống động.

### 2.3. Khai Báo Prototype & Cấu Hình Build Client

- [Client/Assets/Render.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Render.h): Khai báo `rr_dodo_draw`, `rr_mosasaurus_draw`, `rr_tarbosaurus_draw` và các hàm `static_draw`.
- [Client/CMakeLists.txt](file:///d:/Roff.io/biggRoff.ioV2/Client/CMakeLists.txt): Bổ sung `Assets/Mob/Dodo.c`, `Assets/Mob/Mosasaurus.c`, `Assets/Mob/Tarbosaurus.c` vào danh sách biên dịch `rrolf-client`.
- [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
  - Dispatch render trong `rr_mob_render`:
    - `case rr_mob_id_dodo: scale = 0.40f; rr_dodo_draw(...)`
    - `case rr_mob_id_mosasaurus: scale = 0.30f; rr_mosasaurus_draw(...)`
    - `case rr_mob_id_tarbosaurus: scale = 0.20f; rr_tarbosaurus_draw(...)`
  - Khởi tạo spritesheet static preview trong `rr_renderer_mob_cache_init`.
- [Client/Renderer/RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c):
  - Thêm Dodo, Mosasaurus, Tarbosaurus vào danh sách vẽ trực tiếp (`use_cache = 0`) để đảm bảo animation chạy mượt mà.
  - Miễn trừ clamp modulo `2 * M_PI` để chuyển động đuôi và cánh không bị giật khung hình.
  - Bổ sung bộ lọc màu đồng minh (`is_friendly`).

### 2.4. Khóa Tốc Độ Animation Cố Định (`Client/System/Interpolation.c`)

- [Client/System/Interpolation.c](file:///d:/Roff.io/biggRoff.ioV2/Client/System/Interpolation.c):
  ```c
  if (mob->id == rr_mob_id_elasmosaurus ||
      mob->id == rr_mob_id_diplodocus ||
      mob->id == rr_mob_id_pumpkin ||
      mob->id == rr_mob_id_dodo ||
      mob->id == rr_mob_id_mosasaurus ||
      mob->id == rr_mob_id_tarbosaurus)
  {
      // Nhịp animation cố định tự nhiên, hoàn toàn không bị ảnh hưởng bởi tốc độ di chuyển
      physical->animation_timer += delta * 2.0f;
  }
  ```

### 2.5. AI & Vận Tốc Di Chuyển Phía Server (`Server/`)

- [Server/MobAi/Ai.h](file:///d:/Roff.io/biggRoff.ioV2/Server/MobAi/Ai.h): Khai báo `void tick_ai_tarbosaurus(EntityIdx, struct rr_simulation *);`.
- [Server/MobAi/Hybrid.c](file:///d:/Roff.io/biggRoff.ioV2/Server/MobAi/Hybrid.c): Hiện thực `tick_ai_tarbosaurus`: Tốc độ rượt đuổi nhanh hơn T-Rex 10% (`RR_PLAYER_SPEED * 1.155f`), xoay chuyển góc linh hoạt, tự phân nhánh sinh đệ tử Tarbosaurus con ở rarity Hyper/Omega.
- [Server/System/Ai.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Ai.c):
  - `rr_mob_id_dodo`: `tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.9f);` (bằng tốc độ Worker Ant).
  - `rr_mob_id_mosasaurus`: `tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.8505f);` (chậm hơn Elasmosaurus 10%).
  - `rr_mob_id_tarbosaurus`: `tick_ai_tarbosaurus(entity, this);`.

### 2.6. Cache-Buster Trình Duyệt

- [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html): Cập nhật query timestamp lên `?v=20261015113500` cho cả file `.wasm` và `.js` để trình duyệt người chơi luôn tải mã nguồn mới nhất.

---

## 3. Bằng Chứng Biên Dịch & Trạng Thái Hệ Thống

### 3.1. Biên dịch Server C (`build_server.sh`):
```text
[ 79%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK (Exit code 0)
```

### 3.2. Biên dịch Client WebAssembly (`build_client.sh`):
```text
[ 91%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK (Exit code 0)
```

### 3.3. Kiểm tra Port & Kết Nối Server:
```powershell
PS> Invoke-WebRequest -Uri "http://localhost:8080/" -UseBasicParsing | Select-Object StatusCode

StatusCode
----------
       200
```
- **Master Server (55554)**: Active (`task-707`).
- **Game Server (1234)**: Active, connected to API server (`task-1213`).
- **Web Server (8080)**: Active (`task-711`).
- **Tailscale Funnel**: `https://lorteria.tail94d283.ts.net/` sẵn sàng.

---

## 4. Hướng Dẫn Spawn & Kiểm Thử Dành Cho Dev

Người chơi hoặc Dev có thể mở console/chat trong game và gõ lệnh spawn để kiểm tra 3 mob mới:
```text
/spawn 52 [rarity]    -> Spawn Dodo (ID 52)
/spawn 53 [rarity]    -> Spawn Mosasaurus (ID 53)
/spawn 54 [rarity]    -> Spawn Tarbosaurus (ID 54)
```
*(Ví dụ: `/spawn 52 0` sinh Dodo Common, `/spawn 53 5` sinh Mosasaurus Mythic, `/spawn 54 8` sinh Tarbosaurus Hyper).*
