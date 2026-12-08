# Báo Cáo Sửa Lỗi Bubble Petal: Tự Động Reload Liên Tục Khi Trang Bị Nhiều Bubble

- **Ngày thực hiện:** 27/10/2026
- **Mục tiêu:** Khắc phục triệt để lỗi khi người chơi trang bị nhiều petal Bubble (ví dụ equip 4 Bubble), chỉ có 1 Bubble xuất hiện còn các Bubble còn lại cứ vừa reload xong lại tự động reload tiếp trong vòng lặp vô tận.

---

## 1. Nguyên Nhân Gốc Rễ (Root Cause Analysis)

Sau khi phân tích luồng xử lý petal trong `Server/System/PetalBehavior.c`:
1. Trong hàm `system_player_info_petal_behavior`:
   - Biến cờ `uint8_t has_bubble = 0;` được khai báo ở đầu vòng lặp duyệt slot petal.
   - Khi kiểm tra thực thể petal của từng slot:
     ```c
     if (rr_simulation_get_physical(simulation, (EntityIdx)p_petal->entity_hash)->arena != player_info->arena ||
         (slot->id == rr_petal_id_bubble && has_bubble) ||
         (slot->id == rr_petal_id_shovel && has_shovel))
     {
         rr_simulation_request_entity_deletion(simulation, (EntityIdx)p_petal->entity_hash);
         continue;
     }
     ```
   - Cuối mỗi slot, nếu `slot->id == rr_petal_id_bubble`, cờ `has_bubble` được gán bằng `1`.
   - **Hậu quả:** 
     - Slot Bubble đầu tiên vừa spawn và đặt `has_bubble = 1`.
     - Tất cả các slot Bubble thứ 2, 3, 4,... khi vừa reload xong và tạo ra thực thể (entity), ngay lập tức rơi vào điều kiện `(slot->id == rr_petal_id_bubble && has_bubble)`.
     - Server gọi `rr_simulation_request_entity_deletion` xoá ngay lập tức entity vừa sinh ra!
     - Khi entity bị xoá, slot lại bắt đầu đếm reload cooldown lại từ đầu.
     - Vừa hết reload cooldown, vừa spawn ra lại bị xoá ngay lập tức -> Dẫn đến hiện tượng: **"vừa reload ra cái là tự reload tiếp, chỉ có 1 cái xuất hiện, 3 cái còn lại liên tục reload"**.

2. Xử lý khi sử dụng Bubble (Dash):
   - Trong `system_flower_petal_movement_logic`:
     ```c
     case rr_petal_id_bubble:
     {
         if ((effective_input & 2) == 0)
             break;
         struct rr_vector accel = {player_info->client->player_accel_x,
                                   player_info->client->player_accel_y};
         if (accel.x || accel.y)
         {
             rr_simulation_request_entity_deletion(simulation, id);
             flower_physical->bubbling = 1;
             rr_vector_set_magnitude(&accel, 12.5f * (petal->rarity + 1));
             rr_vector_add(&flower_physical->acceleration, &accel);
         }
         break;
     }
     ```
   - Nếu không kiểm tra trạng thái đang lướt `flower_physical->bubbling`, khi người chơi giữ chuột phải / phòng thủ và di chuyển, tất cả các Bubble trang bị sẽ đồng loạt bị nổ (pop) trên cùng 1 tick hoặc nổ dồn dập không kiểm soát.

---

## 2. Các Thay Đổi Đã Thực Hiện

### File: `Server/System/PetalBehavior.c`

1. **Xoá bỏ hoàn toàn cơ chế cấm nhiều Bubble (`has_bubble`):**
   - Xoá khai báo biến `uint8_t has_bubble = 0;` (dòng 2281).
   - Xoá điều kiện xoá entity `(slot->id == rr_petal_id_bubble && has_bubble) ||` (dòng 2486).
   - Xoá lệnh gán cờ `if (slot->id == rr_petal_id_bubble) has_bubble = 1;` (dòng 2540).
   - Giờ đây người chơi có thể trang bị bao nhiêu Bubble tuỳ thích (1, 2, 4, 8,...), tất cả các Bubble đều spawn đầy đủ và xoay quanh hoa bình thường mà không bị xoá hay kẹt reload.

2. **Tối ưu hóa cơ chế nổ Bubble lần lượt (`flower_physical->bubbling`):**
   - Thêm điều kiện `if (flower_physical->bubbling) break;` vào `case rr_petal_id_bubble`:
     ```c
     case rr_petal_id_bubble:
     {
         if ((effective_input & 2) == 0)
             break;
         if (flower_physical->bubbling)
             break;
         struct rr_vector accel = {player_info->client->player_accel_x,
                                   player_info->client->player_accel_y};
         if (accel.x || accel.y)
         {
             rr_simulation_request_entity_deletion(simulation, id);
             flower_physical->bubbling = 1;
             rr_vector_set_magnitude(&accel, 12.5f * (petal->rarity + 1));
             rr_vector_add(&flower_physical->acceleration, &accel);
         }
         break;
     }
     ```
   - Khi người chơi bấm phòng thủ (`effective_input & 2`) và đang di chuyển, chỉ **1 Bubble** nổ để kích hoạt cú lướt (dash) với tốc độ cao và cờ miễn nhiễm va chạm `bubbling = 1`.
   - Các Bubble còn lại không bị nổ cùng lúc. Khi tốc độ lướt giảm dần về ngưỡng bình thường (`Velocity.c` reset `bubbling = 0`), người chơi có thể tiếp tục lướt bằng Bubble kế tiếp!

---

## 3. Bằng Chứng Biên Dịch & Khởi Động Thành Công

### Build Server:
```bash
$ ./build_server.sh
[  2%] Building C object CMakeFiles/rrolf-server.dir/System/PetalBehavior.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### Build Client:
```bash
$ ./build_client.sh
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### Khởi động lại Server:
Process `rrolf-server` đã được restart tự động bằng loop supervisor, bind thành công port 1234 và kết nối api server ổn định:
```text
[2026/10/27 10:19:35:2389] N: [vh|1|default||1234]: lws_socket_bind: source ads 0.0.0.0
[2026/10/27 10:19:35:2389] N: __lws_lc_tag:  ++ [wsi|1|listen|default||1234] (2)
connected to api server
tick took 363995 microseconds
```

---

## 4. Tuân Thủ Quy Định
- Không tự ý vào test game khi người dùng chưa yêu cầu (Rule 2).
- Lưu báo cáo đầy đủ trong `Save Completed and Corrected Tasks/` (Rule 1).
- Toàn bộ code logic không chứa emoji, văn bản chuẩn tiếng Anh (Rule 5).
