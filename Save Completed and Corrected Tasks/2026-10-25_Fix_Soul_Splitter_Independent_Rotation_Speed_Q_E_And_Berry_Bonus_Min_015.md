# Báo Cáo Sửa Lỗi Tách Biệt Tốc Độ Quay Vòng Cánh Hoa Soul Splitter (Q/E & Berry) Và Giới Hạn Giảm Tối Thiểu 0.15

## 1. Mục tiêu và yêu cầu từ người dùng
1. **Sửa dứt điểm lỗi tốc độ quay giữa 2 mảnh**: Khi người chơi bấm phím `Q` hoặc `E` (hoặc widget tốc độ / nút cảm ứng điện thoại), tốc độ chỉ tác động vào nửa đang được điều khiển, không làm giảm/tăng tốc cả 2 mảnh.
2. **Sửa dứt điểm lỗi Berry**: Khi 1 mảnh trang bị petal Berry, chỉ có vòng quay của mảnh đó được tăng tốc, không làm tăng tốc vòng quay của mảnh còn lại.
3. **Giới hạn mức giảm tốc tối thiểu (minimum clamp)**: Giới hạn mức giảm tốc của vòng quay xuống tối thiểu là **0.15** (thay vì 0.0).

---

## 2. Nguyên nhân gốc rễ (Root Cause Analysis)
1. **Giao thức mạng thiếu định danh mảnh mục tiêu (`split_index`)**:
   - Trước đó, hàm `rr_game_send_petal_speed(this, speed)` chỉ gửi duy nhất giá trị `float speed` lên server mà không chỉ rõ nửa nào đang được điều chỉnh.
   - Khi Server nhận gói `rr_serverbound_petal_speed`, nó phải tự đoán dựa trên `client->player_info->active_split_index`. Trong các tình huống có độ trễ mạng hoặc lúc gửi reset speed `1.0f` khi spawn/respawn, server ghi đè sai multiplier hoặc ghi vào `rotation_speed_mult` khiến tốc độ của cả 2 mảnh bị ảnh hưởng lẫn nhau.
2. **Cơ chế fallback trong logic di chuyển cánh hoa (`system_flower_petal_movement_logic`)**:
   - Khi tính góc quay `base_rot` cho Mảnh 2 (`is_sub == 1`), nếu điều kiện `rr_simulation_entity_alive(simulation, player_info->sub_flower_id)` có bất kỳ độ lệch nào, hàm đã nhảy vào nhánh `else` và dùng nhầm `player_info->global_rotation` (vốn chứa bonus của Mảnh 1) thay vì `player_info->sub_global_rotation`.
3. **Mức giới hạn tối thiểu clamp**:
   - Trước đó code đang clamp từ `[0.0f, 1.0f]`, khiến khi giảm hết mức tốc độ có thể tụt về 0 thay vì dừng lại ở **0.15f**.

---

## 3. Các thay đổi và khắc phục chi tiết

### A. Cập nhật giao thức mạng gửi tốc độ vòng quay (`rr_serverbound_petal_speed`)
1. **[Client/Game.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.h)**:
   - Sửa khai báo hàm: `void rr_game_send_petal_speed(struct rr_game *, uint8_t split_index, float speed);`
2. **[Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c)**:
   - Định nghĩa hàm gửi gói mạng:
     ```c
     void rr_game_send_petal_speed(struct rr_game *this, uint8_t split_index, float speed)
     {
         struct proto_bug encoder;
         proto_bug_init(&encoder, RR_OUTGOING_PACKET);
         proto_bug_write_uint8(&encoder, this->socket.quick_verification, "qv");
         proto_bug_write_uint8(&encoder, rr_serverbound_petal_speed, "header");
         proto_bug_write_uint8(&encoder, split_index, "split_index");
         proto_bug_write_float32(&encoder, speed, "speed");
         rr_websocket_send(&this->socket, encoder.current - encoder.start);
     }
     ```
   - Khi khởi tạo/hồi sinh: reset độc lập cả 2 mảnh `rr_game_send_petal_speed(this, 0, 1.0f);` và `rr_game_send_petal_speed(this, 1, 1.0f);`.
3. **[Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c)**:
   - Trong `case rr_serverbound_petal_speed`:
     ```c
     uint8_t split_idx = proto_bug_read_uint8(&encoder, "split_index");
     float spd = proto_bug_read_float32(&encoder, "speed");
     if (spd < 0.15f) spd = 0.15f;
     if (spd > 1.0f) spd = 1.0f;
     if (split_idx == 1)
     {
         client->sub_rotation_speed_mult = spd;
         client->sub_rotation_speed_mult_set = 1;
     }
     else
     {
         client->rotation_speed_mult = spd;
         client->rotation_speed_mult_set = 1;
     }
     ```

### B. Giới hạn mức giảm tối thiểu là 0.15 (`min clamp = 0.15f`)
- **[Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c)** (Phím Q & E):
  - Nhận biết mảnh đang chọn trực tiếp qua: `bool is_part2 = (this->player_info && this->player_info->active_split_index == 1);`
  - Khi bấm phím Q (`q_down` / `q_held`): clamp `*target_speed = rr_fclamp(*target_speed - step, 0.15f, 1.0f);`
  - Khi bấm phím E (`e_down` / `e_held`): clamp `*target_speed = rr_fclamp(*target_speed + step, 0.15f, 1.0f);`
  - Gửi mạng kèm mảnh mục tiêu: `rr_game_send_petal_speed(this, is_part2 ? 1 : 0, *target_speed);`
- **[Client/Ui/InGame/Loadout.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/Loadout.c)**:
  - Khi click chuột trái / phải vào widget: clamp tối thiểu `0.15f`, gửi `rr_game_send_petal_speed(game, is_part2 ? 1 : 0, *target_speed);`
- **[Client/Mobile.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Mobile.c)**:
  - Nút chạm `-` và `+` trên điện thoại di động: clamp tối thiểu `0.15f`, gửi `rr_game_send_petal_speed(this, is_part2 ? 1 : 0, *target_speed);`

### C. Tách biệt hoàn toàn góc quay vật lý và hiệu ứng Berry của 2 mảnh
- **[Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c)**:
  1. Trong `system_flower_petal_movement_logic`:
     - Phân nhánh độc lập và triệt để:
       ```c
       if (is_sub)
       {
           owner_hash = player_info->sub_flower_id;
           if (player_info->sub_flower_id != RR_NULL_ENTITY &&
               rr_simulation_has_physical(simulation, (EntityIdx)player_info->sub_flower_id))
           {
               flower_physical =
                   rr_simulation_get_physical(simulation, (EntityIdx)player_info->sub_flower_id);
           }
           effective_input = player_info->sub_input;
           base_rot = player_info->sub_global_rotation;
       }
       else
       {
           owner_hash = player_info->flower_id;
           if (player_info->flower_id != RR_NULL_ENTITY &&
               rr_simulation_has_physical(simulation, (EntityIdx)player_info->flower_id))
           {
               flower_physical =
                   rr_simulation_get_physical(simulation, (EntityIdx)player_info->flower_id);
           }
           effective_input = player_info->input;
           base_rot = player_info->global_rotation;
       }
       ```
     - Cánh hoa của Mảnh 2 luôn luôn quay theo `player_info->sub_global_rotation` xung quanh `sub_flower_id`.
     - Cánh hoa của Mảnh 1 luôn luôn quay theo `player_info->global_rotation` xung quanh `flower_id`.
     - Tuyệt đối không còn tình trạng cánh hoa Mảnh 2 dùng nhầm góc quay `global_rotation` của Mảnh 1.
  2. Trong `petal_modifiers`:
     - Berry trên Mảnh 1 (`slots`): chỉ tăng tốc cho `to_rotate` -> `player_info->global_rotation`.
     - Berry trên Mảnh 2 (`sub_slots`): chỉ tăng tốc cho `sub_to_rotate` -> `player_info->sub_global_rotation`.
     - Khi hợp nhất 2 mảnh (tháo Soul Splitter), reset sạch sẽ `player_info->client->sub_rotation_speed_mult = 1.0f`.

---

## 4. Bằng chứng biên dịch và triển khai hệ thống

### A. Biên dịch Server (`build_server.sh`)
```
[  2%] Building C object CMakeFiles/rrolf-server.dir/System/PetalBehavior.c.obj
[  4%] Building C object CMakeFiles/rrolf-server.dir/Server.c.obj
[  6%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### B. Biên dịch Web Client WebAssembly (`build_client.sh`)
```
[ 34%] Building C object CMakeFiles/rrolf-client.dir/Game.c.obj
[ 34%] Building C object CMakeFiles/rrolf-client.dir/Mobile.c.obj
[ 37%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### C. Khởi động lại dịch vụ và xác nhận tiến trình mới
```
Ports:
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   
LISTEN 0      511                 *:55554            *:*   

Processes:
root        3248 ./rrolf-server (chạy mới nhất sau khi biên dịch)
```

---

## 5. Kết luận
- Tốc độ quay của Mảnh 1 và Mảnh 2 khi bấm Q/E hoặc click chuột/nút chạm điện thoại đã hoàn toàn độc lập.
- Cánh hoa Berry chỉ tăng tốc cho vòng quay của đúng mảnh được trang bị.
- Giới hạn giảm tốc độ tối thiểu đã được khóa cứng ở mức **0.15** trên toàn bộ Client và Server.
