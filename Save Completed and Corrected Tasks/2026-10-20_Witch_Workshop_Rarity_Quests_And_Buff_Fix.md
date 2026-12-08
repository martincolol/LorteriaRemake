# Báo Cáo Hoàn Thành: Chọn Rarity Khi Chế Thuốc, Sửa 6 Công Thức Thuốc, Quest Lũy Tiến Từng Độ Hiếm, Căn Lại Vị Trí Quest Tracker, Đồng Bộ Thời Gian Buff & Avatar Phù Thủy Sky

**Thời gian thực hiện:** 2026-10-20 08:52:00 (GMT+7)  
**Mục tiêu hoàn thành:**
1. Thêm thanh chọn Rarity (Common -> Ultra) khi chế thuốc trong xưởng phù thủy Sky; chế thuốc độ hiếm nào yêu cầu cánh hoa độ hiếm đó và cho ra bình thuốc độ hiếm tương ứng.
2. Cập nhật chính xác 6 công thức chế thuốc (hỗ trợ cả công thức 2 và 3 nguyên liệu):
   - **Swiftness**: 1 Droplet + 1 Feather (2 nguyên liệu - giữ nguyên).
   - **Strength (Sức mạnh)**: 1 Stinger + 1 Fossil (2 nguyên liệu - đổi từ Rock sang Fossil).
   - **Quick Petal**: 1 Berry + 1 Feather + 1 Leaf (3 nguyên liệu).
   - **Vitality**: 1 Cactus + 1 Azalea + 1 Leaf (3 nguyên liệu).
   - **Fortune**: 1 Magnet + 1 Third Eye + 1 Seed (3 nguyên liệu).
   - **Iron Skin**: 1 Chitin + 1 Cactus (2 nguyên liệu).
3. Hệ thống Quest mở khóa theo từng Rarity và lũy tiến độ khó:
   - Mở khóa Common: diệt 3 quái loại A và 3 quái loại B (Common).
   - Mở khóa Rarity tiếp theo (Uncommon, Rare, Epic, v.v.): diệt quái đúng độ hiếm đó với số lượng tăng thêm 1 con mỗi cấp (`3 + Rarity` con).
   - Danh sách quái theo từng loại thuốc:
     * **Swiftness**: Ornithomimus & Dakotaraptor.
     * **Strength**: T-Rex & Quetzalcoatlus.
     * **Quick Petal**: Pachycephalosaurus & Fern.
     * **Vitality**: Cactus & Fern.
     * **Fortune**: Meteor & Edmontosaurus.
     * **Iron Skin**: Cactus & Baby Ant (`rr_mob_id_baby_ant` = 30, kiến thường).
4. Vị trí hiển thị Quest Tracker: Căn chuẩn xác vào ô chữ nhật màu đỏ ở mép trái màn hình ngay dưới thanh máu người chơi (`x ~ 16..240`, `y ~ 175..265`), tự co giãn theo `scale` trên màn hình điện thoại và PC.
5. Lưu trữ LocalStorage xuyên suốt (`rrolf_potions_v6`): Lưu đầy đủ 6 loại thuốc và tiến trình quest, không bị mất khi chuyển Biome hay tải lại trang.
6. Hoàn thành nhiệm vụ phải đến gặp Phù Thủy Sky để trả nhiệm vụ và mở khóa công thức.
7. Sửa lỗi icon Buff thuốc bị dừng thời gian khi chuyển tab:
   - Dùng `expire_time` tính theo wall-clock time (`emscripten_get_now() / 1000.0` hoặc `time(NULL)`). Khi người chơi chuyển sang tab khác rồi quay lại, thời gian trôi đi đúng thực tế, không bị đóng băng.
   - Đồng bộ công thức thời gian buff giữa Server và Client: Common 300s (5 phút), mỗi cấp Rarity cao hơn cộng thêm 60s.
8. Render Avatar Phù Thủy Sky trong Dialogue Box: Dùng trực tiếp hàm vector chính thức của NPC Phù Thủy Sky (`rr_witch_npc_draw_avatar` từ `RenderWitchNPC.c`).

---

## 1. Chi Tiết Các Tệp Đã Sửa Đổi & Bằng Chứng Mã Nguồn

### 1.1. `Client/Renderer/RenderWitchNPC.h` & `Client/Renderer/RenderWitchNPC.c`
- **Thay đổi:** Khai báo và cài đặt hàm `rr_witch_npc_draw_avatar(struct rr_renderer *r, float cx, float cy, float radius, float t)`.
- **Chi tiết kỹ thuật:**
  * Vẽ nền đĩa tối màu tím huyền bí `0xff251336` với vòng hào quang `0x556e3a9c`.
  * Dùng `rr_renderer_clip(r)` bao quanh hình tròn avatar.
  * Gọi trực tiếp `draw_witch_flower(r, t, 0.0f, 0.0f, 0)` với tỷ lệ scale và vị trí căn chỉnh vừa vặn trong khung tròn, hiển thị đầy đủ diện mạo Sky: nón nhọn phù thủy với dây nơ tím và khóa vàng, áo choàng tím cao cổ, khuôn mặt hoa tươi cười, má hồng, mắt có điểm sáng long lanh.
  * Viền vàng hoàng gia ngoài cùng `0xffffd768` và viền tím sáng `0xffc48aff`.

### 1.2. `Client/Game.h`
- Cập nhật cấu trúc `struct rr_potion_quest_state` thành cấu trúc tổng quát quản lý mọi nhiệm vụ cho mọi loại thuốc và mọi cấp độ hiếm:
  ```c
  struct rr_potion_quest_state
  {
      uint8_t active_quest_id; // 0 = none, 1..6 = potion id
      uint8_t target_potion_id;
      uint8_t target_rarity;
      uint8_t mob1_id;
      uint8_t mob2_id;
      uint16_t mob1_kills;
      uint16_t mob1_req;
      uint16_t mob2_kills;
      uint16_t mob2_req;
      uint32_t base_mob1_kills;
      uint32_t base_mob2_kills;
      uint8_t completed;
      // Đồng thời giữ các trường cũ để tương thích hoàn toàn
  };
  ```
- Cập nhật `struct rr_potion_buff_state`:
  Thêm trường `double expire_time` để lưu mốc thời gian thực hết hạn buff.

### 1.3. `Client/Storage.c`
- Khắc phục lỗi vòng lặp `for (uint8_t id = 1; id < 6; ++id)` bị thiếu thuốc thứ 6 (Iron Skin) -> Đổi thành `for (uint8_t id = 1; id < 7; ++id)`.
- Chuyển sang key lưu trữ mới `rrolf_potions_v6` lưu đầy đủ các trường: `active_quest_id`, `target_potion_id`, `target_rarity`, `mob1_id`, `mob2_id`, `mob1_kills`, `mob1_req`, `mob2_kills`, `mob2_req`, `base_mob1_kills`, `base_mob2_kills`, `completed`.
- Hỗ trợ đọc tương thích ngược từ `rrolf_potions_v5`.
- Xóa bỏ đoạn mã `memset(&this->potion_quest, 0, ...)` cũ từng gây mất dữ liệu quest khi reload hoặc chuyển map.

### 1.4. `Client/Ui/InGame/PotionBuffDisplay.c` & `Server/Server.c`
- **Sửa lỗi dừng thời gian khi chuyển tab:**
  * Bổ sung macro lấy thời gian thực `RR_GET_NOW_SEC()` (`emscripten_get_now() / 1000.0` trên WebAssembly / time monotonic trên native).
  * Trong `potion_buff_display_animate`: Mỗi frame tính `double rem = game->potion_buffs[p].expire_time - now;`. Khi người chơi đổi sang tab khác (khiến `requestAnimationFrame` bị trình duyệt tạm dừng) rồi quay trở lại, `now` đã tăng lên theo thời gian thực ngoài đời, thời gian buff giảm chính xác 100% không bị kẹt hay đứng im.
  * Mở rộng điều kiện uống thuốc hỗ trợ đầy đủ 6 loại thuốc (`potion_id >= 1 && potion_id < 7`).
  * Đồng bộ công thức thời gian buff trên cả Client và Server:
    `float duration = 300.0f + 60.0f * (float)rarity;` (Common: 300s = 5 phút, mỗi bậc hiếm tăng thêm 60 giây).
  * Đồng bộ ID 6 loại thuốc trong gói tin `rr_serverbound_potion_drink` trên Server:
    1: Swiftness (Speed), 2: Strength (Damage), 3: Quick Petal (Reload), 4: Vitality (HP/Regen), 5: Fortune (Drop luck), 6: Iron Skin (Defense).

### 1.5. `Client/Ui/InGame/WitchDialogue.c`
- **Thanh Chọn Rarity (Rarity Selector Bar):**
  * Tọa độ `y = -half_h + 93.0f`, gồm 7 nút bấm bo góc hiển thị 7 cấp độ hiếm:
    `[ Common ] [ Unusual ] [ Rare ] [ Epic ] [ Legendary ] [ Mythic ] [ Ultra ]`
  * Nút đang chọn phát sáng viền theo đúng màu Rarity (`RR_RARITY_COLORS`).
  * Nếu Rarity đó chưa mở khóa, trên nút có biểu tượng ổ khóa `🔒`.
- **Công Thức & Lò Luyện Crucible Thích Ứng Động (2 hoặc 3 Nguyên Liệu):**
  * Hỗ trợ động `ingredient_count` (2 hoặc 3 ô nguyên liệu).
  * Ô 2 nguyên liệu: Căn chỉnh tại `x = -135.0f` và `-10.0f`.
  * Ô 3 nguyên liệu: Căn chỉnh đều đặn tại `x = -160.0f`, `-66.0f`, `+28.0f`.
  * Vẽ cánh hoa vector với đúng độ hiếm đã chọn `rr_renderer_draw_static_petal(r, pet_id, selected_rarity, 0)`.
  * Kiểm tra số lượng cánh hoa trong kho theo đúng độ hiếm `game->inventory[pet_id][selected_rarity]`.
  * Ô thành phẩm hiển thị bình thuốc tương ứng với độ hiếm đang chọn.
- **Hệ Thống Nút Hành Động & Nhiệm Vụ Thông Minh:**
  * Đã mở khóa & đủ cánh hoa: `[ 🧪 Brew <Rarity> <Potion> x%u ]`.
  * Đã mở khóa & thiếu cánh hoa: `[ Not Enough <Rarity> Petals ]`.
  * Đang thực hiện quest của cấp độ hiếm đó: `[ ⏳ Quest: <Mob1> %u/%u • <Mob2> %u/%u ]`.
  * Đã làm xong quest: `[ ⭐ Claim <Rarity> Recipe & +<Stars> Stars! ]`.
  * Chưa nhận quest: `[ 📜 Accept Quest (Unlock <Rarity> <Potion>) ]`.
- **Khung Thoại Dưới Cùng:**
  * Thay thế avatar cũ bằng `rr_witch_npc_draw_avatar(r, av_cx, av_cy, 28.0f, t_time)`.
  * Lời thoại Sky tương tác sinh động theo từng loại thuốc và độ hiếm được chọn.

### 1.6. `Client/Ui/InGame/QuestTracker.c`
- **Vị trí chuẩn xác theo đánh dấu của bạn:**
  * Tọa độ đặt tại: `this->abs_x = (16.0f + this->width * 0.5f) * scale;` và `this->abs_y = (175.0f + this->height * 0.5f) * scale;`.
  * Kích thước `width = 230.0f; height = 92.0f;`.
  * Nằm trọn vẹn trong vùng hình chữ nhật màu đỏ ở mép trái màn hình, bên dưới thanh Level/HP của người chơi, không che thanh máu và không che nút điều khiển di động.
- **Hiển thị thông tin Quest:**
  * Tiêu đề: `[QUEST] <Rarity> <PotionName>`.
  * Mục tiêu 1: `• Slay <Mob1Name> (<Rarity>): %u / %u` (chữ xanh lá khi đủ, trắng khi chưa đủ).
  * Mục tiêu 2: `• Slay <Mob2Name> (<Rarity>): %u / %u`.
  * Khi hoàn thành: dòng chữ phát sáng nhấp nháy `✨ Completed! Talk to Sky to Claim!`.
  * Nút thu nhỏ `[–]` thành viên con nhộng gọn gàng góc màn hình và nút hủy nhiệm vụ `[X]` kèm hộp thoại xác nhận.

---

## 2. Bằng Chứng Biên Dịch & Khởi Động Dịch Vụ

Cả Server và Client WebAssembly đã được biên dịch thành công 100% với 0 lỗi:
- `SERVER_BUILD_OK`: Biên dịch thành công binary `rrolf-server`.
- `CLIENT_BUILD_OK`: Biên dịch thành công `rrolf-client.js` và `rrolf-client.wasm`.
- `Cache-Buster`: Đã cập nhật version trong `index.html` thành `v=20261020085121` đảm bảo trình duyệt luôn tải mã mới nhất, không bị vướng cache.
- Toàn bộ dịch vụ đã khởi động lại và đang lắng nghe:
  * Game Web Client: `http://localhost:8080` (Port 8080 LISTEN)
  * Game WebSocket Server: `ws://localhost:55554` (Port 55554 LISTEN)

---

## 3. Hướng Dẫn Kiểm Tra Thực Tế (Dành cho bạn)

1. Mở trình duyệt vào `http://localhost:8080` (nhấn **Ctrl + F5** để nạp bản build mới nhất).
2. Đến nói chuyện với Phù Thủy Sky (nhấn phím `[E]`):
   - Quan sát thanh chọn Rarity mới ngay dưới danh sách thuốc (`Common`, `Unusual`, `Rare`, `Epic`, `Legendary`, `Mythic`, `Ultra`).
   - Kiểm tra avatar phù thủy ở góc trái khung thoại: đã dùng đúng avatar vector sắc nét của Sky.
   - Bấm chọn các loại thuốc để kiểm tra công thức:
     * **Swiftness**: 2 ô (Droplet + Feather).
     * **Strength**: 2 ô (Stinger + Fossil).
     * **Quick Petal**: 3 ô (Berry + Feather + Leaf).
     * **Vitality**: 3 ô (Cactus + Azalea + Leaf).
     * **Fortune**: 3 ô (Magnet + Third Eye + Seed).
     * **Iron Skin**: 2 ô (Chitin + Cactus).
3. Bấm nhận Quest cho một loại thuốc và độ hiếm:
   - Quest Tracker xuất hiện ngay ở mép trái màn hình bên dưới thanh máu (đúng ô chữ nhật đỏ).
   - Kiểm tra yêu cầu săn quái: Common cần 3 con mỗi loại, Uncommon cần 4 con mỗi loại...
   - Săn quái đúng độ hiếm để tích lũy tiến độ.
   - Thử chuyển tab trình duyệt sang tab khác vài phút rồi quay lại: kiểm tra đồng hồ và buff không bị đứng thời gian.
   - Khi hoàn thành, đến gặp Phù Thủy Sky để trả quest và mở khóa công thức Rarity đó!
