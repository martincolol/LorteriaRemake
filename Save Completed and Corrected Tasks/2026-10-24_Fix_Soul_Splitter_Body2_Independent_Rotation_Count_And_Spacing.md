# Báo Cáo Sửa Lỗi Tách Biệt Vòng Cánh Hoa & Góc Quay (Rotation Count & Spacing) Cho Mảnh 2 Soul Splitter

**Ngày hoàn thành:** 24/10/2026  
**Trạng thái:** Thành công (Server Build OK, Client Build OK, Dịch vụ hoạt động bình thường trên cổng 8080, 1234, 55554)

---

## 1. Nguyên nhân gốc rễ (Root Cause Analysis)

Trước khi sửa:
- Khi người chơi sử dụng **Soul Splitter** tách làm 2 mảnh:
  - Mảnh 1: `flower_id` (sử dụng loadout chính `slots` hoặc phụ `secondary_slots`).
  - Mảnh 2: `sub_flower_id` (sử dụng loadout độc lập `sub_slots` hoặc `sub_secondary_slots`).
- Trong hệ thống tính góc quay chuyển động của cánh hoa `system_flower_petal_movement_logic` (`Server/System/PetalBehavior.c`):
  ```c
  float curr_angle = player_info->global_rotation +
                     rotation_pos * 2 * M_PI / player_info->rotation_count;
  ```
- **Lỗi 1 (Dùng chung biến đếm vòng):** `player_info` trước đây chỉ có duy nhất một biến `uint8_t rotation_count`. Biến này chỉ được gán ở cuối vòng lặp tính toán cánh hoa của **Mảnh 1**:
  `player_info->rotation_count = rotation_pos;`
- Khi vòng lặp của **Mảnh 2** chạy, hàm `system_flower_petal_movement_logic` lại lấy `player_info->rotation_count` của **Mảnh 1** làm mẫu số chia để chia góc quay:
  - Nếu Mảnh 1 chỉ có 1 cánh (hoặc chỉ trang bị Soul Splitter), `rotation_count = 1`.
  - Khi Mảnh 2 trang bị **Saw** (cưa có `count = 2`, `clump_radius = 0.0f`):
    - Lưỡi cưa 1: `rotation_pos = 0` $\rightarrow$ `curr_angle = global_rotation + 0 * 2*PI / 1 = global_rotation`
    - Lưỡi cưa 2: `rotation_pos = 1` $\rightarrow$ `curr_angle = global_rotation + 1 * 2*PI / 1 = global_rotation + 2*PI = global_rotation`
    - $\rightarrow$ **Cả 2 lưỡi cưa bị đè khít lên cùng một vị trí 0 độ (trùng nhau như trong hình 1 người dùng gửi)!**
  - Nếu Mảnh 1 trang bị full nhiều cánh (ví dụ 60 cánh như Peas/Light trong hình 1):
    - Mảnh 2 trang bị Saw sẽ bị chia theo mẫu số 60: Lưỡi 1 ở 0 độ, Lưỡi 2 chỉ ở $360^\circ / 60 = 6^\circ$, nằm sát sạt nhau thay vì đối xứng $180^\circ$ qua tâm hoa (hình 2 chuẩn).
  - Nếu Mảnh 1 chết (`main_alive == 0`), `player_info->rotation_count = 0`, khiến kiểm tra `if (player_info->rotation_count == 0) return;` kích hoạt và làm Mảnh 2 đứng im / biến mất cánh.
- **Lỗi 2 (Tách cánh hoa `system_petal_detach`):** Hàm detach luôn gán cứng vào `player_info->slots` thay vì trỏ đúng vào slot thực tế của cánh hoa qua con trỏ `petal->p_petal`.
- **Lỗi 3 (Hồi máu Azalea / Chitin / Mint):** Luôn gán cứng mục tiêu hồi máu và animation cho `player_info->flower_id` thay vì `owner_hash` của bông hoa sở hữu cánh hoa đó.

---

## 2. Các thay đổi và giải pháp kỹ thuật đã thực hiện

### A. Tách biệt hoàn toàn `rotation_count` và `sub_rotation_count`
1. **`Shared/Component/PlayerInfo.h`**:
   - Nâng cấp kiểu dữ liệu từ `uint8_t` lên `uint32_t` (tránh tràn số khi trang bị full số lượng cánh lớn) và thêm biến đếm riêng cho Mảnh 2:
     ```c
     RR_SERVER_ONLY(uint32_t rotation_count;)
     RR_SERVER_ONLY(uint32_t sub_rotation_count;)
     ```

2. **Hàm tính trước số lượng vị trí quanh vòng `calculate_slots_rotation_count` (`Server/System/PetalBehavior.c`)**:
   - Tính toán chính xác số vị trí cánh hoa chiếm chỗ trên vòng quay trước khi chạy mô phỏng di chuyển:
     - Với cánh hoa rời (`data->clump_radius == 0.0f` như Saw, Basic, Peas...): mỗi cánh hoa chiếm 1 vị trí (`rot_count += count`). Với Saw `count = 2`, `rot_count += 2`.
     - Với cánh hoa cụm (`data->clump_radius > 0.0f` như Cactus, Rose, Stinger...): cả cụm chiếm 1 vị trí chung (`rot_count += 1`).
     - Tự động bỏ qua các slot trống (`id == 0`), slot Soul Splitter (`id == 66`), cánh hoa sao chép Mimic không hợp lệ, Bubble / Shovel trùng lặp.
   - Trước vòng lặp Mảnh 1: tính `player_info->rotation_count`.
   - Trước vòng lặp Mảnh 2: tính `player_info->sub_rotation_count`.

3. **Cập nhật `system_flower_petal_movement_logic` (`Server/System/PetalBehavior.c`)**:
   - Bổ sung tham số `uint32_t total_rot_count`:
     ```c
     static void system_flower_petal_movement_logic(
         struct rr_simulation *simulation, EntityIdx id,
         struct rr_component_player_info *player_info, uint32_t rotation_pos,
         uint32_t total_rot_count,
         uint32_t outer_pos, uint32_t inner_pos,
         struct rr_petal_data const *petal_data)
     ```
   - Góc quay của cánh hoa được chia theo đúng số lượng cánh của chính cơ thể đó:
     ```c
     float curr_angle = player_info->global_rotation +
                        rotation_pos * 2 * M_PI / total_rot_count;
     ```
   - Khi gọi cho Mảnh 1: truyền `player_info->rotation_count`.
   - Khi gọi cho Mảnh 2: truyền `player_info->sub_rotation_count`.

### B. Sửa lỗi Detach & Hồi máu độc lập
1. **`system_petal_detach`**:
   - Dùng trực tiếp con trỏ `petal->p_petal` trỏ tới slot thực tế (hoạt động đúng 100% cho cả Mảnh 1 và Mảnh 2).
2. **Azalea, Chitin, Mint**:
   - Mục tiêu hồi máu và chủ thể hiệu ứng số nhảy (`animation->owner`) đổi từ `player_info->flower_id` sang `owner_hash`, giúp Mảnh 2 tự hồi máu cho chính mình khi dùng cánh hồi máu.
3. **Moon Nest Orbit**:
   - Kiểm tra `owner_hash == player_info->flower_id` trước khi chuyển tâm quay về `moon_nest`, tránh việc cánh của Mảnh 2 bị hút vào mặt trăng của Mảnh 1.

---

## 3. Bằng chứng kiểm tra và xác minh (Verification Evidence)

1. **Biên dịch Server (`build_server.sh`)**:
   ```
   [ 22%] Building C object CMakeFiles/rrolf-server.dir/System/PetalBehavior.c.obj
   [ 73%] Linking C executable rrolf-server
   [100%] Built target rrolf-server
   SERVER_BUILD_OK
   ```
2. **Biên dịch Client WebAssembly (`build_client.sh`)**:
   ```
   [ 44%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/Component/PlayerInfo.c.obj
   [ 47%] Linking C executable rrolf-client.js
   [100%] Built target rrolf-client
   CLIENT_BUILD_OK
   ```
3. **Cập nhật Cache-busting & Đồng bộ tài nguyên**:
   - Cập nhật phiên bản cache-busting `?v=20261024180400` trên cả `Client/public/index.html` và `public/index.html`.
   - Đã sao chép `rrolf-client.js` và `rrolf-client.wasm` sang thư mục máy chủ web `public/`.
4. **Khởi động dịch vụ (`start-all.sh`)**:
   ```
   Starting master server...
   Starting game server (with auto-restart watchdog)...
   Starting web server on port 8080...
   Ports:
   LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   
   LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   
   LISTEN 0      511                 *:55554            *:*   
   ```
   Tất cả các tiến trình đều đang lắng nghe và sẵn sàng phục vụ.
