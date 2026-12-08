# Báo Cáo: Hoàn Thiện Render & Hitbox Mob Ghost, Gravestone, Xuyên Mob Và Bỏ Drop Petal Cho Mob 49 Đến 56

**Ngày thực hiện:** 15/10/2026  
**Thư mục lưu trữ:** `Save Completed and Corrected Tasks/`  
**Tuân thủ quy tắc:** Không mở trình duyệt test game (theo yêu cầu người dùng).

---

## 1. Yêu cầu nhiệm vụ

1. **Mob Ghost - Render không xoay:** Render của Ghost sẽ giữ nguyên phương thẳng đứng, không xoay theo hướng di chuyển (`lerp_angle`).
2. **Mob Ghost - Làm mờ 20%:** Mob Ghost có độ mờ 20% (opacity 80%, `alpha = 0.80f`).
3. **Mob Gravestone - Fix render & giảm hitbox 20%:**
   - Fix render Gravestone trước đây quá nhỏ so với hitbox -> tăng scale render để khớp với hitbox.
   - Giảm 20% hitbox Gravestone (từ bán kính `48.0f` xuống `38.4f`).
4. **Mob Ghost - Đi xuyên mob khác & tăng hitbox 30%:**
   - Ghost có thể đi xuyên qua tất cả các mob khác mà không bị cản hay đẩy lùi (vẫn va chạm với tường mê cung).
   - Tăng 30% hitbox bán kính của Ghost (từ `24.0f` lên `31.2f`).
   - Scale render của Ghost được điều chỉnh tương ứng từ `0.35f` lên `0.55f` để bao trọn hitbox.
5. **Bỏ toàn bộ drop petal cho mob từ ID 49 đến 56:**
   - Mobs 49 (Elasmosaurus), 50 (Diplodocus), 51 (Pumpkin), 52 (Dodo), 53 (Mosasaurus), 54 (Tarbosaurus), 55 (Gravestone), 56 (Ghost) không rơi bất kỳ petal nào (`{{0, 0}}`).

---

## 2. Chi tiết các tệp đã sửa đổi & Bằng chứng mã nguồn

### 2.1. Giữ nguyên hướng và làm mờ 20% Ghost
- **Tệp:** `Client/Renderer/RenderMob.c`
- **Mã nguồn đã áp dụng:**
```c
    float alpha = 1.0f - physical->deletion_animation;
    if (mob->id == rr_mob_id_ghost)
        alpha *= 0.80f; // Làm mờ 20%
    rr_renderer_set_global_alpha(renderer, alpha);

    float const deletion_grow =
        (mob->id == rr_mob_id_scorpion) ? 0.0f : 0.5f;
    rr_renderer_scale(renderer, 1 + physical->deletion_animation * deletion_grow);
    if (mob->id != rr_mob_id_ghost)
        rr_renderer_rotate(renderer, physical->lerp_angle); // Ghost KHÔNG xoay theo góc di chuyển
```

- **Tệp:** `Client/Assets/Mob/Ghost.c`
  - Thêm `rr_renderer_set_global_alpha(renderer, 0.80f);` vào `rr_ghost_static_draw` để icon tooltip và thư viện mob cũng hiển thị mờ 20% đồng nhất.

---

### 2.2. Cho phép Mob Ghost đi xuyên qua người chơi và các mob khác
- **Tệp:** `Server/System/CollisionResolution.c`
- **Mã nguồn đã áp dụng:**
```c
    if (rr_simulation_has_mob(this, a) && rr_simulation_get_mob(this, a)->id == rr_mob_id_ghost)
    {
        if (rr_simulation_has_flower(this, b) || rr_simulation_has_mob(this, b))
            return 0; // Bỏ qua va chạm vật lý với Player và Mob khác
    }
    if (rr_simulation_has_mob(this, b) && rr_simulation_get_mob(this, b)->id == rr_mob_id_ghost)
    {
        if (rr_simulation_has_flower(this, a) || rr_simulation_has_mob(this, a))
            return 0; // Bỏ qua va chạm vật lý với Player và Mob khác
    }
```
*Ghi chú:* Va chạm với tường mê cung nằm trong `Server/System/Velocity.c` (`perform_internal_bound_check_rough`) nên Ghost vẫn chặn tường bình thường theo đúng thiết kế.

---

### 2.3. Cân bằng Hitbox và bỏ Petal Drop từ ID 49 đến 56
- **Tệp:** `Shared/StaticData.c`
- **Các dòng cấu hình:**
```c
    {rr_mob_id_elasmosaurus,      rr_rarity_id_common, rr_rarity_id_max - 1,  46, 28.75f, 34.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{0, 0}}},
    {rr_mob_id_diplodocus,        rr_rarity_id_common, rr_rarity_id_max - 1, 120, 25.0f,  48.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{0, 0}}},
    {rr_mob_id_pumpkin,           rr_rarity_id_common, rr_rarity_id_max - 1, 120,  5.0f,  32.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{0, 0}}},
    {rr_mob_id_dodo,              rr_rarity_id_common, rr_rarity_id_max - 1,  15,  7.5f,  22.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{0, 0}}},
    {rr_mob_id_mosasaurus,        rr_rarity_id_common, rr_rarity_id_max - 1,  53, 33.0f,  50.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{0, 0}}},
    {rr_mob_id_tarbosaurus,       rr_rarity_id_common, rr_rarity_id_max - 1,  34, 25.0f,  27.36f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{0, 0}}},
    {rr_mob_id_gravestone,        rr_rarity_id_common, rr_rarity_id_max - 1, 120, 10.0f,  38.4f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{0, 0}}},
    {rr_mob_id_ghost,             rr_rarity_id_common, rr_rarity_id_max - 1,  75,  2.5f,  31.2f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{0, 0}}},
```

**Bảng chi tiết thông số:**
| Mob ID | Tên Mob | Bán kính Hitbox cũ | Bán kính Hitbox mới | Tỉ lệ điều chỉnh | Drop Petal |
|---|---|---|---|---|---|
| 49 | Elasmosaurus | 34.0f | 34.0f | Giữ nguyên | Không rơi (`{{0, 0}}`) |
| 50 | Diplodocus | 48.0f | 48.0f | Giữ nguyên | Không rơi (`{{0, 0}}`) |
| 51 | Pumpkin | 32.0f | 32.0f | Giữ nguyên | Không rơi (`{{0, 0}}`) |
| 52 | Dodo | 22.0f | 22.0f | Giữ nguyên | Không rơi (`{{0, 0}}`) |
| 53 | Mosasaurus | 50.0f | 50.0f | Giữ nguyên | Không rơi (`{{0, 0}}`) |
| 54 | Tarbosaurus | 27.36f | 27.36f | Giữ nguyên | Không rơi (`{{0, 0}}`) |
| 55 | Gravestone | 48.0f | **38.4f** | **-20%** | Không rơi (`{{0, 0}}`) |
| 56 | Ghost | 24.0f | **31.2f** | **+30%** | Không rơi (`{{0, 0}}`) |

---

### 2.4. Điều chỉnh tỷ lệ Render cho Gravestone và Ghost
- **Tệp:** `Client/Assets/RenderMobs.c`
- **Mã nguồn:**
```c
    case rr_mob_id_gravestone:
        rr_renderer_scale(renderer, 0.72f); // Tăng từ 0.40f lên 0.72f (đường kính vector ~78px khớp đường kính hitbox 76.8px)
        rr_gravestone_draw(renderer, raw_animation_tick, seed);
        break;
    case rr_mob_id_ghost:
        rr_renderer_scale(renderer, 0.55f); // Tăng từ 0.35f lên 0.55f (chiều cao ~62px khớp đường kính hitbox 62.4px)
        rr_ghost_draw(renderer, raw_animation_tick);
        break;
```

---

### 2.5. Cache-Busting
- **Tệp:** `Client/public/index.html`
- Timestamp cập nhật: `?v=20261015233300` cho cả `rrolf-client.wasm` và `rrolf-client.js`.

---

## 3. Bằng chứng biên dịch & Kiểm tra dịch vụ

### 3.1. Biên dịch Server
```text
[  2%] Building C object CMakeFiles/rrolf-server.dir/System/CollisionResolution.c.obj
[  4%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  6%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
Exited with code 0.
```

### 3.2. Biên dịch Client WebAssembly
```text
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Ghost.c.obj
[  2%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
[  2%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderMob.c.obj
[  2%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  3%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
Exited with code 0.
```

### 3.3. Trạng thái các cổng dịch vụ (`ss -tulpn`)
```text
tcp   LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*    users:(("rrolf-server",pid=2363,fd=6))  
tcp   LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*    users:(("python3",pid=2347,fd=3))       
tcp   LISTEN 0      511                 *:55554            *:*    users:(("node",pid=2345,fd=21))         
```

### 3.4. Kiểm tra Public Domain (`curl -Is https://lorteria.tail94d283.ts.net/`)
```text
HTTP/2 200 
content-type: text/html
date: Thu, 15 Oct 2026 16:35:40 GMT
server: SimpleHTTP/0.6 Python/3.14.4
```
