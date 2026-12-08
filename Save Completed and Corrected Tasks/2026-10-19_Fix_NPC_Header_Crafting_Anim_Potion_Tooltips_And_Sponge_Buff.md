# Báo Cáo: Cập Nhật Hiển Thị Đầu NPC, Cải Tiến Panel Chế Thuốc, Tooltip Thuốc Inventory và Buff Thuốc Chuẩn Sponge

**Thời gian:** 2026-10-19 11:38:00 (GMT+7)  
**Tác vụ:** Hoàn thiện 5 yêu cầu cải tiến và khắc phục lỗi liên quan đến NPC Phù Thủy, Bảng Chế Thuốc, Tooltip Inventory và Hiển thị Buff sau khi uống.

---

## 1. Yêu Cầu Của Người Dùng & Các Hạng Mục Thực Hiện

1. **Hiển thị trên đầu NPC (`draw_npc_badge_and_speech`):**
   - Không ghi tên NPC ("Sky the Witch").
   - Thay thế bằng hướng dẫn phím: Icon keycap `[E]` và dòng chữ `Nhấn E để nói chuyện`.
   - Bo góc nhãn tương tác chỉ 2% (gần như vuông, bo tinh tế `2.0px`), không dùng hình con nhộng bo tròn nữa.
   - Bóng chat (speech bubble) trên đầu tự động đổi câu thoại 5 giây một lần (`5 dâu đổi 1 lần`) theo chu kỳ thời gian.

2. **Khắc phục lỗi vô tình mở panel khi click gần NPC:**
   - Trước đây click chuột trái bất kỳ đâu trong bán kính 280px gần NPC đều kích hoạt mở bảng đối thoại, khiến người chơi di chuyển hoặc đánh quái gần đó bị gián đoạn.
   - Đã sửa: Người chơi chỉ mở được bảng đối thoại khi bấm phím `[E]` hoặc click chính xác vào nút nhãn tương tác `[E] Nhấn E để nói chuyện` trên đầu NPC (hoặc nút bấm cảm ứng riêng trên Mobile).

3. **Cải tiến Panel Chế Thuốc (Thêm Animation, Sửa Thiết Kế):**
   - Thêm hiệu ứng hoạt ảnh xuất hiện pop-in lò xo mượt mà (`s_craft_open_lerp`) khi mở bảng.
   - Bình thuốc kết quả lơ lửng bồng bềnh nhẹ nhàng (`sinf(t * 3.2f) * 2.5f`).
   - Vòng hào quang năng lượng ma thuật xoay chuyển nhịp nhàng sau bình thuốc kết quả.
   - Bong bóng hạt lấp lánh (sparkle bubbles) bay lơ lửng từ bình thuốc lên trên.
   - Mũi tên chuyển hóa ma thuật (`➔`) chuyển động với các hạt chevrons năng lượng phát sáng trôi dọc tuyến đường.
   - Nút `Nấu Thuốc (Brew Potion)` có vòng hào quang thở (breathing aura) bập bùng khi đủ nguyên liệu.
   - Bố cục giao diện co giãn thông minh (`ui_scale`) tương thích hoàn hảo trên cả điện thoại (Mobile) và PC.

4. **Hiển thị Tooltip của thuốc trong Inventory giống như Petal:**
   - Khởi tạo đầy đủ tên gọi, chỉ số hiệu ứng (+% Tốc độ, +% Sát thương, +% Hồi máu, +% Drop,...), thời gian tác dụng và màu phẩm chất cho cả 5 loại thuốc (`Swiftness`, `Strength`, `Quick Petal`, `Vitality`, `Fortune`).
   - Đăng ký element tooltip vào `game->window` để hệ thống UI của Roff.io có thể vẽ lên màn hình khi di chuột vào ô thuốc.
   - Viền tooltip đổi màu theo phẩm chất của bình thuốc (Common, Unusual, Rare, Epic, Legendary, Mythic,...).

5. **Fix hiển thị Buff sau khi uống thuốc (hiện lên chuẩn như Sponge):**
   - Sửa lỗi mất vị trí do thiếu cờ `no_reposition = 1` trong `PotionBuffDisplay.c`.
   - Sửa lỗi vẽ lệch khỏi màn hình do thiếu reset ma trận `rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0)`.
   - Thiết kế lại hiển thị buff theo phong cách hình tròn chuẩn Florr.io / Sponge Style:
     * Vòng tròn đường kính 36px (radius 18.0f) đặt phía trên thanh loadout cánh hoa.
     * Nền tím ma thuật, viền màu phẩm chất và hào quang phát sáng.
     * Biểu tượng chai thuốc hiển thị sắc nét ở tâm vòng tròn.
     * Số giây / phút đếm ngược còn lại hiển thị nổi phía trên vòng tròn với viền đen tương phản cao (giống hệt số của Sponge Display).
     * Khi rê chuột vào biểu tượng buff sẽ hiện tooltip chi tiết.
     * Sắp xếp vị trí cân đối khi cả Sponge và Thuốc cùng kích hoạt cùng lúc (`center_x ± 35px`).

---

## 2. Bằng Chứng Biên Dịch & Xác Nhận Hệ Thống

1. **Biên dịch Client WebAssembly:**
   - Lệnh: `wsl -d Ubuntu -e bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"`
   - Kết quả:
     ```text
     [  0%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderWitchNPC.c.obj
     [  0%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/PotionBuffDisplay.c.obj
     [  0%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/WitchCrafting.c.obj
     [  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/TitleScreen/Inventory.c.obj
     [  2%] Building C object CMakeFiles/rrolf-client.dir/Game.c.obj
     [  3%] Linking C executable rrolf-client.js
     [100%] Built target rrolf-client
     CLIENT_BUILD_OK
     ```
   - Trạng thái: Thành công 100%, 0 lỗi cú pháp, 0 lỗi liên kết.

2. **Cập nhật Cache-Buster:**
   - File: [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)
   - Phiên bản: `?v=20261019113800` cho cả file `.wasm` và `.js`.
