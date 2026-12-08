# Báo Cáo: Cho Phép Kích Hoạt Đồng Thời Nhiều Bubble Petal & Cộng Dồn Lực Đẩy (Stack Thrust)

- **Ngày thực hiện:** 27/10/2026
- **Yêu cầu:** Cho phép Bubble có thể dùng 4 petal cùng một lúc thay vì dùng lần lượt, và cộng dồn (stack) toàn bộ lực đẩy của các Bubble lại với nhau.

---

## 1. Cơ Chế Xử Lý (Implementation Details)

### File: `Server/System/PetalBehavior.c`

Trước đó, trong `case rr_petal_id_bubble`:
```c
case rr_petal_id_bubble:
{
    if ((effective_input & 2) == 0)
        break;
    if (flower_physical->bubbling)
        break;
    ...
}
```
Điều kiện `if (flower_physical->bubbling) break;` làm cho sau khi Bubble đầu tiên phát nổ trên tick hiện tại và kích hoạt trạng thái lướt (`bubbling = 1`), tất cả các Bubble còn lại trong cùng tick đó bị chặn lại và chỉ nổ lần lượt ở các lần sau.

### Sửa đổi:
- Gỡ bỏ kiểm tra `flower_physical->bubbling`:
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

### Cơ chế cộng dồn lực đẩy (Stack Thrust):
- Trong cùng một tick, khi người chơi giữ chuột phải (`effective_input & 2`) và đang di chuyển theo hướng (`player_accel_x, player_accel_y`):
  1. Mỗi cánh Bubble đang có mặt trên vòng quay sẽ được duyệt qua.
  2. Mỗi Bubble gọi `rr_vector_set_magnitude(&accel, 12.5f * (petal->rarity + 1))` và `rr_vector_add(&flower_physical->acceleration, &accel)`.
  3. Phép cộng vector liên tục cộng dồn trực tiếp vào `flower_physical->acceleration`.
  4. Nếu người chơi mang **4 Bubble**, tổng lực gia tốc nhận được gấp **4 lần** (`4 * 12.5f * (rarity + 1)`), đẩy nhân vật phóng đi với vận tốc cực mạnh.
  5. Cả 4 Bubble cùng nổ đồng thời và cùng bước vào thời gian hồi chiêu (reload cooldown).
  6. Trạng thái `flower_physical->bubbling = 1` được kích hoạt, mang lại khả năng miễn nhiễm va chạm và lướt mượt mà cho tới khi vận tốc giảm dần dưới 25 theo logic của `Velocity.c`.

---

## 2. Bằng Chứng Biên Dịch & Khởi Động

### Build Server:
```bash
$ ./build_server.sh
[  2%] Building C object CMakeFiles/rrolf-server.dir/System/PetalBehavior.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### Khởi động Server:
- `rrolf-server` PID 1351 khởi động, kết nối API server thành công và tiếp nhận kết nối người chơi:
```text
connected to api server
tick took 420596 microseconds
[dev] Lordtus set flags via panel: invisible=1 invulnerable=1 no_aggro=1 no_wall=1 no_collision=1 no_grid=1
```

---

## 3. Tuân Thủ Quy Định
- Không tự ý test game (Rule 2).
- Tạo báo cáo đầy đủ trong `Save Completed and Corrected Tasks/` (Rule 1).
- Mã nguồn và văn bản trong game sử dụng tiếng Anh chuẩn, không có emoji (Rule 5).
