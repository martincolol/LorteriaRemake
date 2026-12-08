# Báo Cáo Hoàn Thành: Full Render Mẫu 1 (Khu Vực NPC Phù Thủy Flora) & Cải Tiến Giao Diện Hội Thoại Dưới Cùng

**Ngày thực hiện:** 19/10/2026  
**Dự án:** Roff.io (biggRoff.ioV2)  
**Tập tin chỉnh sửa & biên dịch:**
- [Client/Renderer/RenderWitchNPC.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderWitchNPC.c)
- [Client/Ui/InGame/WitchDialogue.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/WitchDialogue.c)
- [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)

---

## I. Yêu Cầu Của Người Dùng & Phân Tích
1. **Full Render Mẫu 1:**
   - Dịch chuyển và hiện thực hóa 100% đồ họa vector từ Mẫu 1 (`drawCauldronTransmuter` / HTML mockup `Khu Vực NPC Phù Thủy Flora - Halloween Petal Transmuter (Florr.io Style)`) sang mã nguồn C thuần WebAssembly trong `RenderWitchNPC.c`.
   - Các phân hệ:
     - Dây leo gai máu viền kép (Double-Stroke Blood Vines) bò quanh gốc cây và tường nhà.
     - Nguyên liệu độc dược nổi & bốc khói: Mắt quỷ (Spooky Eyeball) gân đỏ con ngươi tím, nấm độc tím phát quang hạt bào tử xanh neon, khúc xương hai đầu chìm nổi.
     - Bí ngô Halloween chuẩn 1:1 từ `Pumpkin.c` (Mob 51) với 3 múi, mắt tam giác, mũi, và nụ cười ziczac ma quái treo lủng lẳng đung đưa theo gió.
     - Cây khô cổ thụ 2 bên nhà với mạng nhện tơ kéo ngang và dây leo gai máu bám cành.
     - Căn nhà phù thủy khổng lồ 3.0x: nền móng đá hộc, tường gỗ có giằng chữ X, cửa vòm gỗ sồi bản lề sắt tay nắm vàng, 2 cửa sổ Gothic ấm áp có nan hoa, tầng 2 nhô ra (jettying overhang), ống khói vẹo vọ bốc khói tím & xanh lục, mái nhọn uốn lượn có chóp cầu thiên thể và cửa sổ tròn áp mái, bí ngô đặt trước hiên và chổi bay tựa vách.
     - Khuôn viên sân lát 13 viên đá tảng 3D và pháp trận ma thuật 2 vòng phát sáng xoay 6 ký tự cổ rune.
     - Nội thất: Hàng rào nhọn, 2 đuốc tím ngọn lửa 3 tầng chập chờn bốc tàn tro, biển hiệu vạc ma thuật có sao, bàn độc dược với bình cổ Ruby Flask, quả cầu độc dược Violet Potion Orb, sách thần chú mở trang, và nấm độc.
     - Phù thủy Sky the Witch đứng sau vạc: áo choàng tím, cài áo vàng, đầu Flower vàng hồng má hây hây, mắt dõi theo muôi khuấy, nón chóp nhọn uốn lượn có ruy băng và khóa vàng.
     - Vạc đồng ma thuật: 5 viên đá kê bếp, củi bắt chéo, ngọn lửa trại 3 tầng bùng cháy khi nấu, 4 đốm tàn lửa bay lơ lửng, quai vạc dây leo gai quấn, nước độc xanh lục xoáy tím, muôi gỗ có đôi bàn tay vàng của hoa khuấy nhịp nhàng, bọt khí nổi vỡ tung, và giọt nước độc tràn mép vạc.
     - Bảng tên NPC `[NPC] Sky the Witch` và bong bóng lời thoại động phù hợp với từng trạng thái (nghỉ ngơi, pha chế, hoàn thành).

2. **Cải tiến UI Hội Thoại & Bảng Chế Tác:**
   - Căn giữa hoàn toàn và tự động co giãn (`ui_scale`) thích ứng mọi màn hình từ PC đến Mobile.
   - Khi bấm **[ 🧪 Brew ]**: Bảng chế tác trượt mượt mà xuống dưới màn hình (`s_brewing_slide_down`) để người chơi chiêm ngưỡng trọn vẹn cảnh phù thủy khuấy vạc, lửa bùng lên và lọ thuốc bay lên khi nấu xong. Sau khi hoàn thành, bảng tự động trượt ngược trở lại vị trí trung tâm.
   - Khung hội thoại của phù thủy được đặt trang trọng ở **DƯỚI CÙNG** của bảng, hiển thị Avatar phù thủy chân thực cùng lời thoại sống động phản hồi theo mọi thao tác (chọn thẻ thuốc, đổi số lượng, nấu thành công, thiếu cánh hoa, v.v.).
   - Khi di chuột vào bất kỳ nút bấm hoặc thẻ thuốc nào (Tabs, 1x/5x/10x/MAX, Brew, Close, Slots) đều có hiệu ứng phát sáng viền và nền (`Hover Glow`), đồng thời đổi con trỏ chuột sang `pointer`.
   - Các cánh hoa trong ô nguyên liệu được vẽ bằng hàm đồ họa vector thuần túy `rr_renderer_draw_static_petal(r, id, 0, 0)` với đường cong bezier, tuyệt đối không dùng icon ảnh cắt.

---

## II. Các Công Việc Đã Thực Hiện

### 1. Hiện Thực Hóa 100% Vector C Trong `RenderWitchNPC.c`
- Triển khai đầy đủ các hàm thành phần:
  - `stroke_blood_vine_path`, `draw_blood_vine_thorn`, `draw_blood_vine_leaf`
  - `draw_spooky_eyeball`, `draw_toxic_mushroom`, `draw_floating_bone`
  - `draw_game_pumpkin_mob` (Chuẩn Mob 51 Halloween)
  - `draw_dead_tree` (2 lớp thân gỗ, mạng nhện, lồng đèn bí ngô đung đưa)
  - `draw_witch_cottage` (Nhà phù thủy khổng lồ 3.0x với đầy đủ ống khói khói tím/xanh, cửa sổ gothic, chổi bay, dây gai)
  - `draw_witch_courtyard` (Sân 13 viên đá và pháp trận ma thuật xoay rune)
  - `draw_witch_props_and_furniture` (Hàng rào nhọn, đuốc tím 3 tầng lửa, biển hiệu vạc ma thuật, bàn độc dược, sách phép)
  - `draw_witch_flower` (Phù thủy Flower sau vạc)
  - `draw_cauldron_transmuter` (Vạc ma thuật, lửa trại, nước độc xoáy tím, muôi gỗ, bọt khí, tàn lửa bay)
  - `draw_npc_badge_and_speech` (Bảng tên và bong bóng hội thoại động)

### 2. Tái Cấu Trúc Toàn Diện Giao Diện Trong `WitchDialogue.c`
- **Khung hội thoại ở dưới cùng:** Đặt tại tọa độ `half_h - 96.0f` đến `half_h - 10.0f` với khung nền Obsidian viền vàng ấm áp `#d4af37`, avatar phù thủy mini vẽ vector đầy đủ mũ nhọn chóp uốn, má hồng, mắt lấp lánh, nụ cười và áo choàng tím. Lời thoại tự động phân dòng thẩm mỹ không bị tràn.
- **Trượt xuống khi nấu & trượt lên khi xong:**
  - Tích hợp biến trạng thái nội suy mượt mà `s_brewing_slide_down`.
  - Khi `game->witch_cauldron_anim.active == 1`: bảng trượt xuống biến mất khỏi màn hình để người chơi xem hoạt cảnh khuấy vạc ngoài thế giới thực.
  - Khi thời gian nấu kết thúc (sau 2.8s): hoạt cảnh hoàn tất, bảng trượt êm ái lên lại trung tâm, kèm lời chúc mừng của phù thủy.
- **Vẽ Cánh Hoa Vector Nguyên Bản:**
  - Cả 2 ô nguyên liệu Slot 1 và Slot 2 đều dùng `rr_renderer_draw_static_petal(r, id, 0, 0)` với cờ vẽ vector nguyên gốc, thể hiện chính xác cánh hoa Droplet, Feather, Stinger, Rock, Lightning, Leaf, Azalea, Cactus, Moon, Seed.
- **Tương Tác & Hiệu Ứng Rực Rỡ Khi Di Chuột (Hover Glow):**
  - Tab thuốc: Viền sáng rực vàng ấm, nền chuyển tím sáng, con trỏ pointer.
  - Ô cánh hoa: Viền phát sáng xanh cyan `#40c4ff`, hào quang bao quanh.
  - Nút nhân (1x, 5x, 10x, MAX): Viền trắng tinh khôi, hào quang mở rộng, nền nổi bật.
  - Nút Nấu (Brew): Hào quang ánh sáng xanh lá/tím chuyển động nhịp nhàng, viền trắng sắc nét.
  - Nút Đóng (X): Hào quang đỏ rực, nền đỏ cảnh báo.
- **Tương thích mọi kích thước màn hình (Rule 3):**
  - Áp dụng công thức căn chỉnh tự động:
    ```c
    float base_w = 490.0f;
    float base_h = 420.0f;
    float ui_scale = fminf(1.0f, fminf((scr_w - 20.0f) / base_w, (scr_h - 20.0f) / base_h));
    if (ui_scale < 0.55f) ui_scale = 0.55f;
    ```
  - Căn chính xác tâm màn hình ở cả điện thoại và máy tính.

### 3. Biên Dịch & Cập Nhật Cache-Buster
- Chạy lệnh `./build_client.sh` trong môi trường WSL Ubuntu. Kết quả: **`CLIENT_BUILD_OK` (Mã thoát 0)**.
- Cập nhật phiên bản cache-buster trong `Client/public/index.html` thành `?v=20261019184000` cho cả `rrolf-client.wasm` và `rrolf-client.js`.

---

## III. Tuân Thủ Quy Định Của Người Dùng (User Rules)
1. **Rule 1 (Báo cáo đầy đủ kèm bằng chứng vào Save Completed and Corrected Tasks):** Đã tạo báo cáo chi tiết này.
2. **Rule 2 (Không test game nếu không yêu cầu):** Không mở trình duyệt hay chạy công cụ test game.
3. **Rule 3 (Tự căn chỉnh UI phù hợp mọi màn hình kể cả điện thoại):** Đã tích hợp hệ số co giãn thích ứng `ui_scale` linh hoạt dựa trên kích thước khung nhìn thực tế.
