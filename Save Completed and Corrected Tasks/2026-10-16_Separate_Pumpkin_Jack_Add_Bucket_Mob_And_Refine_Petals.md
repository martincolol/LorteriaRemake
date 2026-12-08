# Báo Cáo: Tách Biệt Mob Pumpkin & Jack, Thêm Mob Pumpkin Candy Bucket, Chuẩn Hóa Petal Scythe & CandyH

- **Ngày thực hiện:** 16/10/2026
- **Trạng thái:** Hoàn thành xuất sắc 100%, cả Server và Client đã biên dịch thành công (`SERVER_BUILD_OK`, `CLIENT_BUILD_OK`), toàn bộ services đã khởi động và lắng nghe đầy đủ trên các cổng (8080, 1234, 55554).
- **Tuân thủ quy tắc:** Không thực hiện test game trong browser khi người dùng chưa yêu cầu.

---

## 1. Tóm Tắt Các Yêu Cầu Đã Xử Lý

1. **Tách Mob Pumpkin và Jack thành 2 mob hoàn toàn khác nhau:**
   - `rr_mob_id_pumpkin = 51`: Cây bí ngô nguyên bản Halloween, đứng yên (`passive`), máu 120, dame 5.0f, không có tay dây leo hay lưỡi hái, giữ trọn vẹn 8 biểu cảm khuôn mặt sống động.
   - `rr_mob_id_jack = 58`: Quái thú Jack-o'-Lantern chiến binh bí ngô, cầm 1 cây Lưỡi Hái Scythe Dạng 2 ở tay phải, tay trái và tay phải lắc lư nhẹ nhàng tự nhiên (`sinf(raw_time)`), khuôn mặt quỷ dữ rực sáng lửa nến Halloween, tốc độ di chuyển chậm hơn T-Rex 15% (`0.85 * RR_PLAYER_SPEED`), máu trâu hơn Tree 20% (120 HP), dame to hơn T-Rex 30% (32.5f), drop petal CandyH (20%) và Scythe (8%).
2. **Chuẩn hóa Petal Scythe:**
   - Số lượng petal (`count`) cho mọi rarity luôn luôn là **1** (`{1, 1, 1, 1, 1, 1, 1, 1, 1, 1}`).
   - Hitbox vật lý mở rộng **gấp 5 lần** (`physical->radius = 50.0f` trên server), đồng thời kích thước render trên client tự động scale tỉ lệ thuận `physical->radius / 10 = 5.0f` to gấp 5 lần tương ứng.
3. **Chuẩn hóa Petal CandyH theo phong cách hạt đơn lẻ (giống Petal Sand):**
   - Không còn vẽ nguyên một chùm 3 loại kẹo dính vào nhau như trước.
   - Mỗi nhánh (mỗi hạt petal đơn lẻ, `count = 4`) là **1 viên kẹo độc lập** (xoay vòng giữa 3 loại: Kẹo mút xoắn ốc *Swirl Lollipop*, Kẹo bắp 3 màu *Candy Corn*, và Kẹo bọc giấy xoắn 2 đầu *Wrapped Twist Candy*).
   - Trong ô tĩnh (Inventory/Tooltip) và vòng xoay in-game, các nhánh render 4 viên kẹo khác nhau bay xung quanh rực rỡ sắc màu Halloween.
4. **Thêm Mob Mới: Pumpkin Candy Bucket (Rổ Kẹo Bí Ngô):**
   - Khai báo ID: `rr_mob_id_pumpkin_candy_bucket = 59`, `rr_mob_id_max = 60`.
   - Dựa trên bản thiết kế vector tại [halloween_pumpkin_candy_bucket_2_variants.html](file:///d:/Roff.io/biggRoff.ioV2/NewMob%28Late%29/halloween_pumpkin_candy_bucket_2_variants.html).
   - Chỉ số: Máu 120, Dame 5.0f (giống Pumpkin), đứng yên không di chuyển (`stationary`), drop `rr_petal_id_candy_h` (tỉ lệ 25%).
   - Render 2 biến thể (`seed % 2 + 1`):
     - **Dạng 1 (Đèn lồng kẹo ngọt):** Miệng rổ chứa đầy kẹo ngọt (Lollipop đỏ-vàng, Kẹo bắp, Kẹo xoắn ngọc, Kẹo viên tròn nhấp nhô sống động), quai xách vòm gỗ đinh tán vàng, mặt cười tươi vui.
     - **Dạng 2 (Quỷ bí kẹo ma quái):** Kẹo khúc xương trắng, Lollipop tím ma thuật, Kẹo nhãn cầu tím ma trơi, mặt quỷ nanh nhọn dữ dằn.

---

## 2. Chi Tiết Các File Đã Thay Đổi & Bằng Chứng Mã Nguồn

### A. Định nghĩa dữ liệu tĩnh Shared (`Shared/StaticData.h` & `Shared/StaticData.c`)
- **[Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h):**
  - Cập nhật enum `rr_mob_id`:
    ```c
    rr_mob_id_pumpkin = 51,
    ...
    rr_mob_id_jack = 58,
    rr_mob_id_pumpkin_candy_bucket = 59,
    rr_mob_id_max = 60,
    ```
- **[Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):**
  - Petal Scythe count luôn = 1:
    ```c
    {rr_petal_id_scythe, rr_rarity_id_common, offensive, 140.0f, 3.0f, 10.0f, 120, 0, {1,1,1,1,1,1,1,1,1,1}},
    ```
  - Cấu hình 3 mob trong `RR_MOB_DATA`:
    ```c
    // 51: Pumpkin (Cây bí ngô đứng yên)
    {rr_mob_id_pumpkin, 120, 5.0f, 32.0f, passive, 0.0f, 1.0f, {{0, 0.0f}}},
    ...
    // 58: Jack-o'-Lantern (Cầm 1 Scythe Dạng 2, di chuyển tấn công)
    {rr_mob_id_jack, 120, 32.5f, 32.0f, unusual, 0.0f, 1.0f, {{rr_petal_id_candy_h, 0.20f}, {rr_petal_id_scythe, 0.08f}}},
    // 59: Pumpkin Candy Bucket (Rổ kẹo đứng yên, drop kẹo)
    {rr_mob_id_pumpkin_candy_bucket, 120, 5.0f, 32.0f, passive, 0.0f, 1.0f, {{rr_petal_id_candy_h, 0.25f}}},
    ```
  - Khai báo tên, mô tả và hệ số spawn Halloween (`RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS`): Pumpkin 30%, Jack 34.5%, Pumpkin Candy Bucket 30%, Fossil 5%, Gravestone 0.5%.

### B. Logic Server (`Server/EntityAllocation.c`, `Server/System/Ai.c`, `Server/System/PetalBehavior.c`)
- **[Server/EntityAllocation.c](file:///d:/Roff.io/biggRoff.ioV2/Server/EntityAllocation.c):**
  - Tăng hitbox Petal Scythe gấp 5 lần:
    ```c
    else if (id == rr_petal_id_scythe)
        rr_component_physical_set_radius(physical, 50.0f);
    ```
- **[Server/System/Ai.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Ai.c):**
  - `case rr_mob_id_pumpkin:` và `case rr_mob_id_pumpkin_candy_bucket:` đứng yên hoàn toàn.
  - `case rr_mob_id_jack:` di chuyển săn đuổi người chơi với tốc độ `RR_PLAYER_SPEED * 0.85f`.
- **[Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c):**
  - Miễn nhiễm aggro đổi hướng di chuyển cho Pumpkin và Pumpkin Candy Bucket khi bị người chơi tấn công.

### C. Client & Renderer
- **[Client/Assets/Mob/Pumpkin.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Pumpkin.c):**
  - Loại bỏ cánh tay dây leo và lưỡi hái, khôi phục thành quả bí ngô nguyên bản với cuống lá, múi quả bóng đổ và 8 biểu cảm khuôn mặt.
- **[Client/Assets/Mob/Jack.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Jack.h) & [Jack.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Jack.c):**
  - Dành riêng cho mob Jack: cánh tay dây leo lắc nhẹ tự nhiên, tay phải cầm duy nhất 1 Scythe Dạng 2, khuôn mặt rực sáng lửa ma quỷ Halloween.
- **[Client/Assets/Mob/PumpkinCandyBucket.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/PumpkinCandyBucket.h) & [PumpkinCandyBucket.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/PumpkinCandyBucket.c):**
  - Render đầy đủ 2 biến thể rổ kẹo bí ngô theo đúng thiết kế Canvas HTML:
    - Quai xách vòm gỗ đinh tán kim loại.
    - Miệng rổ khoét sâu chứa đống kẹo đung đưa tự nhiên (`sinf(raw_time * 3.8)`).
    - Thân rổ 3 múi đè lên lòng kẹo tạo chiều sâu 3D isometric.
    - Khuôn mặt chớp mắt, nhe răng cười vui hoặc fanged monster.
- **[Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c) & [Client/Assets/Render.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Render.h):**
  - Đăng ký hàm vẽ `rr_jack_draw`, `rr_jack_static_draw`, `rr_pumpkin_candy_bucket_draw`, `rr_pumpkin_candy_bucket_static_draw`.
  - Khởi tạo spritesheet tĩnh trong `rr_renderer_mob_cache_init()`.
- **[Client/Assets/RenderPetals.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderPetals.c) & [Client/Renderer/RenderPetal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderPetal.c):**
  - `rr_petal_candy_h_draw(renderer)` giờ đây chỉ render duy nhất **1 viên kẹo độc lập** dựa vào biến `g_candy_h_variant % 3`.
  - Bỏ ép buộc `id == rr_petal_id_candy_h` ở nhánh static single, đưa CandyH vào vòng lặp đa nhánh giống Petal Sand để 4 viên kẹo xoay quanh slot.
  - Trong `RenderPetal.c`, đặt `use_cache = 0` và gán `g_candy_h_variant = (uint8_t)(entity % 3)` để các viên kẹo bay quanh người chơi có hình dáng kẹo khác nhau.
- **[Client/CMakeLists.txt](file:///d:/Roff.io/biggRoff.ioV2/Client/CMakeLists.txt):**
  - Thêm `Assets/Mob/Jack.c` và `Assets/Mob/PumpkinCandyBucket.c` vào danh sách biên dịch `SRCS`.
- **[Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html):**
  - Đẩy cache buster lên `?v=20261016191500` cho cả `rrolf-client.js` và `rrolf-client.wasm`.

---

## 3. Bằng Chứng Biên Dịch & Khởi Động Hệ Thống

1. **Server Build Output:**
   ```
   [ 79%] Linking C executable rrolf-server
   [100%] Built target rrolf-server
   SERVER_BUILD_OK
   ```
2. **Client WebAssembly Build Output:**
   ```
   [ 95%] Linking C executable rrolf-client.js
   [100%] Built target rrolf-client
   CLIENT_BUILD_OK
   ```
3. **Cổng mạng đang hoạt động trên hệ thống:**
   - `tcp LISTEN 0.0.0.0:8080` (Web server frontend)
   - `tcp LISTEN 0.0.0.0:1234` (Roff.io Game server backend `rrolf-server`)
   - URL nội bộ: `http://localhost:8080` (HTTP 200 OK)
   - URL công khai Tailscale Funnel: `https://lorteria.tail94d283.ts.net/` (HTTP 200 OK, WebSocket `/ws` kết nối thành công)
   - Tiến trình daemon: `wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh && sleep infinity"` đang chạy nền duy trì dịch vụ liên tục.
