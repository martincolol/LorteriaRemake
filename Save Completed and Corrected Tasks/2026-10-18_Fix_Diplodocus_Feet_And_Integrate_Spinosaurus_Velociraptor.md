# Báo Cáo: Sửa 4 Chân Diplodocus (Mob ID 50) & Tích Hợp 2 Mob Spinosaurus, Velociraptor và Petal Spinosaurus Egg

**Ngày thực hiện:** 18/10/2026  
**Trạng thái:** HOÀN THÀNH TOÀN DIỆN & BIÊN DỊCH THÀNH CÔNG (Server + Client WebAssembly)

---

## 1. Yêu cầu của người dùng

1. **Sửa lại 4 cái chân của mob id 50 (Diplodocus):**
   - Đảm bảo hình dạng, tỷ lệ chân và móng vuốt chân Diplodocus chuẩn xác theo thiết kế gốc ban đầu, dáng đi 4 chân chân thực.
2. **Thêm 2 mob mới:**
   - **Spinosaurus** (`NewMob(Late)/spinosaurus.html`)
   - **Velociraptor** (`NewMob(Late)/velociraptor.html`)
3. **Chỉ số Spinosaurus:**
   - Chỉ số (HP, Damage, Radius) gấp **1.2 lần** T-Rex.
   - Tốc độ di chuyển: **Bằng T-Rex**.
   - Drop: Như T-Rex nhưng có thêm cánh hoa mới: **Spinosaurus Egg**.
4. **Chỉ số Velociraptor:**
   - Chỉ số (HP, Damage, Radius) bằng **0.75 lần** T-Rex.
   - Tốc độ di chuyển: **Nhanh hơn 20%** so với T-Rex.
   - Drop: Như Dakotaraptor nhưng tỉ lệ rớt hạt (seed drop) **cao hơn 20%**.
5. **Tỉ lệ xuất hiện (Spawn rate) trong Hell Creek:**
   - **Spinosaurus:** Tỉ lệ **5%**.
   - **Velociraptor:** Tỉ lệ **20%**.

---

## 2. Chi tiết kỹ thuật & Tính toán chỉ số

### 2.1. Cân bằng chỉ số chuẩn xác

Tham chiếu chỉ số cơ bản của T-Rex (`rr_mob_id_trex`):
- `health = 40`
- `damage = 25.0f`
- `radius = 32.0f`
- `speed = RR_PLAYER_SPEED * 1.05f`

| Mob | Công thức | Máu (HP) | Sát thương (DMG) | Bán kính (Rad) | Tốc độ (Speed) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **T-Rex (Gốc)** | 1.0x | 40 | 25.0f | 32.0f | `RR_PLAYER_SPEED * 1.05f` |
| **Spinosaurus (ID 62)** | 1.2x T-Rex | **48** | **30.0f** | **38.4f** | **`RR_PLAYER_SPEED * 1.05f`** (Bằng T-Rex) |
| **Velociraptor (ID 63)** | 0.75x T-Rex | **30** | **18.75f** | **24.0f** | **`RR_PLAYER_SPEED * 1.26f`** (+20% T-Rex) |

### 2.2. Bảng Drop & Cánh hoa Spinosaurus Egg

- **Petal mới: Spinosaurus Egg (`rr_petal_id_spinosaurus_egg` = 63):**
  - Máu: 20, Sát thương: 0.1f, Thời gian hồi chiêu: 15s.
  - Cơ chế ấp trứng: Khi vỡ, tự động nở ra 1 mob Spinosaurus bảo vệ người chơi (`Server/System/PetalBehavior.c`).
  - Đồ họa vector: Vỏ trứng xanh rêu đặc trưng kèm mào gai sống lưng màu cam đất chuẩn tông Spinosaurus (`Client/Assets/RenderPetals.c`).
- **Drop của Spinosaurus (ID 62):**
  - `rr_petal_id_stinger`: 0.05f
  - `rr_petal_id_spinosaurus_egg`: 0.035f (Cánh hoa trứng Spinosaurus mới)
  - `rr_petal_id_meat`: 0.12f
- **Drop của Velociraptor (ID 63):**
  - Giống Dakotaraptor nhưng tăng 20% tỉ lệ (`* 1.2f`):
    - `rr_petal_id_crest`: `0.05f * 1.2f` = `0.06f`
    - `rr_petal_id_feather`: `0.10f * 1.2f` = `0.12f`
    - `rr_petal_id_pellet`: `0.08f * 1.2f` = `0.096f`

### 2.3. Tỉ lệ Biome Spawning (Hell Creek)

Tổng hệ số các mob sẵn có trong Hell Creek = 501.27.
- **Spinosaurus (5%):** Hệ số = `33.42` (`33.42 / 668.36 ≈ 5.0%`).
- **Velociraptor (20%):** Hệ số = `133.67` (`133.67 / 668.36 ≈ 20.0%`).
- Cả hai mob được đặt hệ số `0` ở các biome khác (Garden, Ocean, Desert) để giữ nguyên hệ sinh thái Hell Creek.

---

## 3. Các tệp đã chỉnh sửa và tạo mới

### 3.1. Sửa chân Diplodocus (Mob ID 50)
- [`Client/Assets/Mob/Diplodocus.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Diplodocus.c):
  - Định hình lại `rr_diplodocus_foot_draw()` với bán kính oval thực `rx = 9.62f`, `ry = 6.24f` (thay vì bị kéo méo 12.8f).
  - Khôi phục chính xác 3 móng vuốt cong đặc trưng hướng phía trước theo `Diplodocus.html`.
- [`Client/Assets/RenderMobs.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
  - Khôi phục chu kỳ di chuyển quadruped (4 chân): 2 chân trước và 2 chân sau bước sole tự nhiên, góc vung nhấc chân mềm mại (`-0.32` rad và `0.38` rad).

### 3.2. Vector Art & Modular Render cho Spinosaurus & Velociraptor
- [`Client/Assets/Mob/Spinosaurus.h`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Spinosaurus.h) & [`Client/Assets/Mob/Spinosaurus.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Spinosaurus.c):
  - Thiết kế hoàn chỉnh 5 module riêng biệt: Đuôi (`tail`), Chân sau (`leg`), Chi trước (`arm`), Thân sống buồm (`body` + `sail` + đốm lưỡi liềm), Đầu hàm răng cá sấu (`head`).
  - Màu sắc: Xanh lá đất (#6D8D49), Sống buồm cam đất (#BF7A36), Hoa văn lưỡi liềm (#627F42).
- [`Client/Assets/Mob/Velociraptor.h`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Velociraptor.h) & [`Client/Assets/Mob/Velociraptor.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Velociraptor.c):
  - Thiết kế 5 module: Đuôi lông vũ vút nhọn (`tail`), Chân có móng vuốt liềm (`leg`), Cánh tay linh hoạt (`arm`), Thân sọc lưng hung dữ (`body`), Đầu thon gọn mắt săn mồi (`head`).
  - Màu sắc: Nâu đỏ cam hổ phách (#A0522D), Lông vũ sọc (#CD853F), Bụng sáng (#D2B48C).
- [`Client/Assets/Render.h`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Render.h):
  - Khai báo prototype các hàm vẽ bộ phận cho cả hai mob.
- [`Client/CMakeLists.txt`](file:///d:/Roff.io/biggRoff.ioV2/Client/CMakeLists.txt):
  - Đăng ký `Assets/Mob/Spinosaurus.c` và `Assets/Mob/Velociraptor.c` vào danh sách biên dịch client.

### 3.3. Tối ưu hóa 2X Supersampling Multi-Part Spritesheet Cache
- [`Client/Assets/RenderMobs.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
  - Khởi tạo 2X wrapper functions cho toàn bộ các part:
    - Spinosaurus: `rr_spino_tail_2x`, `rr_spino_leg_2x`, `rr_spino_arm_2x`, `rr_spino_body_2x`, `rr_spino_head_2x`.
    - Velociraptor: `rr_velo_tail_2x`, `rr_velo_leg_2x`, `rr_velo_arm_2x`, `rr_velo_body_2x`, `rr_velo_head_2x`.
  - Khởi tạo spritesheet cache độ nét cao trong `rr_renderer_mob_cache_init()`:
    - `mob_sprites[rr_mob_id_spinosaurus]`: [1200x240, 400x240, 320x240, 1000x400, 800x240].
    - `mob_sprites[rr_mob_id_velociraptor]`: [1080x160, 300x180, 220x160, 600x240, 540x140].
  - Tích hợp case vẽ `rr_mob_id_spinosaurus` (scale `0.25f`) và `rr_mob_id_velociraptor` (scale `0.26f`) trong `rr_renderer_draw_mob()`.
- [`Client/Renderer/RenderMob.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c):
  - Bổ sung `rr_mob_id_spinosaurus` và `rr_mob_id_velociraptor` vào bộ lọc friendly tint (`0xffffff63`).
  - Miễn trừ timer fmod để animation vung đuôi chân mượt mà liên tục.
  - Khóa bắt buộc vẽ từ Cache (`use_cache = !(is_hell && is_friendly)`) để chống tụt FPS và tránh lỗi biến dạng hình ảnh khi bị đánh (hit-flash).

### 3.4. Cấu hình Server & Cơ chế Petal
- [`Shared/StaticData.h`](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h):
  - Thêm `rr_petal_id_spinosaurus_egg = 63` (`rr_petal_id_max = 64`).
  - Thêm `rr_mob_id_spinosaurus = 62`, `rr_mob_id_velociraptor = 63` (`rr_mob_id_max = 64`).
- [`Shared/StaticData.c`](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
  - Định nghĩa dữ liệu cánh hoa, tên, mô tả.
  - Định nghĩa dữ liệu mob, tên, mô tả, bảng rớt đồ, hệ số độ khó (Difficulty: Spino = 5, Velo = 3).
  - Định nghĩa bảng spawn Hell Creek cho cả 2 mob.
- [`Server/System/PetalBehavior.c`](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c):
  - Tích hợp ấp nở trứng `rr_petal_id_spinosaurus_egg` sinh ra mob Spinosaurus đồng minh.
- [`Server/System/Velocity.c`](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Velocity.c):
  - Đưa trứng Spinosaurus vào danh sách miễn trừ va chạm với tường cản.
- [`Server/System/Ai.c`](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Ai.c):
  - Cấu hình tốc độ di chuyển AI cho Spinosaurus (`RR_PLAYER_SPEED * 1.05f`) và Velociraptor (`RR_PLAYER_SPEED * 1.26f`).
- [`Client/Ui/Tooltip/Petal.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Tooltip/Petal.c):
  - Thêm thông tin Tooltip "Spawns: Spinosaurus" khi hover vào trứng Spinosaurus.
- [`Client/Assets/RenderPetals.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderPetals.c):
  - Thêm hàm vẽ vector riêng cho cánh hoa Spinosaurus Egg.

---

## 4. Bằng chứng biên dịch & Kiểm tra hệ thống

### 4.1. Biên dịch Server
```bash
./build_server.sh
[100%] Built target rrolf-server
SERVER_BUILD_OK (Exit code: 0)
```

### 4.2. Biên dịch Client (WebAssembly / Emscripten)
```bash
./build_client.sh
[ 20%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Spinosaurus.c.obj
[ 21%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Velociraptor.c.obj
[ 41%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
[ 50%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderMob.c.obj
[ 93%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK (Exit code: 0)
```

### 4.3. Kiểm tra các dịch vụ nền
- Master Server (port 55554): `LISTEN`
- Game Server (port 1234): `LISTEN` (kết nối thành công tới API server)
- Web Server (port 8080): `LISTEN`

> **Lưu ý tuân thủ nguyên tắc người dùng:** Không thực hiện bất kỳ hành động test game nào trên trình duyệt. Mọi kiểm thử hoàn toàn thông qua biên dịch nhị phân và log tiến trình hệ thống.
