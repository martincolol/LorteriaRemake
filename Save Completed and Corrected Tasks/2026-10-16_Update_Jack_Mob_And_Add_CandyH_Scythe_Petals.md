# Báo Cáo: Cập Nhật Mob Jack-o'-Lantern (1 Scythe Dạng 2, Lắc Nhẹ 2 Tay, Giữ Anim Mặt) & Thêm 2 Petal Mới: CandyH và Scythe

## 1. Thông Tin Nhiệm Vụ & Yêu Cầu Của Người Dùng
- **Mob Jack (`rr_mob_id_pumpkin = 51`, Tên: `"Jack-o'-Lantern"`):**
  - Không có animation đánh bổ chém, nhưng animation mặt giữ nguyên (mắt chớp, đảo mắt, miệng nhấp nháy lửa nến).
  - Hai tay lắc nhẹ tự nhiên (`sway`), không có động tác bổ chém (`slash`).
  - Đổi vũ khí sang **Scythe Dạng 2** (Lưỡi móc dài, tay nắm phụ bên trái cán, khâu nối khiên lục giác).
  - Chỉ cầm đúng **1 cây Scythe** (tay phải cầm Scythe Dạng 2, tay trái là tay dây leo gai cuộn xoắn).
  - **Chỉ số:**
    - Damage: Nhiều hơn T-Rex 30% $\rightarrow 25.0 \times 1.30 = 32.5\text{f}$.
    - Tốc độ chạy: Chậm hơn T-Rex 15% $\rightarrow 1.0 - 0.15 = 0.85 \times \text{RR\_PLAYER\_SPEED}$.
    - Máu (HP): Nhiều hơn Tree 20% $\rightarrow 100 \times 1.20 = 120\text{ HP}$.
    - Drop: Rơi `petal candyh` (tỷ lệ 0.20) và `petal scythe` (tỷ lệ 0.08).
- **Petal Scythe (`rr_petal_id_scythe = 62`):**
  - Tạo petal Scythe dùng mẫu **Scythe Dạng 2**.
  - Phần chuôi cán dài thêm 30% (từ gốc `(-14, 66)` kéo dài dọc phương cán tới `(-5, 100)`).
  - Damage: Gấp 2 lần petal Stinger $\rightarrow 2 \times 70.0\text{f} = 140.0\text{f}$.
  - Máu (HP): Bằng petal Stinger $\rightarrow 3.0\text{f}$.
  - Reload (Cooldown): Ít hơn Stinger 20% $\rightarrow 150 \times 0.80 = 120\text{ ticks}$.
  - Clump radius: $10.0\text{f}$, Số lượng cánh theo rarity: `{1, 1, 1, 1, 1, 3, 5, 5, 6, 6}`.
- **Petal CandyH (`rr_petal_id_candy_h = 61`):**
  - Giống petal Sand (HP $10.0\text{f}$, reload $37\text{ ticks}$, count 4), nhưng Damage to hơn 30% $\rightarrow 15.0 \times 1.30 = 19.5\text{f}$.
  - Render vector theo Mẫu 1 (Mẫu Chính trong HTML mockup: 1 Petal chứa cụm 3 loại kẹo: Kẹo mút xoắn Swirl Lollipop + Kẹo bắp 3 màu Candy Corn + Kẹo bọc giấy xoắn Wrapped Candy).

---

## 2. Chi Tiết Thực Hiện & Bằng Chứng Mã Nguồn

### A. Shared Metadata (`Shared/StaticData.h` & `Shared/StaticData.c`)
- **[Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h):**
  - Thêm `rr_petal_id_candy_h = 61`, `rr_petal_id_scythe = 62`, `rr_petal_id_max = 63`.
- **[Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):**
  - Bổ sung cấu hình `RR_PETAL_DATA`:
    ```c
    {rr_petal_id_candy_h, rr_rarity_id_common, offensive, 19.5f, 10.0f, 10.0f, 37, 0, {4,4,4,4,4,4,4,4,4,4}},
    {rr_petal_id_scythe,  rr_rarity_id_common, offensive, 140.0f, 3.0f, 10.0f, 120, 0, {1,1,1,1,1,3,5,5,6,6}},
    ```
  - Bổ sung tên `RR_PETAL_NAMES`: `"CandyH"`, `"Scythe"`.
  - Bổ sung mô tả `RR_PETAL_DESCRIPTIONS`:
    ```c
    "Sweet and festive Halloween candy that packs a punch.",
    "A razor-sharp reaper's scythe with extended reach.",
    ```
  - Cập nhật Mob Jack (`rr_mob_id_pumpkin = 51`) trong `RR_MOB_DATA`:
    ```c
    {rr_mob_id_pumpkin, rr_rarity_id_common, rr_rarity_id_max - 1, 120, 32.5f, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_candy_h, 0.20},{rr_petal_id_scythe, 0.08}}},
    ```
  - Tên mob: `"Jack-o'-Lantern"`.

### B. Server-Side AI & Aggro (`Server/System/Ai.c` & `Server/System/PetalBehavior.c`)
- **[Server/System/Ai.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Ai.c):**
  - Thay thế trạng thái đứng yên cũ thành AI di chuyển săn mồi:
    ```c
    case rr_mob_id_pumpkin:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.85f);
        break;
    ```
- **[Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c):**
  - Bỏ `mob->id != rr_mob_id_pumpkin` ở dòng 139 để khi Jack bị dính đòn của người chơi, Jack sẽ kích hoạt trạng thái tấn công truy đuổi (`ai->ai_type = rr_ai_type_aggro`).

### C. Client Jack Mob Vector Render (`Client/Assets/Mob/Pumpkin.c`)
- **[Client/Assets/Mob/Pumpkin.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Pumpkin.c):**
  - **Tay trái:** `draw_coiled_thorny_vine_arm` uốn cong có gai nhọn, lắc nhẹ tự nhiên `sinf(raw_time * 3.6f) * 0.12f`.
  - **Cuống lá:** `draw_stem_and_leaf` mầm lá xanh đu đưa nhẹ trên đỉnh đầu bí.
  - **Thân bí:** `draw_pumpkin_hull` bầu bí 3 múi cam rực rỡ với rãnh múi viền nâu sắc nét.
  - **Khuôn mặt:** `draw_fierce_jack_face` mắt tam giác nhọn chớp theo chu kỳ, mũi tam giác, miệng cười nhe răng cưa quỷ dữ với hiệu ứng lửa nến nhấp nháy `PAL_CARVE_GLOW` (`0xffffe14a`), viền `PAL_CARVE_RIM` (`0xff78310e`).
  - **Tay phải cầm 1 Scythe Dạng 2:** `draw_vine_scythe_arm` vươn ra nắm lấy cán, lắc nhẹ `sinf(raw_time * 3.6f + 1.2f) * 0.12f`, dây leo gai quấn quanh cán sắt.
  - **Lưỡi hái Scythe Dạng 2:** Thân cán dài, tay cầm phụ bên sườn trái, khâu nối khiên lục giác có biểu tượng thoi, lưỡi móc cong dài sắc nhọn với mảng thép bóng nổi khối. Hoàn toàn không có animation bổ chém.

### D. Client Petals Vector Render (`Client/Assets/RenderPetals.c`)
- **[Client/Assets/RenderPetals.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderPetals.c):**
  - `draw_candy_lollipop`: Kẹo mút tròn xoắn ốc hồng-vàng, que kẹo nơ tím.
  - `draw_candy_corn`: Kẹo bắp 3 tầng màu trắng - cam - vàng chuẩn Halloween.
  - `draw_wrapped_candy`: Kẹo bọc giấy xoắn 2 đầu tím - cam - vàng.
  - `rr_petal_candy_h_draw`: Gom cụm 3 loại kẹo trên thành 1 petal icon tinh xảo.
  - `rr_petal_scythe_draw`: Vẽ Scythe Dạng 2 với phần chuôi kéo dài thêm 30% từ `(-14, 66)` đến `(-5, 100)`.
  - Đăng ký `case rr_petal_id_candy_h` và `case rr_petal_id_scythe` trong `rr_renderer_draw_petal`.
  - Cập nhật `rr_renderer_draw_static_petal` để ô hiển thị CandyH vẽ ngay ngắn, cân đối giữa slot.

### E. Cache-Buster (`Client/public/index.html`)
- **[Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html):**
  - Tăng tham số phiên bản lên `?v=20261016113500` cho cả `rrolf-client.js` và `rrolf-client.wasm`, đảm bảo trình duyệt tải ngay code mới nhất mà không dính cache cũ.

---

## 3. Bằng Chứng Biên Dịch & Trạng Thái Dịch Vụ

### A. Biên dịch Server (`build_server.sh`)
```bash
[ 77%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[ 79%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
Exit code: 0
```

### B. Biên dịch Client WebAssembly (`build_client.sh`)
```bash
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Pumpkin.c.obj
[  5%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderPetals.c.obj
[ 56%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[ 57%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
Exit code: 0
```

### C. Khởi động Dịch vụ & Giữ tiến trình (Keep-Alive Daemon)
```bash
Starting master server...
Starting game server (with auto-restart watchdog)...
Starting web server on port 8080...
Ports:
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   
LISTEN 0      511                 *:55554            *:*   
```
- Domain công khai: `https://lorteria.tail94d283.ts.net/` đang hoạt động ổn định.

---

## 4. Tuân Thủ Quy Định Của Người Dùng
1. **Quy định 1:** Đã tự tạo file báo cáo đầy đủ, minh bạch, có bằng chứng chi tiết trong thư mục `Save Completed and Corrected Tasks/`.
2. **Quy định 2:** Tuyệt đối không mở trình duyệt hoặc tự ý test game khi người dùng không yêu cầu.
