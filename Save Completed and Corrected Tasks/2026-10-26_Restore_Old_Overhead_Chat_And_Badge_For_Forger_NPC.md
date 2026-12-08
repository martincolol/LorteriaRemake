# Báo Cáo: Khôi Phục Hệ Thống Bong Bóng Chat & Bảng Tên Gốc Của Forger NPC

- **Thời gian thực hiện:** 26/10/2026 11:37:30 (GMT+7)
- **Yêu cầu của người dùng:** "dùng chat cũ của npc đi"
- **Mục tiêu:** 
  1. Khôi phục lại toàn bộ hệ thống bong bóng chat động (Overhead chat speech bubble) bằng tiếng Anh của NPC Hephaestus (Forger) tuân thủ đúng Rule 5 (Text game luôn bằng tiếng Anh, không icon emoji).
  2. Khôi phục bảng tên huy hiệu `Forger` và nút tương tác `[E] Press [E] to Forge` khi người chơi đứng gần.
  3. Duy trì vị trí bàn rèn chuẩn `anvil_y = 38.0f` và toàn bộ hiệu ứng rèn 3s đã hoàn thành ở bước trước.

---

## 1. Nội dung thay đổi trong [Client/Renderer/RenderForgeNPC.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderForgeNPC.c)

- **Khôi phục hàm `draw_forger_badge_and_speech`:**
  1. **Bảng tên / Nút tương tác:**
     - Khi đứng xa: Hiển thị huy hiệu `Forger` (màu `#E0E0E0`, nền tối viền `#555555`).
     - Khi đứng gần: Tự động mở rộng thành phím `[E]` màu trắng nổi bật kèm nhãn `Press [E] to Forge`.
  2. **Bong bóng thoại tự động (Overhead Chat Bubble):**
     - Luôn hiển thị tiếng Anh (Rule 5).
     - Tự động ngắt 2 dòng mượt mà nếu độ dài > 38 ký tự, tự co giãn chiều rộng và chiều cao bubble ôm sát chữ, có drop shadow và mũi nhọn hướng về đỉnh đầu NPC.
     - **Lời thoại xoay tua mỗi 6 giây:**
       - Chu kỳ 0: `"The anvil is ready! Bring me 5 Hyper petals and I shall forge 1 Omega petal!"`
       - Chu kỳ 1: `"Omega power has limits: you can only forge up to 2 Omega petals of each type."`
       - Chu kỳ 2: `"The Hell Creek furnace burns bright. Mjolnir will temper your ultimate strength."`
       - Chu kỳ 3: `"Fossils, bones, or raw ore... in my hands, raw elements become legendary."`
       - Chu kỳ 4: `"Step close and press [E] to open the Omega Petal Forge!"`
       - Khi đang rèn (`craft_active`): `"Tempering the elements with Mjolnir... Hold steady!"`

- **Cập nhật hàm `render_forge_npc_zone`:**
  - Gọi lại `draw_forger_badge_and_speech(r, time_sec, craft_active, near_player)` thay cho khung thoại tĩnh.

---

## 2. Biên dịch & Cache-Buster
- Biên dịch Client WebAssembly: `./build_client.sh` $\rightarrow$ `[100%] Built target rrolf-client` $\rightarrow$ `CLIENT_BUILD_OK`.
- Cập nhật cache-buster trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) lên `?v=forge_20261026_04`.
- Dịch vụ HTTP Web 8080 và Game Server 1234 vẫn đang hoạt động ổn định.
