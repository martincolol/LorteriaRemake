# Báo Cáo: Tích Hợp Mob Gravestone, Mob Ghost, Tinh Chỉnh Hoạt Ảnh Mobs $\ge 49$ & Kích Thước Tarbosaurus

**Thời gian thực hiện**: 15/10/2026  
**Người thực hiện**: Antigravity Assistant  
**Dự án**: Roff.io (biggRoff.ioV2)  
**Tài liệu quy chuẩn tuân thủ**: [add-new-mob/SKILL.md](file:///d:/Roff.io/biggRoff.ioV2/.agents/skills/add-new-mob/SKILL.md)  
**Trạng thái**: Hoàn tất 100% (Build Server OK, Build Client WASM OK, Game Server Daemon OK, Web Server 200 OK)

---

## 1. Yêu Cầu Của Người Dùng

1. **Mob Gravestone (Bia Mộ - ID 55)**:
   - Máu và sát thương bằng mob `hole ant fire` (`rr_mob_id_ant_fire_hole`): $\text{HP} = 120$, $\text{DMG} = 10.0\text{f}$.
   - Bất động, không thể di chuyển hoặc bị đẩy (giống các mob hole).
   - Cơ chế triệu hồi Ma:
     - Cứ mỗi khi mất 10% máu sẽ tự động triệu hồi 2 mob Ghost (9 mốc: 90%, 80%, 70%, 60%, 50%, 40%, 30%, 20%, 10% $\rightarrow$ 18 Ghost).
     - Nếu người chơi tiêu diệt quá nhanh (one-shot hoặc dồn sát thương sốc), Gravestone vẫn phải triệu hồi bù đủ toàn bộ số Ghost của các mốc chưa kịp kích hoạt.
     - Khi chết, triệu hồi thêm 4 mob Ghost nữa (Tổng cộng khi bị tiêu diệt từ 100% máu: $18 + 4 = 22$ Ghost).
   - Render đầy đủ 3 biến thể theo file HTML `Gravestone Variants`:
     - **Mẫu 1**: Bia Đá Vòm Cổ Rạn Nứt (Cracked Arched Headstone - chữ thập cổ, vết mẻ vòm, bệ đá).
     - **Mẫu 2**: Trụ Đá Obelisk Rạn Nứt (Cracked Runic Obelisk - ấn cổ ngữ hình thoi, chóp nhọn, bệ đá).
     - **Mẫu 3**: Quan Tài Đá Cổ Đại Rạn Nứt (Cracked Stone Sarcophagus - nắp 4 tai, đầu lâu phong ấn).
     - Biến thể được lựa chọn theo `seed % 3`.

2. **Mob Ghost (Ma - ID 56)**:
   - Cơ chế vật lý đặc biệt: Đi xuyên qua người chơi được nhưng không đi xuyên tường.
   - Máu: Bằng 75% máu mob `tree` ($100 \times 0.75 = 75$).
   - Dame: Bằng 50% dame mob `fern` ($5 \times 0.5 = 2.5\text{f}$).
   - Render: Áo choàng ma với 4 tà áo chuyển động lượn sóng bất đối xứng, đôi tay ma trơi đung đưa, nếp gấp vải, khuôn mặt ma quái (mắt chéo, miệng lượn sóng) và 2 đốm lửa ma trơi (soul wisps) bay lơ lửng bồng bềnh 2 bên.

3. **Quy luật hoạt ảnh khi dừng / di chuyển**:
   - Từ mob ID $\ge 49$ trở lên (Elasmosaurus, Diplodocus, Pumpkin, Dodo, Mosasaurus, Tarbosaurus, Gravestone, Ghost) và cả mob T-Rex (`rr_mob_id_trex` = 1):
     - Khi mob dừng lại: Tốc độ hoạt ảnh bị chậm đi 75% (chỉ còn 25% tốc độ).
     - Khi mob di chuyển lại: Tốc độ hoạt ảnh tăng trở lại 100%.

4. **Thu nhỏ Tarbosaurus 10%**:
   - Tỷ lệ render trong [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c) giảm 10%: từ `0.20f` $\rightarrow$ `0.18f`.
   - Bán kính va chạm (hitbox radius) trong [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c) giảm 10%: từ `30.4f` $\rightarrow$ `27.36f`.
   - Scale static preview giảm từ `0.40f` $\rightarrow$ `0.36f`.

---

## 2. Chi Tiết Thực Hiện Mã Nguồn

### 2.1. Cấu hình định danh & Chỉ số tại `Shared/`
- [Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h):
  - Bổ sung `rr_mob_id_gravestone = 55`, `rr_mob_id_ghost = 56`, `rr_mob_id_max = 57`.
- [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
  - Cập nhật `RR_MOB_DATA`:
    - Tarbosaurus: `rad = 27.36f` (nhỏ hơn 10%).
    - Gravestone: `hp = 120`, `dmg = 10.0f`, `rad = 48.0f`, `passive = neutral = aggro = rr_rarity_id_max`.
    - Ghost: `hp = 75`, `dmg = 2.5f`, `rad = 24.0f`, `aggro = rr_rarity_id_unusual`.
  - Cập nhật `RR_MOB_NAMES`: Thêm `"Gravestone"`, `"Ghost"`.
  - Cập nhật `RR_MOB_DESCRIPTIONS`: Thêm mô tả cho ID 55 và 56.
  - Cập nhật `RR_MOB_DIFFICULTY_COEFFICIENTS`: 4 (Gravestone) và 2 (Ghost).
  - Cập nhật các bảng spawn hệ sinh thái (`RR_HELL_CREEK_...`, `RR_GARDEN_...`, `RR_OCEAN_...`, `RR_DESERT_...`, `RR_HALLOWEEN_...`): thiết lập 0 an toàn.

### 2.2. Logic Server (Vật lý, Va chạm & AI)
- [Server/System/CollisionResolution.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/CollisionResolution.c):
  - **Đi xuyên qua người chơi**: Trong hàm `should_entities_collide`:
    ```c
    if ((rr_simulation_has_mob(this, a) && rr_simulation_get_mob(this, a)->id == rr_mob_id_ghost && rr_simulation_has_flower(this, b)) ||
        (rr_simulation_has_mob(this, b) && rr_simulation_get_mob(this, b)->id == rr_mob_id_ghost && rr_simulation_has_flower(this, a)))
        return 0;
    ```
    Bỏ qua toàn bộ lực đẩy và va quệt vật lý giữa Ghost và Người chơi $\rightarrow$ Ghost đi xuyên qua người chơi mượt mà.
    Đồng thời, hàm kiểm tra va chạm tường trong `Velocity.c` vẫn hoạt động nguyên vẹn $\rightarrow$ Ghost không thể xuyên qua tường.
  - **Không bị đẩy (Unpushable Gravestone)**: Trong hàm `is_unpushable_hole`:
    Thêm `id == rr_mob_id_gravestone` giúp Gravestone có khối lượng vô hạn, không bị người chơi, mob hay cánh hoa đẩy xê dịch.
- [Server/MobAi/Hybrid.c](file:///d:/Roff.io/biggRoff.ioV2/Server/MobAi/Hybrid.c) & [Ai.h](file:///d:/Roff.io/biggRoff.ioV2/Server/MobAi/Ai.h):
  - `tick_ai_gravestone(entity, simulation)`:
    - Triệt tiêu vận tốc `velocity = acceleration = 0`.
    - Tính toán mốc 10% máu mất: `steps_target = (int)((1.0f - pct + 0.001f) * 10.0f)`.
    - Khi máu tụt qua mốc mới, sinh ra `(steps_target - mob->spawned_children) * 2` con Ghost với vận tốc văng ra ngoài theo bán kính ngẫu nhiên.
  - `rr_gravestone_spawn_pending(entity, simulation)`:
    - Được gọi khi Gravestone chết trong `Server/System/Health.c`.
    - Nếu bị tiêu diệt quá nhanh (`mob->spawned_children < 9`), tự động bù toàn bộ `(9 - mob->spawned_children) * 2` Ghost còn thiếu.
    - Sinh thêm 4 con Ghost khi chết.
- [Server/System/Ai.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Ai.c):
  - Điều phối `case rr_mob_id_gravestone: tick_ai_gravestone(entity, this); break;`.
  - Điều phối `case rr_mob_id_ghost: tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.85f); break;`.
- [Server/System/Health.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Health.c):
  - Gọi `rr_gravestone_spawn_pending(entity, this)` tại khối xử lý chết của entity.

### 2.3. Client Vector Rendering (WebAssembly)
- [Client/Assets/Mob/Gravestone.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Gravestone.h) & [Gravestone.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Gravestone.c):
  - Tích hợp 100% 3 biến thể vector từ file HTML:
    - Mẫu 1: `draw_grave_variant_1` (Bia vòm chữ thập, vết nứt đa nhánh).
    - Mẫu 2: `draw_grave_variant_2` (Trụ Obelisk ấn thoi).
    - Mẫu 3: `draw_grave_variant_3` (Quan tài nắp 4 tai, phù điêu đầu lâu).
- [Client/Assets/Mob/Ghost.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Ghost.h) & [Ghost.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Ghost.c):
  - Tích hợp 100% hoạt ảnh và hình vẽ từ file HTML:
    - Nhấp nhô `bobY = sinf(t * 2.8f) * 9.0f`, nghiêng `tilt = sinf(t * 1.9f) * 0.045f`.
    - 2 cánh tay vẫy `armFlap`.
    - Áo choàng 4 tà sóng động `w1, w2, w3`.
    - 2 mắt chéo giận dữ ma mị, miệng chữ W.
    - 2 đốm lửa ma trơi (Soul Wisps) bay lơ lửng 2 bên thân.
- [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
  - Tarbosaurus scale giảm 10%: `0.20f` $\rightarrow$ `0.18f`.
  - Gravestone scale `0.40f` gọi `rr_gravestone_draw(renderer, raw_animation_tick, seed)`.
  - Ghost scale `0.35f` gọi `rr_ghost_draw(renderer, raw_animation_tick)`.
  - Đăng ký spritesheet cache cho cả 2 mob trong `rr_renderer_mob_cache_init`.
- [Client/Renderer/RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c):
  - Bổ sung `rr_mob_id_gravestone` và `rr_mob_id_ghost` vào danh sách live rendering và bộ lọc đồng minh.
- [Client/System/Interpolation.c](file:///d:/Roff.io/biggRoff.ioV2/Client/System/Interpolation.c):
  - Với tất cả mob có ID $\ge 49$ và mob T-Rex:
    - Khi dừng lại (`vel <= 0.1f`): Hoạt ảnh chạy ở tốc độ `0.25f` (chậm đi 75%).
    - Khi di chuyển lại: Tốc độ hoạt ảnh tăng mượt mà trở lại `1.0f` (100%).
- [Client/CMakeLists.txt](file:///d:/Roff.io/biggRoff.ioV2/Client/CMakeLists.txt):
  - Thêm `Assets/Mob/Gravestone.c` và `Assets/Mob/Ghost.c`.
- [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html):
  - Tăng mã cache-busting lên `?v=20261015232500`.

---

## 3. Bằng Chứng Biên Dịch & Vận Hành Hệ Thống

### 3.1. Biên dịch Server Game
```bash
$ ./build_server.sh
[100%] Built target rrolf-server
SERVER_BUILD_OK
```
$\rightarrow$ Mã thoát 0.

### 3.2. Biên dịch Client WebAssembly
```bash
$ ./build_client.sh
[ 93%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```
$\rightarrow$ Mã thoát 0.

### 3.3. Trạng thái cổng dịch vụ (Ports)
```text
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*    users:(("rrolf-server",pid=451,fd=6))
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*    users:(("python3",pid=437,fd=3))
LISTEN 0      511                 *:55554            *:*    users:(("node",pid=434,fd=21))
```

### 3.4. Kiểm tra HTTP tên miền công khai
```bash
$ curl -I -s https://lorteria.tail94d283.ts.net/
HTTP/2 200 
content-type: text/html
date: Thu, 15 Oct 2026 16:21:32 GMT
last-modified: Thu, 15 Oct 2026 16:21:03 GMT
server: SimpleHTTP/0.6 Python/3.14.4
content-length: 3032
```
$\rightarrow$ Phản hồi HTTP 200 OK.

---

## 4. Tuân Thủ Quy Định
1. Đã tự động tạo báo cáo đầy đủ có bằng chứng trong thư mục `Save Completed and Corrected Tasks/`.
2. **Tuyệt đối không tự ý test game trên trình duyệt** theo đúng quy định số 2 của người dùng.
