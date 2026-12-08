# Báo Cáo Sửa Lỗi Căn Giữa Modal Phù Thủy, Phóng To Nhà NPC 3x, Thêm Tooltip Potion Và Cấp Full 1000 Thuốc Cho Acc Dev

**Ngày thực hiện:** 19/10/2026  
**Trạng thái:** Hoàn thành xuất sắc, đã biên dịch Server & Client WebAssembly thành công, Supervisor tự động cập nhật binary.

---

## 1. Mục Tiêu & Yêu Cầu Của Người Dùng
1. **Sửa lỗi panel khi nói chuyện với phù thủy bị đẩy vào góc phải dưới:**
   - Panel đối thoại (`Sky the Witch`) và panel chế tạo thuốc (`Brew Swiftness Potion`) bị dạt xuống góc dưới bên phải màn hình thay vì nằm chính giữa.
2. **Nhà NPC to gấp 3 lần:**
   - Ngôi nhà phù thủy cổ quái và hàng cây khô ma quái phía sau vạc được phóng to gấp 3 lần (3.0x scale), tạo hậu cảnh hùng vĩ, khổng lồ.
3. **Hiện Tooltip thông tin khi di chuột vào Potion trong Inventory:**
   - Khi hover chuột vào ô thuốc ở mục Inventory tab Potions, hiển thị bảng Tooltip chi tiết (Tên thuốc, Số lượng `x1000`, Độ hiếm, Chỉ số hiệu ứng, Thời gian tác dụng, Gợi ý click để uống).
4. **Acc Dev luôn có full 1000 bình thuốc mỗi loại:**
   - Tài khoản Dev luôn được tự động cấp đầy 1000 bình cho tất cả các loại thuốc và mọi độ hiếm, mở khóa toàn bộ công thức chế tạo, và khi uống không bị tụt khỏi 1000.

---

## 2. Nguyên Nhân Kỹ Thuật & Giải Pháp

### A. Lỗi Panel Bị Đẩy Vào Góc Phải Dưới
* **Nguyên nhân gốc:**
  - Trong kiến trúc UI của Roff.io (`Client/Ui/Element.c`), trước khi gọi hàm `this->on_render(this, game)`, hàm `rr_ui_render_element` đã thực hiện phép tịnh tiến ma trận render tới vị trí `(this->abs_x, this->abs_y)` (vốn là tâm màn hình `r->width * 0.5f, r->height * 0.5f`).
  - Trong `Client/Ui/InGame/WitchDialogue.c` và `Client/Ui/InGame/WitchCrafting.c`, hàm `on_render` lại tiếp tục gọi `rr_renderer_translate(r, this->abs_x, this->abs_y)` mà **không** reset ma trận transform về ma trận đơn vị (`rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0)`).
  - Kết quả: Tọa độ X và Y bị cộng dồn 2 lần (`2 * abs_x = r->width`, `2 * abs_y = r->height`), khiến góc trên-trái của panel bị đẩy thẳng tới góc dưới-phải của màn hình!
* **Khắc phục:**
  - Trong cả `WitchDialogue.c` và `WitchCrafting.c`:
    1. Reset transform về ma trận đơn vị bằng `rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0)`.
    2. Tịnh tiến tới tâm màn hình `rr_renderer_translate(r, (float)r->width * 0.5f, (float)r->height * 0.5f)`.
    3. Scale chuẩn theo tỉ lệ `scale * ui_scale` (tự động co giãn theo mọi kích thước màn hình và mobile).
    4. Trong các hàm bắt sự kiện `on_event`, tính toán tọa độ chuột tương đối chuẩn xác:
       ```c
       float center_x = (float)game->renderer->width * 0.5f;
       float center_y = (float)game->renderer->height * 0.5f;
       float eff_scale = scale * ui_scale;
       float rel_x = (mouse_x - center_x) / eff_scale;
       float rel_y = (mouse_y - center_y) / eff_scale;
       ```

---

### B. Phóng To Nhà NPC Gấp 3 Lần (3.0x Scale)
* **Vị trí chỉnh sửa:**
  - `Client/Renderer/RenderWitchNPC.c`: Trong hàm `render_witch_npc_zone`, bọc các lệnh vẽ `draw_dead_tree` và `draw_witch_cottage` trong một context state được scale 3.0x và neo tại chân móng nhà `y = 68.0f`:
    ```c
    struct rr_renderer_context_state house_st;
    rr_renderer_context_state_init(r, &house_st);
    rr_renderer_translate(r, 0.0f, 68.0f);
    rr_renderer_scale(r, 3.0f);
    rr_renderer_translate(r, 0.0f, -68.0f);

    draw_dead_tree(r, -380, 68, 0, sway);
    draw_dead_tree(r, 380, 68, 1, sway);
    draw_witch_cottage(r, time_sec);

    rr_renderer_context_state_free(r, &house_st);
    ```
  - `Client/Renderer/RenderArena.c`: Mở rộng bán kính culling cho khu vực NPC từ `1200.0f` lên `2500.0f` để khi người chơi di chuyển tới gần, ngôi nhà khổng lồ không bị cắt xén ở mép màn hình.

---

### C. Tooltip Cho Potion Khi Di Chuột (Hover)
* **Vị trí chỉnh sửa:**
  - `Client/Ui/TitleScreen/Inventory.c`:
    - Tạo mảng cache tooltip thuốc `s_potion_tooltips[6][rr_rarity_id_max]`.
    - Tạo hàm `potion_tooltip_init(id, rarity)` sử dụng hệ thống `rr_ui_tooltip_container_init()` chuẩn của game:
      + Tên thuốc (e.g. *Swiftness Potion*) cỡ chữ 22 màu trắng.
      + Số lượng động `x1000` (đồng bộ qua hàm `get_potion_tooltip_count`).
      + Nhãn độ hiếm tương ứng với màu độ hiếm chuẩn của game.
      + Dòng chỉ số hiệu ứng: `+10% Movement Speed` (màu xanh lá nổi bật `#81c784`).
      + Dòng thời gian tác dụng: `Duration: 5m 00s` (+30s cho mỗi cấp độ hiếm).
      + Gợi ý tương tác: `Click to drink potion` màu vàng kim `#ffffca28`.
      + Khung bo nền tím sẫm kính mờ viền hổ phách `#ffffa726`.
    - Trong `potion_button_on_event`: Khi chuột hover trên ô thuốc, gọi `rr_ui_set_tooltip_metadata` và `rr_ui_render_tooltip_above(this, tip, game)` kèm đổi con trỏ thành bàn tay (`game->cursor = rr_game_cursor_pointer`).

---

### D. Acc Dev Luôn Có Full 1000 Thuốc Mỗi Loại
* **Vị trí chỉnh sửa:**
  1. `Client/Game.c`: Ngay khi nhận gói tin `rr_clientbound_squad_dump` từ Server có cờ `this->is_dev = 1`, tự động lấp đầy:
     ```c
     if (this->is_dev)
     {
         for (uint8_t pid = 1; pid < 6; ++pid)
             for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
             {
                 if (this->potion_inventory[pid][r] < 1000)
                     this->potion_inventory[pid][r] = 1000;
                 this->potion_recipe_unlocked[pid][r] = 1;
             }
     }
     ```
  2. `Client/Ui/TitleScreen/Inventory.c`: Trong `potion_button_should_show`, nếu `game->is_dev` là 1, tự động duy trì 1000 bình cho mọi ô thuốc và mở khóa công thức.
  3. `Client/Ui/InGame/PotionBuffDisplay.c`: Khi người chơi uống thuốc, nếu là tài khoản Dev (`game->is_dev`), số lượng thuốc được giữ nguyên ở mức 1000.
  4. `Client/Ui/InGame/Chat.c` & `Server/Server.c`: Bổ sung gợi ý lệnh và xử lý lệnh `/allpotion` và `/potion` cho Dev để nạp đầy 1000 bình thuốc bất cứ lúc nào.

---

## 3. Danh Sách File Đã Chỉnh Sửa
| File | Nội dung thay đổi |
| :--- | :--- |
| [Client/Ui/InGame/WitchDialogue.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/WitchDialogue.c) | Reset transform về identity và căn panel vào tâm màn hình; sửa tính toán tọa độ click/hover theo tâm màn hình. |
| [Client/Ui/InGame/WitchCrafting.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/WitchCrafting.c) | Reset transform về identity và căn panel chế tạo vào tâm màn hình; sửa tính toán tọa độ click/hover theo tâm màn hình. |
| [Client/Renderer/RenderWitchNPC.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderWitchNPC.c) | Phóng to ngôi nhà phù thủy và cây khô 3x lần (`scale 3.0f`) xung quanh chân móng. |
| [Client/Renderer/RenderArena.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderArena.c) | Tăng bán kính culling khu vực NPC từ 1200 lên 2500 để hiển thị trọn vẹn ngôi nhà to 3x. |
| [Client/Ui/TitleScreen/Inventory.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/Inventory.c) | Thêm tooltip thông tin thuốc khi hover và kiểm tra cấp 1000 bình thuốc cho tài khoản Dev. |
| [Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c) | Tự động cấp 1000 bình mỗi loại thuốc và mở khóa công thức khi nhận trạng thái `is_dev`. |
| [Client/Ui/InGame/PotionBuffDisplay.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/PotionBuffDisplay.c) | Giữ nguyên 1000 bình thuốc cho Dev khi uống thuốc. |
| [Client/Ui/InGame/Chat.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/Chat.c) | Thêm gợi ý lệnh và xử lý lệnh `/allpotion` nạp đầy 1000 thuốc cho Dev. |
| [Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c) | Thêm lệnh server `/allpotion` cho Dev. |
| [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) | Tăng version cache-buster lên `?v=20261019110500`. |

---

## 4. Bằng Chứng Biên Dịch & Triển Khai
- **Server Build:**
  ```text
  [  2%] Building C object CMakeFiles/rrolf-server.dir/Server.c.obj
  [  4%] Linking C executable rrolf-server
  [100%] Built target rrolf-server
  SERVER_BUILD_OK
  ```
  Quá trình `rrolf-server` mới đã tự động khởi động (PID: 1362).
- **Client Build:**
  ```text
  [  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/TitleScreen/Inventory.c.obj
  [  2%] Linking C executable rrolf-client.js
  [100%] Built target rrolf-client
  CLIENT_BUILD_OK
  ```
  WebAssembly `rrolf-client.wasm` và `rrolf-client.js` đã được copy thành công vào thư mục `Client/public/`.
