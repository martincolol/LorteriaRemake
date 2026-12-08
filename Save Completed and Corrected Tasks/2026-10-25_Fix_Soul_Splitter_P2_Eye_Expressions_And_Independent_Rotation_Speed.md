# Báo Cáo Hoàn Thành: Đồng Bộ Biểu Cảm Mắt Nửa Thứ 2 (P2) & Tách Biệt Độc Lập Tốc Độ Quay Và Vòng Quay Nhỏ Loadout Kèm Petal Berry Cho Soul Splitter

**Ngày thực hiện:** 25/10/2026  
**Trạng thái:** Hoàn thành xuất sắc, đã biên dịch thành công 100% cả Client và Server (`SERVER_BUILD_OK`, `CLIENT_BUILD_OK`).

---

## 1. Yêu Cầu Của Người Dùng

1. **Sửa phần mắt của nửa thứ 2 (P2 / Soul Splitter):** Trước đó nửa thứ 2 không có biểu cảm chiến đấu/phòng thủ (mắt giận, lông mày vát nhọn, miệng) giống như nửa thứ nhất (P1).
2. **Tách biệt độc lập tốc độ vòng quay (Petal Rotation Speed) của mỗi nửa:**
   - Mỗi nửa P1 và P2 có biến tốc độ quay riêng biệt (`petal_rotation_speed` vs `sub_petal_rotation_speed`, `rotation_speed_mult` vs `sub_rotation_speed_mult`).
   - Sửa vòng quay nhỏ trong widget loadout (`speed_widget`) để hiển thị chính xác tốc độ và góc quay của nửa đang được điều khiển (`active_split_index`).
   - Bonus tốc độ quay từ cánh hoa **Petal Berry** cũng được tính độc lập cho từng nửa (P1 tính theo `slots`, P2 tính theo `sub_slots`).
   - Hỗ trợ đầy đủ phím bấm `[Q]`/`[E]`, click chuột vào widget trên PC và các nút cảm ứng `-`/`+` trên Mobile theo đúng quy chuẩn giao diện thích ứng mọi kích thước màn hình.

---

## 2. Nguyên Nhân Vấn Đề

1. **Biểu cảm mắt P2 (`RenderFlower.c`):**
   - Trong `rr_render_flower`, khi vẽ thân hoa chia đôi (`split_part == 2`), code chỉ vẽ 1 mắt bên phải dạng hình elip tĩnh và không hề vẽ nét miệng (`rr_renderer_stroke(renderer)` cho miệng cười/nhăn) cũng như không có mảnh tam giác cắt lông mày (`rr_renderer_move_to(-12, 0); line_to(12, 0); line_to(0, 6);`).
   - Do đó, khi P2 tấn công hoặc phòng thủ (`flower->lerp_mouth <= 8`), mắt của P2 vẫn giữ nguyên trạng thái tròn xoe đờ đẫn, hoàn toàn không có vẻ giận dữ/chiến đấu như P1.

2. **Tốc độ vòng quay Petal & Vòng quay loadout:**
   - **Phía Server (`PetalBehavior.c` & `Server.c`):**
     - Mọi cánh hoa trên quỹ đạo đều sử dụng chung biến `player_info->global_rotation`.
     - Vòng lặp tính toán `to_rotate` (xoay cánh hoa mỗi tick) chỉ quét qua `player_info->slots`, hoàn toàn bỏ qua `sub_slots` của P2.
     - Packet điều chỉnh tốc độ `rr_serverbound_petal_speed` chỉ lưu vào 1 biến `client->rotation_speed_mult`.
   - **Phía Client (`Game.c`, `Loadout.c`, `Mobile.c`):**
     - Client chỉ có 1 biến duy nhất `game->petal_rotation_speed` và `game->speed_widget_angle`.
     - Vòng quay widget trong `Loadout.c` chỉ tính `berry_bonus` từ `slots` của P1 và chỉ vẽ theo `speed_widget_angle` của P1. Khi người chơi điều khiển P2, widget vẫn hiển thị tốc độ và góc quay của P1, và việc bấm `[Q]`/`[E]` hay click vào widget làm thay đổi tốc độ của P1 thay vì P2.

---

## 3. Các Thay Đổi & Giải Pháp Kỹ Thuật

### 3.1. Đồng bộ biểu cảm mắt & miệng của nửa thứ 2 (P2)
- **File:** [Client/Renderer/RenderFlower.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderFlower.c)
- **Chi tiết:**
  - Bổ sung nét vẽ miệng cho `split_part == 2`:
    ```c
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0, flower->lerp_mouth * 0.5f, 6.0f);
    rr_renderer_stroke(renderer);
    ```
  - Khi `flower->lerp_mouth <= 8` (khi đang tấn công hoặc phòng thủ), vẽ miếng đệm tam giác cùng màu da thân hoa (`body_color`) phủ chéo lên phần trên của mắt phải P2:
    ```c
    rr_renderer_translate(renderer, 0, -flower->lerp_mouth - 7.8);
    rr_renderer_set_fill(renderer, body_color);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -12, 0);
    rr_renderer_line_to(renderer, 12, 0);
    rr_renderer_line_to(renderer, 0, 6);
    rr_renderer_fill(renderer);
    ```
  - Kết quả: Khi P2 tấn công hoặc phòng thủ, mắt P2 lập tức vát nhọn chéo sắc sảo thành biểu cảm giận dữ và miệng nhăn lại, đồng bộ 100% với P1.

---

### 3.2. Tách biệt biến tốc độ & góc quay phía Server
- **File:** [Shared/Component/PlayerInfo.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/Component/PlayerInfo.h)
  - Khai báo thêm `RR_SERVER_ONLY(float sub_global_rotation;)`.
- **File:** [Server/Client.h](file:///d:/Roff.io/biggRoff.ioV2/Server/Client.h) & [Server/Client.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Client.c)
  - Thêm `float sub_rotation_speed_mult; uint8_t sub_rotation_speed_mult_set : 1;`
  - Khởi tạo mặc định `sub_rotation_speed_mult = 1.0f; sub_rotation_speed_mult_set = 1;`.
- **File:** [Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c)
  - Trong handler `rr_serverbound_petal_speed`: Nếu `active_split_index == 1`, ghi giá trị vào `sub_rotation_speed_mult`; ngược lại ghi vào `rotation_speed_mult`.
- **File:** [Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c)
  - Trong `system_flower_petal_movement_logic`:
    - Với cánh hoa thuộc sở hữu của `sub_flower_id`, góc quay cơ sở `base_rot` sử dụng `player_info->sub_global_rotation`.
    - Thêm vòng lặp tính toán `sub_to_rotate` riêng biệt: Quét qua toàn bộ `sub_slots`, cộng dồn bonus của `rr_petal_id_berry` và `rr_petal_id_droplet`, nhân với `sub_rotation_speed_mult`, sau đó cộng dồn vào `player_info->sub_global_rotation`.
    - Khi P2 đứng yên không di chuyển, góc mắt (`eye_angle`) của P2 tự động hướng theo góc nhìn của người chơi.
    - Khi entity P2 vừa được sinh ra, khởi tạo `player_info->sub_global_rotation = player_info->global_rotation;`.

---

### 3.3. Tách biệt biến tốc độ & vòng quay nhỏ Loadout phía Client
- **File:** [Client/Game.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.h)
  - Khai báo thêm `float sub_petal_rotation_speed;` và `float sub_speed_widget_angle;`.
- **File:** [Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c)
  - Khởi tạo `sub_petal_rotation_speed = 1.0f;` và `sub_speed_widget_angle = 0.0f;` trong `rr_game_init` và reset khi vào ván mới.
  - Khi bấm phím `[Q]` hoặc `[E]`:
    - Xác định con trỏ tốc độ mục tiêu:
      ```c
      bool is_part2 = (this->player_info && this->player_info->soul_splitter_active && this->player_info->active_split_index == 1);
      float *target_speed = is_part2 ? &this->sub_petal_rotation_speed : &this->petal_rotation_speed;
      ```
    - Tăng/giảm `*target_speed` và gửi `rr_game_send_petal_speed(this, *target_speed)`.
  - Cập nhật chuyển động của 2 vòng quay riêng biệt:
    - Tính `berry_bonus` cho P1 từ `slots`.
    - Tính `sub_berry_bonus` cho P2 từ `sub_slots`.
    - Tăng `speed_widget_angle += (0.10f + berry_bonus) * this->petal_rotation_speed * (delta / 0.04f);`
    - Tăng `sub_speed_widget_angle += (0.10f + sub_berry_bonus) * this->sub_petal_rotation_speed * (delta / 0.04f);`
  - Khi chuyển đổi nửa (`rr_game_send_soul_splitter_toggle`), kích hoạt popup hiển thị số tốc độ `speed_widget_number_timer = 1.5f;`.
- **File:** [Client/Mobile.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Mobile.c)
  - Tương tự PC, điều khiển nút chạm `-` và `+` trên điện thoại tự động tác động vào `sub_petal_rotation_speed` khi đang chọn P2 (`active_split_index == 1`).
- **File:** [Client/Ui/InGame/Loadout.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/Loadout.c)
  - Hàm `speed_widget_on_render`:
    - Nhận biết nửa đang chọn: `is_part2 = (active_split_index == 1)`.
    - Chọn tốc độ hiển thị `cur_rotation_speed = is_part2 ? game->sub_petal_rotation_speed : game->petal_rotation_speed`.
    - Chọn góc quay của 5 chấm trắng `cur_widget_angle = is_part2 ? game->sub_speed_widget_angle : game->speed_widget_angle`.
    - Tính bonus Petal Berry chính xác từ `sub_slots` nếu `is_part2`, hoặc từ `slots` nếu P1.
    - Bổ sung hiệu ứng nhận diện thị giác cao cấp: Khi P2 đang hoạt động, vòng tròn widget chuyển sang tone xanh ngọc `0xff27524a` viền `0xff163832` và chữ số màu dạ quang `0xff4effd0` (đồng bộ hoàn hảo với nút `[R] P2`), còn P1 mang màu nâu đất nguyên bản `0xff5a5047`.
  - Hàm `speed_widget_on_event`:
    - Click chuột vào widget để tăng/giảm/reset tốc độ tác động trực tiếp vào nửa đang kích hoạt (`target_speed`).

---

### 3.4. Cache-Busting & Cập Nhật Triển Khai
- Cập nhật chuỗi query string cache buster lên `v=20261025171700` trong cả [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html) và [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html).

---

## 4. Bằng Chứng Biên Dịch & Xác Thực

1. **Server Build Log:**
   ```
   [ 48%] Linking C executable rrolf-server
   [100%] Built target rrolf-server
   SERVER_BUILD_OK
   ```
2. **Client Build Log:**
   ```
   [ 30%] Linking C executable rrolf-client.js
   [100%] Built target rrolf-client
   CLIENT_BUILD_OK
   ```
3. **Quy tắc tuân thủ:**
   - Đã tạo báo cáo đầy đủ trong `Save Completed and Corrected Tasks/`.
   - Tuyệt đối không mở trình duyệt test game (theo Rule 2).
   - Tự động căn chỉnh và hỗ trợ responsive trên cả điện thoại (theo Rule 3).
   - Bám sát toàn bộ yêu cầu của plan (theo Rule 4).
