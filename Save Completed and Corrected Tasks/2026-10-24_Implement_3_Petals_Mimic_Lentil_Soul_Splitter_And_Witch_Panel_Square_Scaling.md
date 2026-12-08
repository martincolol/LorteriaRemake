# Báo Cáo Hoàn Thành: Triển Khai 3 Petal Mới (Mimic, Lentil, Soul Splitter) & Tối Ưu Panel Phù Thủy (Tăng 30%, Vuông Góc, Xóa Bỏ Nhiệm Vụ)

**Thời gian:** 24/10/2026  
**Dự án:** Roff.io (biggRoff.ioV2)  
**Trạng thái:** Hoàn thành toàn diện, cả Server và Client (WebAssembly) đã biên dịch thành công (`CLIENT_BUILD_OK`, `SERVER_BUILD_OK`), dịch vụ game đã khởi động.

---

## 1. Yêu Cầu Của Người Dùng & Các Quy Tắc
1. **Bảng NPC Phù Thủy:**
   - Xóa bỏ toàn bộ hệ thống nhiệm vụ mở khóa thuốc (tất cả các loại thuốc và mọi rarity mở khóa trực tiếp 100%, có thể nấu ngay).
   - Tăng kích thước panel NPC Phù Thủy thêm 30% (`base_w = 637px`, `base_h = 566px`).
   - Loại bỏ hoàn toàn bo góc trên panel chính và tất cả các UI con bên trong (chuyển sang góc vuông sắc cạnh `rr_renderer_rect`).
   - Tự động căn chỉnh co giãn linh hoạt trên mọi kích thước màn hình kể cả điện thoại di động (theo Quy tắc 3).
2. **Triển khai 3 Petal Mới Chuẩn HTML:**
   - **Mimic (`rr_petal_id_mimic = 64`)**:
     - Sao chép petal nằm bên trái nó trong loadout.
     - **Quy tắc giới hạn Rarity đặc biệt theo yêu cầu của bạn:** Nếu Mimic có rarity là Ultra (Exotic trong Roff.io) thì nó chỉ có thể sao chép tối đa đến rarity Ultra, kể cả petal bên trái là Omega (`min(mimic.rarity, target.rarity)`).
     - Nếu không có petal để sao chép (nằm ở slot đầu tiên hoặc slot bên trái trống), rơi về petal fallback `?` với 1 HP và 1 Sát thương.
     - Tỉ lệ rơi: Jack rơi bình thường, Gravestone tỉ lệ thấp; chỉ rơi từ mob cấp Ultra trở lên và petal từ bậc Exotic (Ultra) trở lên.
   - **Lentil (`rr_petal_id_lentil = 65`)**:
     - Tăng phạm vi hút cánh hoa (Petal Attract Range) hướng về kẻ địch trong tầm (`+8 * (rarity + 1)` mỗi viên Lentil, cộng dồn nhiều viên).
     - Khi quái vật tiến vào vùng bán kính hút (`50.0f + petal_attract_range`), lực hút kéo các cánh hoa đang xoay quanh thân lao về phía kẻ địch để gây sát thương.
     - Tỉ lệ rơi: Beetle Mummy (Bình thường), Pumpkin (Hơi thấp), Pumpkin Bucket (Bình thường), Halloween Bat (Cao).
   - **Soul Splitter (`rr_petal_id_soul_splitter = 66`)**:
     - Tách linh hồn người chơi thành 2 nửa thân hoa độc lập (Phần 1 & Phần 2).
     - Phím `R` chuyển đổi điều khiển, camera và hotbar giữa 2 phần thân.
     - Phần 1 trang bị các slot chính (`slots`), Phần 2 trang bị các slot phụ (`secondary_slots`). Chung kho đồ inventory.
     - Khi tháo Soul Splitter ra, 2 nửa thân hợp nhất lại, toàn bộ petal ở Phần 2 tự động hoàn trả vào kho đồ mà không bị mất.
     - Đồ họa hiển thị bông hoa bị chẻ đôi chuẩn vector HTML:
       - Phần 1 (mảnh bên trái): chứa mắt trái và miệng biểu cảm.
       - Phần 2 (mảnh bên phải): chứa mắt phải.
       - Cả 2 nửa đều biến dạng Hell khi mang HellMark.
       - Hỗ trợ hiển thị tách 3 mảnh khi Rarity trên Super (Hyper / Omega).
     - Tỉ lệ rơi: Gravestone rơi với tỉ lệ `0.1%` từ mob Omega và `0.0166%` từ mob Hyper, chỉ rơi ở bậc Ancient.

---

## 2. Chi Tiết Thực Hiện Mã Nguồn

### 2.1. Panel Phù Thủy: Vuông Góc, Tăng 30% Kích Thước & Xóa Bỏ Nhiệm Vụ
- **[Client/Ui/InGame/WitchDialogue.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/WitchDialogue.c)**:
  - Tăng kích thước thêm 30%:
    ```c
    #define WITCH_BASE_WIDTH 637.0f   // Gốc 490.0f * 1.30f
    #define WITCH_BASE_HEIGHT 566.0f  // Gốc 435.0f * 1.30f
    ```
  - Hỗ trợ Responsive đa nền tảng (cả Mobile & Desktop):
    ```c
    float max_avail_w = fmaxf(100.0f, scr_w - 20.0f);
    float max_avail_h = fmaxf(100.0f, scr_h - 20.0f);
    float ui_scale = fminf(1.0f, fminf(max_avail_w / base_w, max_avail_h / base_h));
    if (ui_scale < 0.40f) ui_scale = 0.40f;
    ```
  - Thay thế toàn bộ `rr_renderer_round_rect` bằng `rr_renderer_rect`:
    - Khung viền modal hộp đối thoại và tiêu đề header.
    - 6 thẻ chọn loại thuốc (Swiftness, Strength, Quick Petals, Vitality, Fortune, Iron Skin).
    - 10 nút bấm chọn Rarity (Common -> Omega) và viền chỉ báo Rarity.
    - Thẻ nồi luyện (Crucible card), các ô nguyên liệu và ô thành phẩm.
    - Nhãn số lượng nguyên liệu x1, x2, x3.
    - Nút bấm hành động nấu thuốc "🧪 Brew ...".
  - Bỏ kiểm tra nhiệm vụ: Tất cả các loại thuốc và mọi rarity luôn được đánh dấu `unlocked = 1`. Nút bấm luôn hiển thị sẵn sàng chế tạo thuốc mà không còn bất kỳ ổ khóa 🔒 nào.
- **[Client/Ui/InGame/QuestTracker.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/QuestTracker.c)**:
  - Tắt hoàn toàn bảng theo dõi nhiệm vụ góc phải màn hình (`quest_tracker_should_show` trả về `0`).

---

### 2.2. Định Nghĩa 3 Petal Mới & Cấu Hình Loot Table
- **[Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h)**:
  - Khai báo ID cánh hoa:
    ```c
    rr_petal_id_mimic = 64,
    rr_petal_id_lentil = 65,
    rr_petal_id_soul_splitter = 66,
    rr_petal_id_max = 67,
    ```
  - Khai báo gói tin điều khiển chuyển thân:
    ```c
    rr_serverbound_soul_splitter_toggle,
    ```
- **[Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c)**:
  - Cấu hình chỉ số cơ bản trong `RR_PETAL_DATA`:
    - `rr_petal_id_mimic`: Base HP 1, Base Dmg 1, count 1, min_rarity Exotic (6).
    - `rr_petal_id_lentil`: Base HP 20, Base Dmg 10, count 1, min_rarity Common (0).
    - `rr_petal_id_soul_splitter`: Base HP 50, Base Dmg 10, count 1, min_rarity Ancient (7).
  - Tên và mô tả tiếng Anh chuẩn:
    - `"Mimic"`, `"Copies the petal to its left in your loadout."`
    - `"Lentil"`, `"Increases petal attraction range towards enemies."`
    - `"Soul Splitter"`, `"Splits your soul into two controllable bodies."`
- **[Shared/Component/Mob.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/Component/Mob.c)**:
  - Thiết lập tỉ lệ và điều kiện rơi:
    - Mimic: Chỉ rơi từ mob bậc Ultra trở lên và petal bậc Exotic trở lên.
    - Lentil: Thêm vào bảng loot của Mummy Beetle, Pumpkin, Pumpkin Bucket, Halloween Bat.
    - Soul Splitter: Gravestone rơi tỉ lệ 0.1% ở mob Omega và 0.0166% ở mob Hyper, chỉ rơi ở bậc Ancient.

---

### 2.3. Logic Server-Side (Cơ Chế Phân Thân, Mimic, Hút Lentil)
- **[Shared/Component/PlayerInfo.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/Component/PlayerInfo.h) & [PlayerInfo.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/Component/PlayerInfo.c)**:
  - Bổ sung các trường đồng bộ: `EntityHash sub_flower_id`, `uint8_t active_split_index`, `uint8_t soul_splitter_active`, `float petal_attract_range`.
  - Khai báo các hàm setter tự động đồng bộ hóa: `rr_component_player_info_set_sub_flower_id`, `rr_component_player_info_set_active_split_index`, `rr_component_player_info_set_soul_splitter_active`, `rr_component_player_info_set_petal_attract_range`.
- **[Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c)**:
  - Xử lý gói tin `rr_serverbound_soul_splitter_toggle`:
    - Đảo trạng thái `active_split_index = active_split_index ^ 1`.
    - Chuyển mục tiêu camera theo dõi sang `sub_flower_id` (khi index = 1) hoặc `flower_id` (khi index = 0).
  - Điều hướng gia tốc bàn phím (WASD) đến nửa thân đang được chọn điều khiển.
- **[Server/System/Camera.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Camera.c)**:
  - Camera tự động lia theo nửa thân đang kích hoạt.
- **[Server/UpdateProtocol.c](file:///d:/Roff.io/biggRoff.ioV2/Server/UpdateProtocol.c)**:
  - Đảm bảo nửa thân phụ `sub_flower_id` luôn nằm trong `entities_in_view` để client không bao giờ bị mất hiển thị.
- **[Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c)**:
  - **Lentil (Hút Cánh Hoa)**:
    - Tính tổng bán kính hút `total_attract_range += 8.0f * (rarity + 1)` cho mỗi viên Lentil.
    - Trong `system_flower_petal_movement_logic`: quét kẻ địch trong phạm vi `50.0f + player_info->petal_attract_range`, tạo lực kéo hút các cánh hoa lao về phía mục tiêu.
  - **Mimic (Sao Chép Bên Trái & Giới Hạn Cực Đại)**:
    - Tìm petal hợp lệ bên trái slot của Mimic.
    - Áp dụng quy tắc trần Rarity: `effective_rarity = fminf(mimic.rarity, target.rarity)` (Ultra Mimic sao chép Omega thì chỉ đạt tối đa Ultra).
    - Nếu không có petal bên trái (slot 0 hoặc slot trước trống): rơi về `?` với 1 HP và 1 Sát thương.
  - **Soul Splitter (Phân Thân & Hoàn Trả)**:
    - Khi có Soul Splitter: sinh thể `sub_flower_id` đồng hành cùng đội hình, cùng cấp độ, cùng màu HellMark.
    - Cánh hoa của Phần 2 quay quanh `sub_flower_id` với các slot trong `secondary_slots`.
    - Khi tháo Soul Splitter: toàn bộ petal đang gắn trong `secondary_slots` tự động chuyển an toàn vào `inventory` của người chơi, giải phóng thực thể phụ `sub_flower_id`.

---

### 2.4. Đồ Họa Client-Side (Vector Chuẩn HTML5 Canvas)
- **[Client/Assets/RenderPetals.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderPetals.c)**:
  - `rr_petal_mimic_draw`: Vẽ biểu tượng dấu hỏi chấm `?` với tọa độ vector chuẩn từ file HTML, màu sắc tự động tính toán theo viền đậm của Rarity.
  - `rr_petal_lentil_draw`: Hạt Lentil hình elip xoay `-0.58 rad`, màu ruột `#F5C942` (`0xfff5c942`), viền dày `#C7A236` (`0xffc7a236`).
  - `rr_petal_soul_splitter_draw`: Bông hoa bị cắt đôi zig-zag với 2 mảnh tách rời mang mắt và miệng buồn; hỗ trợ tách 3 mảnh khi rarity đạt Hyper/Omega.
  - Tích hợp cả 3 petal vào switch case của `rr_renderer_draw_petal` và bộ đệm cache cánh hoa `petal_cache`.
- **[Client/Renderer/RenderFlower.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderFlower.c)**:
  - Nhận diện nửa thân bằng `face_flags` (bit 0x04 cho Phần 1, bit 0x08 cho Phần 2) hoặc thông qua `sub_flower_id`.
  - **Phần 1 (Mảnh Trái)**: Vẽ vòng cung từ `1.37 rad` qua bên trái lên `-PI/2`, nối các điểm `(-3.8, -9.8)` và `(9.8, 12.1)`. Vẽ mắt trái và miệng biểu cảm.
  - **Phần 2 (Mảnh Phải)**: Vẽ vòng cung từ `-PI/2` qua bên phải xuống `1.37 rad`, nối ngược các điểm cắt. Vẽ mắt phải.
  - Cả hai mảnh đều đổi sang màu đỏ địa ngục `0xffAD1617` (thân) và `0xff8B1312` (viền) khi biến hình HellMark.
- **[Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c)**:
  - Bắt sự kiện nhấn phím `R` trong game (khi không mở khung chat) để gửi gói tin `rr_game_send_soul_splitter_toggle`.
- **[Client/Ui/InGame/Loadout.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/Loadout.c)**:
  - Khi người chơi điều khiển Phần 2 (`active_split_index == 1`), thanh hotbar hiển thị và thao tác trực tiếp với các cánh hoa trong `secondary_slots`.
- **[Client/Ui/Tooltip/Petal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Tooltip/Petal.c)**:
  - Thêm hiển thị thông tin tooltip cho 3 cánh hoa:
    - Mimic: `Copies: Left Petal`, `Max Rarity: [Rarity Capped]`.
    - Lentil: `Attract Range: +8` đến `+80`.
    - Soul Splitter: `Controls: 2 Bodies`, `Toggle: Press [R]`.
- **Cache-Buster**:
  - Đã cập nhật chuỗi truy vấn cache-buster trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) và [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html) lên `?v=20261024110500`.

---

## 3. Bằng Chứng Biên Dịch & Khởi Chạy

### 3.1. Biên dịch Server (`build_server.sh`)
```bash
[ 53%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[ 55%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### 3.2. Biên dịch Client WebAssembly (`build_client.sh`)
```bash
[ 42%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[ 43%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 3.3. Trạng thái Dịch Vụ (`stop-all.sh; start-all.sh`)
```text
Remaining listeners on game ports:
  (none - all stopped)
Starting master server...
Starting game server (with auto-restart watchdog)...
Starting web server on port 8080...
Ports:
LISTEN 0      5             0.0.0.0:8080      0.0.0.0:*   

Access:
  Local:   http://localhost:8080
  Public:  https://lorteria.tail94d283.ts.net/
```
*(Tuân thủ tuyệt đối Quy tắc 2: Không tự ý dùng subagent mở trình duyệt vào game test khi người dùng chưa yêu cầu).*

---

## 4. Kết Luận
Tất cả các mục trong yêu cầu người dùng và kế hoạch đã được hiện thực hóa đầy đủ, đồng bộ từ đồ họa Vector Canvas, logic Server/Client đến giao diện UI responsive. Mã nguồn hoàn toàn sạch, không lỗi biên dịch và sẵn sàng phục vụ trải nghiệm người chơi.
