# Báo Cáo: Đồng Bộ 100% Vị Trí Bàn Rèn, Hộp Thoại NPC Và Hiệu Ứng Craft Theo File Gốc Prototype

- **Thời gian thực hiện:** 26/10/2026 11:27:00 (GMT+7)
- **Mục tiêu:** 
  1. Đối chiếu và đồng bộ chuẩn xác 100% vị trí bàn đe rèn (Altar / Anvil) theo file gốc prototype HTML (`florr.io — Khu NPC Forge`).
  2. Khôi phục hộp thoại NPC chuẩn (`drawNPCDialogBox`) với tiêu đề "Forger" và câu thoại tiếng Việt: `"Ta rèn 5 Petal thành 1 Petal mạnh hơn!"`.
  3. Đặt nhãn tên `"Forger [NPC]"` tại đúng tọa độ `npc_y + 64.0f` (`y = -54.0f`) giữa NPC và bàn rèn.
  4. Hoàn thiện hiệu ứng rèn 3 giây (Craft 3s): 5 cánh hoa rời khe, xoay gia tốc bậc ba `omega = 1.2 + 16*u^2` với motion blur trails, xoáy vào tâm, búa giáng và nhả Petal Omega, shockwave, floating text.

---

## 1. Nguyên nhân sai lệch trước đây
1. **Sai lệch vị trí bàn rèn (`anvil_y`):**
   - Trong file gốc prototype HTML:
     - Tâm bối cảnh: `(cx, cy)`
     - NPC Forge: `npcY = cy - 118 * z`
     - Bàn đe rèn trung tâm: `anvilY = cy + 38 * z`
     - Khoảng cách giữa NPC và bàn rèn: `38 - (-118) = 156`.
   - Trước đó trong [Client/Renderer/RenderForgeNPC.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderForgeNPC.c):
     - Code vô tình gán `float anvil_y = 156.0f;` (lấy nhầm khoảng cách tương đối làm tọa độ tuyệt đối).
     - Hậu quả: Bàn rèn bị đẩy tụt xuống dưới 118 pixel, lệch hoàn toàn khỏi vòng đá lát thềm (`ring_cy = 32.0f`), cách quá xa NPC và làm tay búa Mjolnir với quá dài.
2. **Khung thoại và nhãn tên NPC chưa đồng bộ:**
   - Trong prototype HTML:
     - Nhãn `Forger [NPC]` nằm tại `npcY + 64` (`y = -54.0f`), thoáng đãng ở vị trí 12 giờ của vòng rèn (vốn không có khe cắm).
     - Hộp thoại phía trên `npcY - 60` (`y = -178.0f`) là khung thoại chuẩn kích thước 276x54px, viền trắng bạc `#E0E0E0`, nền tối mờ `rgba(28, 28, 28, 0.90)`, với mũi nhọn chỉ xuống đỉnh đầu NPC, gồm 2 dòng:
       - Dòng 1: `Forger` (màu xám bạc `#CCCCCC`)
       - Dòng 2: `Ta rèn 5 Petal thành 1 Petal mạnh hơn!` (màu trắng `#FFFFFF`)
   - Trước đó trong C code đang vẽ bong bóng thoại tiếng Anh ngẫu nhiên ("The anvil is ready...").

---

## 2. Các chỉnh sửa chi tiết đã thực hiện

### A. Chỉnh sửa [Client/Renderer/RenderForgeNPC.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderForgeNPC.c)
1. **Đưa `anvil_y` về đúng vị trí chuẩn:**
   ```c
   // 6. Bàn đe rèn trung tâm & 5 khe Petal (Altar & Anvil) — Đúng 100% vị trí cy + 38.0f trong file gốc
   float anvil_y = 38.0f;
   draw_detailed_forge_altar_and_anvil(r, 0, anvil_y, 1.25f, time_sec, game);

   // Dây leo bò quanh thềm bàn đe (chuẩn vị trí theo bàn đe)
   draw_vine_segment(r, -110, anvil_y + 80, -40, anvil_y + 115, 4.5f, 21, time_sec, z);
   draw_vine_segment(r,   40, anvil_y + 115, 110, anvil_y + 80, 4.5f, 22, time_sec, z);
   ```
2. **Chuẩn hóa tầm với búa Mjolnir (`tgt_x`, `tgt_y`):**
   ```c
   float s_npc = 46.0f / 25.0f;
   float tgt_x = 30.0f * hammer_slide;
   float tgt_y = (anvil_y - npc_y) / s_npc; // (38 - (-118)) / s_npc = 156 / s_npc!
   ```
   - Trong quá trình rèn 3s: tay giơ cao, run nhẹ và giáng búa xuống đúng mặt đe tại `tgt_y`.
   - Khi rèn xong: đầu búa trượt sang phải 30 đơn vị (`hammer_slide = 1.0f`) để lộ rõ Petal Omega thành phẩm.
3. **Cài đặt hàm `draw_florr_text` và `draw_npc_dialog_box` chuẩn 100% HTML:**
   - Hàm `draw_florr_text`: Sử dụng `rr_renderer_stroke_text` với viền `#141414` và `rr_renderer_fill_text` tạo hiệu ứng chữ nổi 3D đặc trưng florr.io.
   - Hàm `draw_npc_dialog_box`:
     - Khung bo góc 10px, kích thước 276x54px, mỏ nhọn chỉ xuống đỉnh đầu NPC.
     - Dòng 1: `Forger` (14px, #CCCCCC).
     - Dòng 2: `Ta rèn 5 Petal thành 1 Petal mạnh hơn!` (13px, #FFFFFF).
     - Tích hợp thêm nút `[E] Press [E] to Forge` khi người chơi tiến lại gần tương tác.
4. **Vẽ nhãn tên NPC chuẩn:**
   - `draw_florr_text(r, "Forger [NPC]", 0, npc_y + 64.0f, 14.5f, 0xffe0e0e0, 4.0f);` đặt tại `y = -54.0f`.
5. **Đồng bộ 5 cánh hoa và hiệu ứng Craft 3s:**
   - Khi ở trạng thái nghỉ (`!craft_active`): 5 khe cắm hiển thị cánh hoa được chọn (hoặc 5 cánh hoa nguyên tố `snowflake, fireball, lightning, rock, iris` nếu chưa chọn).
   - Khi rèn (`craft_active`): 5 cánh hoa rời khe, xoay quanh lõi lò với vận tốc góc tăng dần theo bậc ba (`omega = 1.2 + 16 * u^2`), có vệt mờ motion blur (ghost trails) khi `omega > 5`, xoáy vào tâm ở giây thứ 2.35s - 3.0s, chớp sáng trắng ở lõi tại 2.6s.
   - Khi hoàn thành: Búa giáng xuống, tạo sóng xung kích (Shockwave) lan tỏa bán kính 135px, bung cánh hoa Omega tại tâm đe với hiệu ứng `easeOutBack`, và dòng chữ nổi `"RÈN THÀNH CÔNG! +1 PETAL OMEGA"`.

### B. Cập nhật Cache-Buster trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)
- Nâng phiên bản cache-buster lên `?v=forge_20261026_03` cho cả file `.wasm` và `.js` để trình duyệt tải trực tiếp bản mới.

---

## 3. Bằng chứng biên dịch & trạng thái hệ thống
- **Biên dịch Client WebAssembly:**
  `./build_client.sh` $\rightarrow$ `[100%] Built target rrolf-client` $\rightarrow$ `CLIENT_BUILD_OK`.
- **Trạng thái cổng dịch vụ mạng (WSL2):**
  - Cổng 8080: Web HTTP Server (Python3) $\rightarrow$ `LISTEN`
  - Cổng 1234: Game Server Websocket (`rrolf-server`) $\rightarrow$ `LISTEN`
  - Cổng 55554: MasterServer API (Node.js) $\rightarrow$ `LISTEN`
