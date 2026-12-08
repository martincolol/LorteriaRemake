# Báo Cáo Hoàn Thành Nhiệm Vụ: Tích Hợp Mob Fossil & Wall Fossil Decor (Halloween & Hell Creek)

**Ngày thực hiện:** 16/10/2026  
**File mẫu tham chiếu:** `NewMob(Late)/florr_io_fossil_variants_renderer_static.html`

---

## 1. Yêu cầu của người dùng
1. Lấy 2 mẫu đầu trong `florr_io_fossil_variants_renderer_static.html` làm 1 mob mới tên là **fossil**.
   - Máu và sát thương bằng mob **Quetzalcoatlus** (`hp = 65`, `dmg = 20.0f`).
   - Mob này **không di chuyển được** (đứng yên như các mob hang ant hole, không bị người chơi đẩy trôi).
2. Các mẫu còn lại trong file (Mẫu 3: Ốc xoắn cúc đá Ammonite, Mẫu 4: Bộ xương cổ sinh khớp nối Articulated Skeleton, Mẫu 5: Hóa thạch Mosasaurus) làm **decor cho tường (wall)**.
3. Decor fossil và Mob fossil chỉ xuất hiện ở **map Halloween và map Hell Creek**.
4. Bật luôn game lên và tuân thủ quy tắc không tự ý test game trên trình duyệt.

---

## 2. Chi tiết thực hiện & Bằng chứng kỹ thuật

### A. Tích hợp Mob Fossil (`rr_mob_id_fossil = 57`)
1. **Metadata & Chỉ số chung (`Shared/StaticData.h` & `Shared/StaticData.c`):**
   - Định nghĩa Mob ID: `rr_mob_id_fossil = 57`, `rr_mob_id_max = 58`.
   - Cấu hình chỉ số kế thừa Quetzalcoatlus:
     ```c
     {rr_mob_id_fossil, rr_rarity_id_common, rr_rarity_id_max - 1, 65, 20.0f, 28.0f, ...}
     ```
   - Tên hiển thị: `"Fossil"`.
   - Mô tả: `"A petrified prehistoric fossil embedded in stone. Immovable and dangerous to touch."`
   - Bảng tỷ lệ xuất hiện (Rarity Coefficients):
     - **Hell Creek:** 20 (`RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_fossil] = 20`).
     - **Halloween:** 5.0 (`RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_fossil] = 5.0`, `pumpkin = 94.5`, `gravestone = 0.5`).
     - Các map khác (Garden, Ocean, Desert): hoàn toàn bằng 0.

2. **Cơ chế vật lý & AI Server (`Server/System/Ai.c` & `Server/System/CollisionResolution.c`):**
   - Đứng yên tuyệt đối: trong `Server/System/Ai.c`, trường hợp `rr_mob_id_fossil` được gán gia tốc `acceleration = 0` và triệt tiêu vận tốc `velocity = 0`.
   - Không bị đẩy trôi (Unpushable): thêm `id == rr_mob_id_fossil` vào hàm `is_unpushable_hole()` trong `CollisionResolution.c`, người chơi va chạm sẽ bị cản lại và nhận sát thương va chạm, không thể ủi mob đi nơi khác.

3. **Client Vector Rendering (`Client/Assets/Mob/Fossil.h`, `Fossil.c`, `RenderMobs.c`, `RenderMob.c`):**
   - Tạo file `Client/Assets/Mob/Fossil.h` và `Client/Assets/Mob/Fossil.c`.
   - **Variant 1 (Mẫu 1 HTML):** Sọ khủng long ăn thịt Apex Theropod Skull (đường cong Bézier sọ chuẩn, hốc mắt, hốc mũi, fenestra trước mắt, 4 răng nanh nhọn sắc cắm hai bên xương hàm, các đường chỉ khâu xương vòm sọ).
   - **Variant 2 (Mẫu 2 HTML):** Sọ khủng long ba sừng Triceratops Horned Skull (khiên diềm cổ uốn lượn có khía, sừng trán nhọn dài, sừng mũi nhô cao, 4 hốc diềm cổ & ổ mắt).
   - Chọn biến thể theo `mob_id_seed`:
     ```c
     uint32_t variant = (mob_id_seed % 2) + 1;
     ```
   - Tỷ lệ hiển thị (Render Scale): Kích thước vector gốc ~122px, nhân với tỷ lệ `0.46f` cho đường kính hiển thị $122 \times 0.46 = 56.12\text{px}$, khớp 100% với đường kính hitbox $28.0\text{f} \times 2 = 56.0\text{px}$.
   - Khử tint màu thân thiện: thêm `rr_mob_id_fossil` vào danh sách loại trừ trong `RenderMob.c` để giữ nguyên sắc thái đá hóa thạch cổ xưa.

---

### B. Tích hợp Wall Fossil Decor cho Halloween & Hell Creek
1. **Mẫu 3: Hóa thạch ốc xoắn Ammonite (`draw_hc_fossil_ammonite`):**
   - Mô phỏng chính xác đường xoắn ốc logarit $r = 6.2 \cdot e^{0.195\theta}$.
   - Nền đá vôi ấm `#D7CEC0`, tâm rốn sẫm `#A09686`, viền ngoài `#B2A898`.
   - 12 buồng khí bên trong và các vách ngăn uốn cong (septa).

2. **Mẫu 4: Hóa thạch bộ xương cổ sinh Articulated Skeleton (`draw_hc_fossil_skeleton`):**
   - 5 đốt sống khủng long với hốc tủy sống trung tâm.
   - 4 đôi xương sườn uốn cong đối xứng hai bên với viền đậm và lõi xương sáng.
   - Đầu sọ kẻ săn mồi với các hốc mắt, hốc mũi và răng sắc nhọn.

3. **Mẫu 5: Hóa thạch thủy quái Mosasaurus (`draw_hc_fossil_mosasaurus`):**
   - Sọ thuôn dài đặc trưng dạng cá sấu biển với răng nanh nhọn hoắt và hốc mắt đối xứng.
   - Đôi vây bơi trước lớn hình mái chèo (hydrofoil paddle flippers) và đôi vây sau nhỏ hơn.
   - Xương sống thuôn dài có các vạch đốt sống và vây đuôi lưỡi liềm (crescent fluke).

4. **Áp dụng riêng cho 2 Map Hell Creek & Halloween:**
   - **Hell Creek (`RenderHellCreekWall.c`):**
     Vách đá phân phối 7 loại hóa thạch:
     - `case 0`: `draw_hc_fossil_skeleton` (Mẫu 4)
     - `case 1`: `draw_hc_fossil_mosasaurus` (Mẫu 5)
     - `case 2`: `draw_hc_fossil_ammonite` (Mẫu 3)
     - `case 3`: `draw_hc_fossil_skull`
     - `case 4`: `draw_hc_fossil_ribcage`
     - `case 5`: `draw_hc_fossil_fern`
     - `case 6`: `draw_hc_fossil_bone`
   - **Halloween (`RenderHalloweenWall.c`):**
     Khảm hóa thạch xương cổ sinh, ốc xoắn cúc đá và Mosasaurus vào thành đá hầm mộ & nghĩa địa cổ kính trên cả ô vách mép và ô vách đặc bên trong.
   - Các map khác không thêm decor hóa thạch này.

---

### C. Build & Khởi Động Dịch Vụ
1. **Cache Buster:** Cập nhật phiên bản lên `?v=20261016104800` trong `Client/public/index.html`.
2. **Build Server:**
   ```bash
   [100%] Built target rrolf-server
   SERVER_BUILD_OK
   ```
3. **Build Client (Wasm):**
   ```bash
   [100%] Built target rrolf-client
   CLIENT_BUILD_OK
   ```
4. **Khởi động dịch vụ (`./start-all.sh`):**
   - Port 1234: `rrolf-server` (Running)
   - Port 8080: Python Web Server (Running)
   - Port 55554: Node.js Master Server (Running)
   - Kiểm tra `ss -tln`:
     ```
     LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*
     LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*
     LISTEN 0      511                 *:55554            *:*
     ```

---

## 3. Tuân thủ nguyên tắc
- Báo cáo chi tiết đã lưu tại thư mục `Save Completed and Corrected Tasks/`.
- Không tự ý thực hiện test game trên trình duyệt, chỉ bật dịch vụ game theo đúng chỉ dẫn của người dùng.
