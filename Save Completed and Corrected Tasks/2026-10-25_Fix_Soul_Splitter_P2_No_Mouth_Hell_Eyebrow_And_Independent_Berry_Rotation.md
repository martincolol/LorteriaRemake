# Báo Cáo: Sửa Soul Splitter P2 Không Có Miệng, Xử Lý Triệt Để Mảnh Nhọn Bị Lộ Khi Tấn Công, Đồng Bộ Màu Mảnh Nhọn Ở Dạng Hell Và Tách Biệt Hoàn Toàn Tốc Độ Quay Petal Berry Giữa Hai Nửa

**Ngày thực hiện:** 25/10/2026  
**Mục tiêu nhiệm vụ:**
1. **Xóa bỏ hoàn toàn miệng của nửa thứ 2 (P2 / Mảnh phải):** Nửa P2 chỉ có mắt phải, tuyệt đối không có miệng.
2. **Khắc phục triệt để mấu nhọn màu vàng bị lòi ra ở chế độ tấn công trên cả 2 mảnh:** Khi vào trạng thái tấn công (`flower->lerp_mouth <= 8`), mấu tam giác lông mày/mí mắt che chém chéo mắt bị lộ ra ngoài rìa cắt (P2 bị nhọn ra phía trái, P1 bị nhọn ra phía phải).
3. **Đồng bộ màu mấu mí mắt/lông mày ở dạng Hell:** Ở dạng Hell (`is_hell`), màu của mấu mí mắt phải chuyển thành màu đỏ thẫm của thân Hell (`0xffAD1617`), thay vì vàng (`0xffffe763`) trên cả bông hoa nguyên vẹn lẫn hai nửa hoa.
4. **Tách biệt hoàn toàn tốc độ quay Petal giữa hai mảnh khi dùng Petal Berry:** Đảm bảo khi một nửa trang bị Berry (hoặc Mimic sao chép Berry), tốc độ quay của nửa đó tăng độc lập và không làm ảnh hưởng đến nửa còn lại.

---

## 1. Phân Tích Nguyên Nhân Gốc Rễ (Root Cause)

### A. Miệng trên nửa P2 (`split_part == 2`)
- Trong [Client/Renderer/RenderFlower.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderFlower.c), nhánh `split_part == 2` vẫn còn giữ đoạn vẽ miệng:
  ```c
  rr_renderer_begin_path(renderer);
  rr_renderer_move_to(renderer, -6, 10);
  rr_renderer_quadratic_curve_to(renderer, 0, flower->lerp_mouth, 6, 10);
  rr_renderer_stroke(renderer);
  ```
- Khi tấn công, `lerp_mouth` co lại làm nét vẽ miệng cong vồng lên ngay sát đường nứt của mảnh P2, gây dị hình.

### B. Mảnh nhọn màu vàng bị lòi ra ngoài ở chế độ tấn công trên cả 2 mảnh
- Cơ chế tạo biểu cảm tức giận (angry eyes) của Florr/Roff sử dụng một tam giác cùng màu thân (`0xffffe763`) đè lên phần trên của hai mắt:
  ```c
  rr_renderer_move_to(renderer, -12, 0);
  rr_renderer_line_to(renderer, 12, 0);
  rr_renderer_line_to(renderer, 0, 6);
  rr_renderer_line_to(renderer, -12, 0);
  ```
- Tam giác này kéo dài từ `x = -12` đến `x = +12`:
  - Trên **Part 1 (Mảnh trái)**: Thân Part 1 bị cắt đứt ở bên phải (chỉ có mắt trái ở `x = -7`). Đỉnh `(12, 0)` đâm xuyên qua đường nứt sang bên phải vào khoảng không!
  - Trên **Part 2 (Mảnh phải)**: Thân Part 2 bị cắt đứt ở bên trái (chỉ có mắt phải ở `x = +7`). Đỉnh `(-12, 0)` đâm xuyên qua đường nứt sang bên trái vào khoảng không tạo thành chiếc mỏ nhọn màu vàng chĩa sang P1 (đúng như trong ảnh chụp màn hình của User).
- Tam giác này trước đó chưa hề được cắt (`clip`) theo đường bao thân của từng nửa mảnh!

### C. Màu của mấu mí mắt ở dạng Hell
- Trong [Client/Renderer/RenderFlower.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderFlower.c):
  - Nhánh hoa nguyên vẹn (Full Flower, dòng 265) bị hardcode màu vàng `0xffffe763`, khiến hoa dạng Hell khi tấn công bị một vệt vàng kỳ dị trên trán đỏ.
  - Các nhánh split cần dùng chung biến động `uint32_t body_fill = is_hell ? 0xffAD1617 : 0xffffe763;`.

### D. Tốc độ quay Petal giữa hai mảnh vẫn giống nhau khi dùng Petal Berry
- Trong [Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c):
  - Hàm `system_flower_petal_movement_logic` dựa vào `rr_simulation_get_relations(simulation, id)->owner` để xác định chủ nhân cánh hoa.
  - Khi relations owner trả về hoa gốc hoặc quan hệ cha con chưa kịp cập nhật, `owner_hash == player_info->sub_flower_id` trả về `false`, khiến `base_rot` fallback về `player_info->global_rotation` cho cả 2 nửa!
  - Do đó, cả hai nửa hoa đều bay theo góc quay của nửa chính P1, khiến tốc độ quay của P2 bị đồng bộ theo P1.
  - Ngoài ra, việc sao chép Berry bằng Mimic chưa được phân giải trong vòng lặp tính `to_rotate` và chưa phân giải trên UI Loadout / Game.c.

---

## 2. Các Thay Đổi Kỹ Thuật Đã Triển Khai

### 1. Sửa Render Nửa Hoa Trong [Client/Renderer/RenderFlower.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderFlower.c)
- **Tạo biến màu đồng bộ:**
  ```c
  uint32_t body_fill = is_hell ? 0xffAD1617 : 0xffffe763;
  uint32_t body_stroke = is_hell ? 0xff8B1312 : 0xffcfbb50;
  rr_renderer_set_stroke(renderer, body_stroke);
  rr_renderer_set_fill(renderer, body_fill);
  ```
- **Xóa miệng P2:** Nhánh `split_part == 2` đã loại bỏ hoàn toàn các câu lệnh vẽ miệng.
- **Xử lý mấu nhọn cho Part 1 (`split_part == 1`):**
  - Thực hiện cắt xén (`clip`) chính xác theo viền thân Part 1 (`angBot` đến `angTop`, `v1x, v1y`, `v2x, v2y`).
  - Chỉ vẽ nửa tam giác mí mắt bên trái (`x <= 0`): `move_to(-12, 0) -> line_to(0, 0) -> line_to(0, 6) -> line_to(-12, 0)`.
  - Tô bằng `body_fill` (đỏ ở Hell, vàng ở Normal).
- **Xử lý mấu nhọn cho Part 2 (`split_part == 2`):**
  - Thực hiện cắt xén (`clip`) chính xác theo viền thân Part 2 (`angTop` đến `angBot`, `v2x, v2y`, `v1x, v1y`).
  - Chỉ vẽ nửa tam giác mí mắt bên phải (`x >= 0`): `move_to(0, 0) -> line_to(12, 0) -> line_to(0, 6) -> line_to(0, 0)`.
  - Không còn đỉnh `(-12, 0)` -> **Mấu nhọn chĩa sang trái hoàn toàn biến mất 100%!**
- **Sửa Full Flower (`split_part == 0`):**
  - Đổi màu tô tam giác mí mắt từ hardcode `0xffffe763` sang `body_fill`, đảm bảo hoa Hell dạng nguyên vẹn cũng có mí mắt đỏ thẫm chuẩn màu.

### 2. Tách Biệt Độc Lập Góc Quay Petal Trong [Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c)
- Cập nhật hàm `system_flower_petal_movement_logic` nhận trực tiếp tham số `uint8_t is_sub`:
  - Khi gọi từ vòng lặp Part 1 (`slots`): truyền `is_sub = 0`.
  - Khi gọi từ vòng lặp Part 2 (`sub_slots`): truyền `is_sub = 1`.
  - Bên trong hàm:
    - Nếu `is_sub`: `owner_hash = sub_flower_id`, `flower_physical = get_physical(sub_flower_id)`, `effective_input = sub_input`, `base_rot = sub_global_rotation`.
    - Nếu `!is_sub`: `owner_hash = flower_id`, `flower_physical = get_physical(flower_id)`, `effective_input = input`, `base_rot = global_rotation`.
  - Loại bỏ hoàn toàn sự phụ thuộc vào việc tìm ngược relations owner, đảm bảo 100% cánh hoa P2 quay theo `sub_global_rotation` quanh P2, và P1 quay theo `global_rotation` quanh P1.
- Thêm cơ chế nhận diện Mimic sao chép Berry và Droplet cho cả `slots` và `sub_slots` để cộng chính xác `to_rotate` và `sub_to_rotate`.
- Đẩy logic quét `has_soul_splitter` lên trước tính toán góc quay, đảm bảo `soul_splitter_active` luôn kích hoạt đúng tick đầu tiên.

### 3. Đồng Bộ Tốc Độ Berry và Mimic Trên Client UI Trong [Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c) & [Client/Ui/InGame/Loadout.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/Loadout.c)
- Thêm thuật toán quét ngược Mimic sao chép Berry cho cả `slots` và `sub_slots` khi tính `berry_bonus` và `sub_berry_bonus`.
- Đảm bảo widget vòng xoay tốc độ nhỏ hiển thị độc lập góc xoay `cur_widget_angle` và nhân số tốc độ `total_speed` tương ứng khi người chơi chọn giữa P1 và P2.

### 4. Cache-Busting
- Đã nâng phiên bản cache buster trong [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html) và [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) lên `v=20261025175500`.

---

## 3. Bằng Chứng Biên Dịch (Compilation Evidence)

### Server Build:
```bash
wsl bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_server.sh"
```
**Kết quả:**
```
[  2%] Building C object CMakeFiles/rrolf-server.dir/System/PetalBehavior.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
Exit code: 0
```

### Client Build:
```bash
wsl bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"
```
**Kết quả:**
```
[  1%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderFlower.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/Loadout.c.obj
[  2%] Building C object CMakeFiles/rrolf-client.dir/Game.c.obj
[  3%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
Exit code: 0
```

---

## 4. Tuân Thủ Quy Định (Rule Adherence)
- **Quy tắc 1:** Đã tạo file báo cáo đầy đủ, rõ ràng và có bằng chứng biên dịch trong thư mục `Save Completed and Corrected Tasks/`.
- **Quy tắc 2:** Tuyệt đối không mở trình duyệt hoặc test game khi chưa có yêu cầu từ user.
- **Quy tắc 3:** Giữ nguyên tính năng responsive và căn chỉnh giao diện tự động trên mọi kích cỡ màn hình / điện thoại.
- **Quy tắc 4:** Bám sát từng yêu cầu trong prompt của user không bỏ sót.
