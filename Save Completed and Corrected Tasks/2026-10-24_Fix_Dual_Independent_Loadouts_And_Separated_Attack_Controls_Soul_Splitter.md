# Báo Cáo: Tách Biệt Hoàn Toàn 2 Loadout Độc Lập (Có Cả Loadout Phụ) & Tách Biệt Điều Khiển Tấn Công/Phòng Thủ Cho Soul Splitter

**Ngày hoàn thành:** 24/10/2026  
**Dự án:** Roff.io (biggRoff.ioV2)  
**Trạng thái:** ✅ Đã hoàn thành, biên dịch thành công 100%, dịch vụ game đang hoạt động.

---

## 1. Yêu cầu chi tiết từ người dùng
Người dùng đã chỉ rõ thiết kế chính xác cho Soul Splitter:
1. **Không dùng chung loadout giữa 2 mảnh:**
   - Khi chia tách bằng Soul Splitter, không phải mảnh 1 dùng loadout chính còn mảnh 2 dùng loadout phụ.
   - Mỗi mảnh phải có một bộ loadout hoàn chỉnh riêng biệt, bao gồm cả **loadout chính (primary)** và **loadout phụ (secondary)**.
   - Mảnh 1 (Body 1): có loadout chính (`slots`) và loadout phụ (`secondary_slots`).
   - Mảnh 2 (Body 2): có loadout chính riêng (`sub_slots`) và loadout phụ riêng (`sub_secondary_slots`).
   - Khi nhấn `[R]`, chuyển camera và quyền điều khiển sang mảnh 2, thanh hotbar hiển thị loadout hoàn toàn mới của mảnh 2.
   - Bấm `[X]` hoặc các phím đổi slot `1..9, 0, -, =` sẽ hoán đổi giữa loadout chính và phụ của chính mảnh đang được chọn.
   - Thao tác kéo thả, trang bị, gỡ bỏ petal tác động trực tiếp vào loadout của mảnh đang active.
   - Khi tháo Soul Splitter (hợp nhất 2 mảnh), các petal trên mảnh 2 (`sub_slots` và `sub_secondary_slots`) được hoàn trả đầy đủ về `inventory`.
2. **Tách biệt hoàn toàn điều khiển tấn công & phòng thủ:**
   - Các phím giữ tấn công `[` và giữ phòng thủ `]` áp dụng riêng cho từng mảnh, không áp dụng chung.
   - Các thao tác điều khiển tức thời (Chuột trái, Chuột phải, phím `Space` để tấn công, phím `Shift` để phòng thủ) chỉ áp dụng cho mảnh đang được điều khiển, không làm mảnh còn lại vung ra hay thu vào theo.
   - Mảnh không được điều khiển duy trì trạng thái hold riêng biệt của nó (nếu đang bật hold attack thì nó tiếp tục bung ra chiến đấu độc lập, nếu không bật thì ở trạng thái mặc định).

---

## 2. Các thay đổi kỹ thuật chi tiết

### 2.1. Cấu trúc dữ liệu và đồng bộ Shared (`Shared/Component/PlayerInfo.h`, `Shared/Component/PlayerInfo.c`)
- **Bổ sung mảng slot riêng cho Mảnh 2:**
  - `sub_slots[RR_MAX_SLOT_COUNT]`: Bộ loadout chính của Mảnh 2.
  - `sub_secondary_slots[RR_MAX_SLOT_COUNT]`: Bộ loadout phụ của Mảnh 2.
  - `sub_input`: Lưu trữ input byte (Attack/Defend bitflags) dành riêng cho Mảnh 2.
- **Hệ thống đánh chỉ số slot toàn diện (0..47):**
  - `0..11`: Body 1 Primary (`slots`)
  - `12..23`: Body 1 Secondary (`secondary_slots`)
  - `24..35`: Body 2 Primary (`sub_slots`)
  - `36..47`: Body 2 Secondary (`sub_secondary_slots`)
- **Cập nhật các hàm xử lý slot:**
  - `get_player_info_slot_by_pos`: Phân giải con trỏ chính xác cho cả 4 mảng slot.
  - `set_slot_hp`, `set_slot_cd`, `set_slot_stack`: Cập nhật đúng slot tương ứng.
  - `rr_component_player_info_petal_swap`: Khi `active_split_index == 1` (đang chọn Mảnh 2), phím `X` tráo đổi giữa `sub_slots` và `sub_secondary_slots`; khi `active_split_index == 0`, tráo đổi `slots` và `secondary_slots`.
  - `rr_component_player_info_swap_slots`: Hoán đổi vị trí slot trong bộ loadout của mảnh đang active.
  - `rr_component_player_info_set_slot` & `clear_slot`: Trang bị/gỡ bỏ vào đúng `sub_slots` / `sub_secondary_slots` khi đang ở Mảnh 2.
  - `rr_component_player_info_write` & `read`: Tuần tự hóa và giải mã đầy đủ cả 4 mảng slot giữa Server và Client WebAssembly.
  - `rr_component_player_info_mark_petals_dirty`: Hàm nội bộ sạch sẽ để đánh dấu dirty flag `protocol_state` khi chuyển đổi mảnh hoặc đổi loadout.

### 2.2. Giao thức Serverbound & Server Logic (`Server/Server.c`, `Server/System/PetalBehavior.c`)
- **Giao thức Input tách biệt:**
  - `rr_serverbound_input` đọc `input` (Body 1) và byte `sub_input` (Body 2 khi Soul Splitter active).
- **Trang bị & Chống đúp petal:**
  - `rr_serverbound_equip_petal`: Tính tổng số petal đã dùng trên toàn bộ 4 mảng slot (`slots`, `secondary_slots`, `sub_slots`, `sub_secondary_slots`) đảm bảo không bị vượt quá số lượng trong túi đồ.
  - Cấm trang bị Soul Splitter vào Mảnh 2.
- **Mô phỏng vật lý Petal độc lập:**
  - Trong `system_flower_petal_movement_logic`: Xác định chủ thể sở hữu của từng cánh hoa (`owner_hash == sub_flower_id`). Tính toán `effective_input`: nếu petal thuộc Mảnh 2 thì dùng `sub_input`, nếu thuộc Mảnh 1 thì dùng `player_info->input`.
  - Mọi hành vi tấn công (`& 1`), phòng thủ (`& 2`), mở rộng tầm bay `holdingRadius`, bắn peas, phóng tên lửa, nhả tơ web,... của Mảnh 1 và Mảnh 2 giờ đây hoạt động hoàn toàn độc lập theo `effective_input`.
  - Biểu cảm khuôn mặt (`face_flags`) của hoa chính và hoa phụ được gắn cờ riêng biệt theo input của từng mảnh.
  - Vòng lặp mô phỏng cánh hoa cho Mảnh 2 chuyển sang chạy trên `sub_slots` (thay vì dùng nhầm `secondary_slots` như trước). Hỗ trợ Petal Mimic sao chép từ slot trước trong `sub_slots`.
  - Cập nhật HP và Cooldown của Mảnh 2 chính xác tại dải chỉ số `outer + RR_MAX_SLOT_COUNT * 2`.
  - Khi tháo Soul Splitter: Hoàn trả toàn bộ petal trong `sub_slots` và `sub_secondary_slots` về `client->inventory`, dọn dẹp sạch sẽ các entity petal đang bay của Mảnh 2.

### 2.3. Client & UI tương tác (`Client/Game.h`, `Client/Game.c`, `Client/Ui/InGame/Loadout.c`, `Client/Ui/InGame/LoadoutDrag.c`, `Client/Mobile.c`)
- **Cache Loadout & Quản lý Hotbar:**
  - Bổ sung `sub_hold_attack` và `sub_hold_defense` trong struct `cache` của Client.
  - Hàm `rr_game_sync_cache_loadout_from_active_split`: Tự động nạp dữ liệu hiển thị của `cache.loadout[0..23]` từ `(slots, secondary_slots)` nếu `active_split_index == 0`, hoặc từ `(sub_slots, sub_secondary_slots)` nếu `active_split_index == 1`.
  - Khi bấm `[R]`, client chuyển ngay lập tức `active_split_index` và đồng bộ `cache.loadout`, giao diện hotbar thay đổi ngay lập tức sang bộ loadout của mảnh kia.
- **Phím tắt Tấn công / Phòng thủ riêng biệt:**
  - Khi bấm `[`: Nếu đang chọn Mảnh 2 (`active_split_index == 1`), bật/tắt `sub_hold_attack`; nếu đang chọn Mảnh 1, bật/tắt `hold_attack`.
  - Khi bấm `]`: Nếu đang chọn Mảnh 2, bật/tắt `sub_hold_defense`; nếu đang chọn Mảnh 1, bật/tắt `hold_defense`.
  - Các thao tác chuột (Chuột trái, Chuột phải) và phím `Space` / `Shift` được gom vào `dyn_input`. Chỉ mảnh đang active mới nhận `dyn_input`. Mảnh không active chỉ chạy theo cờ hold riêng của nó.
- **Kéo thả và Tương tác Loadout (Loadout.c & LoadoutDrag.c):**
  - Hàm helper `loadout_get_effective_slot_ptr` và `loadout_drag_get_effective_slot` trỏ chính xác vào slot của mảnh đang active.
  - Xem thông tin tooltip, kéo thả thay đổi vị trí, trang bị từ túi đồ, bấm nút Clear,... đều tác động chuẩn xác vào mảnh đang điều khiển.
- **Tuân thủ Rule 3 (Mobile & Desktop Responsive):**
  - Cập nhật `rr_write_serverbound_packet_mobile` trong `Client/Mobile.c` hỗ trợ định tuyến nút Attack/Defend cảm ứng tới mảnh đang active và gửi kèm `sub_input` lên Server.

---

## 3. Bằng chứng kiểm tra và biên dịch (Evidence)

### 3.1. Biên dịch Server (`build_server.sh`)
```bash
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_server.sh"
```
**Kết quả:**
```
[ 65%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/Component/PlayerInfo.c.obj
[ 73%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
Exit code: 0
```

### 3.2. Biên dịch Client WebAssembly (`build_client.sh`)
```bash
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"
```
**Kết quả:**
```
[  1%] Building C object CMakeFiles/rrolf-client.dir/Game.c.obj
[  6%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/Component/PlayerInfo.c.obj
[  9%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
Exit code: 0
```

### 3.3. Cache-Busting & Cập nhật Public Assets
- Cập nhật phiên bản cache-busting `?v=20261024173100` trong cả `Client/public/index.html` và `public/index.html`.
- Đồng bộ `rrolf-client.js` và `rrolf-client.wasm` sang thư mục `public/`.

### 3.4. Trạng thái dịch vụ sau khi khởi động lại (`start-all.sh`)
```bash
ss -tln | grep -E ':(1234|55554|8080)'
```
**Kết quả:**
```
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   (Web Server Client)
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   (Game Server rrolf-server)
LISTEN 0      511                 *:55554            *:*   (Master Server Node.js)
```

---

## 4. Tóm tắt kết quả
- Mảnh 1 và Mảnh 2 có 2 bộ loadout riêng biệt, mỗi bộ đều có đầy đủ hàng slot chính (primary) và hàng slot phụ (secondary).
- Bấm `[R]` chuyển giao diện hotbar sang loadout của mảnh tương ứng. Bấm `[X]` tráo đổi chính/phụ của mảnh đó.
- Nút `[` và `]` cùng các thao tác chuột / phím Space / Shift hoạt động độc lập tuyệt đối giữa 2 mảnh hoa.
- Hoàn toàn tuân thủ Rule 2 (không tự ý test game trên trình duyệt).
- Hoàn toàn tuân thủ Rule 3 (tự căn chỉnh và hỗ trợ cả mobile lẫn desktop).
