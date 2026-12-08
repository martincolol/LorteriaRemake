# Báo Cáo: Khắc Phục Triệt Để Vị Trí Witch NPC, UI Uống Thuốc Căn Giữa, Chuyển Tab Inventory Với Nút `>`, Viền Bo Góc 5%, Nút Đóng Settings Panel Và Xóa Nút Halloween Thừa Ở Sảnh

**Ngày thực hiện:** 19/10/2026  
**Dự án:** Roff.io (biggRoff.ioV2)  
**Trạng thái:** Đã hoàn thành, biên dịch thành công 100% C-Server & Emscripten WebAssembly Client, khởi động lại server.

---

## 1. Danh Sách Nhiệm Vụ & Vấn Đề Đã Giải Quyết

1. **Khắc phục lỗi không thấy Sky the Witch:**
   - **Nguyên nhân gốc rễ:** Mê cung Halloween Spooky Mire là dạng lưới mở rộng 80x80 (`grid_size = 1024`). Điểm hồi sinh người chơi được tính với tỉ lệ `2 * 20 * 1024 = 40,960` và `2 * 36 * 1024 = 73,728`. Tuy nhiên, trong [RenderWitchNPC.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderWitchNPC.h), toạ độ NPC trước đó chỉ lấy `(20 * 1024 + 512) = 20,992` và `(36 * 1024 + 512) = 37,376` (thiếu hệ số `2 *`). Do đó phù thuỷ bị đặt cách xa người chơi hơn 40,000 pixel sang góc khác của bản đồ.
   - **Khắc phục:** Cập nhật toạ độ chuẩn `RR_WITCH_NPC_WORLD_X = (2 * 20 * 1024 + 1024) = 41,984.0f` và `RR_WITCH_NPC_WORLD_Y = (2 * 36 * 1024 + 1024) = 74,752.0f`. Khi người chơi spawn ở South Start Zone, phù thuỷ Sky the Witch và vạc thuốc khổng lồ sẽ xuất hiện ngay trước mắt.

2. **Thêm lệnh dịch chuyển tới phù thuỷ (`/witch`, `/tp witch`, `/tp sky`):**
   - Trong [Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c), hỗ trợ lệnh `/witch` hoặc `/tp witch` hoặc `/tp sky`. Khi gõ lệnh này trong khung chat, server sẽ đưa toạ độ người chơi tới thẳng `(41984.0f, 74872.0f)` (đứng ngay trước mặt phù thuỷ Sky) và thông báo: `"Teleported to Sky the Witch!"`.

3. **Xoá nút `🎃 Halloween` ở thanh biome sảnh lobby:**
   - Người dùng đã có nút `🎃 Event` chuyên dụng để mở bảng chọn chế độ Halloween Spooky Mire.
   - Trong [Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c), đã xoá nút thừa `rr_ui_create_squad_biome_button_init("🎃 Halloween", 0xffd35400, rr_biome_id_halloween)`.

4. **Sửa lỗi modal uống thuốc (Drink Potion) bị lệch góc màn hình:**
   - **Nguyên nhân gốc rễ:** Hệ thống UI engine [Element.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Element.c) đã tự động dịch ma trận toạ độ về `(this->abs_x, this->abs_y)`. Tuy nhiên [PotionBuffDisplay.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/PotionBuffDisplay.c) lại gọi `rr_renderer_translate` lần thứ 2, làm toạ độ bị nhân đôi đẩy toàn bộ khung thoại ra tít góc dưới bên phải màn hình.
   - **Khắc phục:** Thiết lập lại ma trận `rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0)` và translate trực tiếp về tâm màn hình `(r->width * 0.5f, r->height * 0.5f)` kết hợp responsive scale cho điện thoại/màn hình nhỏ.

5. **Quy chuẩn bo góc chỉ 5% (Corner Radius = Height * 0.05f):**
   - **Drink Potion Modal:** Chiều cao 180px -> Bo góc chính xác `180 * 0.05 = 9.0f`. Nút bấm cao 36px -> Bo góc `36 * 0.05 = 1.8f`.
   - **Witch Dialogue Modal:** Chiều cao 320px -> Bo góc chính xác `320 * 0.05 = 16.0f`.
   - **Witch Crafting Modal:** Chiều cao 300px -> Bo góc chính xác `300 * 0.05 = 15.0f`.
   - **Abandon Quest Modal:** Chiều cao 160px -> Bo góc chính xác `160 * 0.05 = 8.0f`.

6. **Làm dấu `[X]` đóng cửa sổ giống chuẩn Settings Panel:**
   - Thay thế toàn bộ nút tròn đỏ chữ X cũ bằng nút đóng tiêu chuẩn của Settings panel:
     - Khung hình vuông bo góc kích thước 24x24px, màu nền bán trong suốt `0x80fc3434` (đỏ ruby).
     - Hiệu ứng đổi màu tối khi di chuột qua (`rr_renderer_add_color_filter(r, 0xff000000, 0.2f)`).
     - Hai đường gạch chéo vẽ bằng vector nét mảnh, line cap tròn (`round`), độ dày `close_size / 6.0f`, màu trắng `0xcfffffff`.
   - Áp dụng trên cả: Drink Potion Modal, Witch Dialogue Modal, Witch Crafting Modal.

7. **Nền thuốc trong kho đồ giống hệt Petal và thêm nút chuyển Tab `>`:**
   - **Nền thuốc:** Trong [Inventory.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/Inventory.c), hàm `potion_button_on_render` gọi trực tiếp `rr_renderer_draw_background(renderer, data->rarity, 1);` giống hệt ô cánh hoa. Badge số lượng `x2`, `x5` dùng chung `inventory_button_count_on_render`.
   - **Nút chuyển tab `>`:**
     - Thêm biến trạng thái `s_inventory_tab` (0 = Petals, 1 = Potions).
     - Khi ở tab Petal: Tiêu đề hiển thị `"Inventory"`, bên phải có nút tím ánh vàng `[ 🧪 > ]`. Bấm vào sẽ chuyển sang tab Thuốc.
     - Khi ở tab Thuốc: Bên trái có nút `[ < 🌸 ]`, bên cạnh là tiêu đề `"Potions"`. Bấm vào sẽ quay về Petal.
     - Phụ đề chuyển linh hoạt: `"Drag a petal to equip it"` (khi xem petal) và `"Click a potion to drink it"` (khi xem thuốc).
     - Tự động ẩn thanh tìm kiếm/stack khi xem thuốc để giao diện thoáng đẹp.

---

## 2. Bằng Chứng Biên Dịch & Triển Khai (Build Verification)

### A. Biên dịch Server C:
```bash
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_server.sh"
[  2%] Building C object CMakeFiles/rrolf-server.dir/Server.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```
Khởi động lại tiến trình server với binary mới:
```bash
root        1263 92.3  3.8 761288 232128 ?       R    10:20   0:00 ./rrolf-server
[vh|1|default||1234]: lws_socket_bind: source ads 0.0.0.0
connected to api server
tick took 26974 microseconds
```

### B. Biên dịch Client WebAssembly (Emscripten):
```bash
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"
[  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/QuestTracker.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Mobile.c.obj
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### C. Cập nhật Cache-Buster:
Trong [index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html), đã nâng phiên bản lên `?v=20261019101500` để đảm bảo mọi trình duyệt tự động nạp bundle code mới mà không bị dính bộ nhớ đệm (cache).

---

## 3. Danh Sách Tệp Đã Sửa Đổi

1. [RenderWitchNPC.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderWitchNPC.h): Sửa toạ độ phù thuỷ thành 41,984 và 74,752 (khớp điểm spawn 80x80).
2. [Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c): Bổ sung lệnh chat `/witch` và `/tp witch` để dịch chuyển tức thì.
3. [Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c): Xoá nút `🎃 Halloween` ở thanh biome lobby; mở rộng bán kính tương tác click với phù thuỷ lên 280px.
4. [PotionBuffDisplay.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/PotionBuffDisplay.c): Căn giữa modal uống thuốc, bo góc 5%, thêm nút đóng `[X]` kiểu Settings panel.
5. [WitchDialogue.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/WitchDialogue.c): Đổi viền bo góc sang 5% (16px) và đổi nút đóng sang chuẩn Settings panel.
6. [WitchCrafting.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/WitchCrafting.c): Đổi viền bo góc sang 5% (15px) và đổi nút đóng sang chuẩn Settings panel.
7. [QuestTracker.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/QuestTracker.c): Đổi viền bo góc bảng xác nhận huỷ quest sang 5% (8px).
8. [Inventory.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/Inventory.c): Vẽ ô thuốc dùng chung background và badge petal, bổ sung nút chuyển tab `>` và `<` bên cạnh tiêu đề.
9. [index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html): Nâng cache-buster lên `20261019101500`.
