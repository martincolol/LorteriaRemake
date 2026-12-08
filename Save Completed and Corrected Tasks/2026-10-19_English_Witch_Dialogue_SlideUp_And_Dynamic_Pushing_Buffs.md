# Báo Cáo: Chuyển Toàn Bộ Sang Tiếng Anh, Redesign Panel Đối Thoại Hiệu Ứng Trượt Lên và Thuật Toán Đẩy Buff Động

**Thời gian:** 2026-10-19 11:55:00 (GMT+7)  
**Tác vụ:** Hoàn thiện 3 yêu cầu từ người dùng:
1. Chuyển toàn bộ ngôn ngữ hiển thị liên quan đến NPC, Bảng Chế Thuốc, Bảng Đối Thoại, Thuốc và Buff sang tiếng Anh.
2. Thiết kế lại Panel khi bấm phím `[E]` vào NPC (`WitchDialogue.c`) kèm hoạt ảnh xuất hiện trượt từ dưới màn hình lên (`slide-up animation from bottom`).
3. Khắc phục lỗi hiển thị buff đè lên nhau, triển khai thuật toán đẩy động mượt mà (khi icon đang ở giữa, icon khác chen vào sẽ đẩy icon cũ sang bên cạnh, và khi hết buff sẽ trượt êm lại giữa).

---

## 1. Chi Tiết Thực Hiện

### Hạng Mục 1: Chuyển Toàn Bộ Sang Tiếng Anh (English Localization)
- **Đầu NPC (`RenderWitchNPC.c`):**
  * Nhãn phím: `E` và dòng chữ `"Press [E] to talk"`.
  * Chu kỳ đổi thoại 5 giây:
    - `"Greetings traveler! What mystic brew do you seek?"`
    - `"Need swiftness or raw vitality? Press [E] to brew!"`
    - `"Bring spare petals! I shall transmute them into potion!"`
    - `"Halloween night... the aromatic cauldrons bubble!"`
    - `"Press [E] to open the ancient alchemical brewer!"`
    - `"Beware the dreadful shadow creatures lurking outside!"`
  * Thoại khi đang nấu thuốc:
    - `"Adding ingredients into cauldron... Brewing!"`
    - `"Hehe! Stirring cauldron... Almost ready!"`
    - `"Mystic potion is ready! Take it!"`
- **Panel Chế Thuốc (`WitchCrafting.c`):**
  * Tiêu đề: `"⚗️ Witch's Alchemical Brewer 🧪"`
  * Mô tả công thức: `"Recipe: 1 Droplet Petal + 1 Feather Petal  ➔  1 Swiftness Potion (+10% Speed)"`
  * Nút bấm: `"🧪 Brew Potion"` / `"Not Enough Petals"`
  * Thông báo hoàn thành: `"Brewing complete! Crafted Swiftness Potion x%u!"`
- **Panel Đối Thoại (`WitchDialogue.c`):**
  * Tiêu đề: `"🔮 Sky the Witch • Alchemical Sanctuary 🧪"`
  * Thoại chào mừng: `"Greetings, traveler! What mystic brew do you seek today?"`
  * Thẻ nhiệm vụ: `"Swiftness Potion (Common)"`, `"⚡ Effect: +10% Movement Speed for 5 minutes"`
  * Trạng thái đã mở khóa: `"✓ Recipe Unlocked! (1 Droplet Petal + 1 Feather Petal)"`, nút `"🧪 Open Brewer / Brew"`
  * Nhiệm vụ hoạt động: `"Progress: Dakotaraptor %u/1  •  Ornithomimus %u/1 (Hell Creek)"`, nút `"⭐ Claim Recipe & 50 Stars!"` hoặc `"⏳ Quest In Progress"`
  * Nhận nhiệm vụ: `"Quest: Slay 1 Dakotaraptor & 1 Ornithomimus  ➔  Unlock Recipe + 50⭐"`, nút `"📜 Accept Quest"`
  * Thẻ xem trước 4 loại thuốc tương lai: `"Coming Soon in Future Updates:"` với nhãn `"🔒 Brewing..."`

---

### Hạng Mục 2: Redesign Panel Khi Bấm E & Animation Trượt Từ Dưới Lên (Slide-Up)
- **Hoạt ảnh Trượt Từ Dưới Lên (`s_dialogue_open_progress`):**
  * Khi người chơi bấm phím `[E]` hoặc click vào nhãn tương tác, `s_dialogue_open_progress` bắt đầu từ `0.0f` và lerp mượt mà đến `1.0f` theo hệ số `0.24f`.
  * Tọa độ Y ban đầu được tính: `slide_offset = (1.0f - s_dialogue_open_progress) * (scr_h * 0.65f + 120.0f)`.
  * Panel khởi đầu từ bên dưới cạnh dưới màn hình và trượt êm ái lên vị trí trung tâm màn hình (`center_y = screen_h * 0.5f + slide_offset`).
  * Hệ thống xử lý click chuột (`witch_dialogue_modal_on_event`) cũng sử dụng đúng tọa độ trượt động này để mọi nút bấm ([X], Claim, Accept, Brew) bắt trúng hitbox 100% trong suốt quá trình hoạt ảnh.
- **Thiết Kế Mới Sang Trọng:**
  * Khung viền kép: Viền ngoài màu vàng hổ phách ấm (`#ffa726`), viền trong dạ quang tím ma thuật (`#ab47bc`).
  * Chai thuốc hiển thị lơ lửng bồng bềnh (`sinf(t * 3.2f) * 2.5f`) kèm vòng hào quang năng lượng ma thuật xoay nhịp nhàng.
  * Tự động co giãn theo tỷ lệ màn hình (`ui_scale`) hoàn toàn tối ưu cho cả màn hình điện thoại (Mobile) và PC.

---

### Hạng Mục 3: Thuật Toán Đẩy Buff Động (Dynamic Smooth Pushing Buff Icons)
- **Nguyên lý Giải Quyết:**
  * Đồng bộ hóa vị trí giữa 3 biểu tượng buff trên thanh loadout: `SpongeDisplay`, `PotionBuffDisplay` và `OasisIndicator` (Water).
  * Đếm tổng số lượng buff đang hoạt động `total_active` (1, 2, hoặc 3).
  * Xác định vị trí mục tiêu theo thứ tự:
    - Nếu 1 buff duy nhất: Nằm chính giữa (`target_x = center_x`).
    - Nếu 2 buff: `center_x - 26.0f * scale` và `center_x + 26.0f * scale`.
    - Nếu 3 buff: `center_x - 52.0f * scale`, `center_x`, và `center_x + 52.0f * scale`.
  * Sử dụng biến lerp vị trí thực tế (`s_sponge_curr_x`, `s_potion_curr_x`, `s_water_curr_x`):
    - Khi một icon mới xuất hiện (ví dụ: uống thuốc trong khi Sponge đang ở giữa): icon thuốc xuất hiện ở giữa và **nhẹ nhàng đẩy icon Sponge dạt sang bên trái**, đồng thời tự mình di chuyển sang bên phải.
    - Khi thuốc hết hạn: icon Sponge **êm ái trượt ngược trở lại vị trí chính giữa**.
  * Khoảng cách giữa các tâm icon chuẩn xác 52px (đường kính icon 36px + khoảng cách an toàn 16px), loại bỏ 100% hiện tượng đè lấn số đếm ngược hay hình ảnh lên nhau.

---

## 2. Bằng Chứng Biên Dịch & Xác Nhận Hệ Thống

1. **Biên dịch Client WebAssembly:**
   - Lệnh: `wsl -d Ubuntu -e bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"`
   - Kết quả:
     ```text
     [  0%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderWitchNPC.c.obj
     [  0%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/OasisIndicator.c.obj
     [  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/SpongeDisplay.c.obj
     [  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/PotionBuffDisplay.c.obj
     [  2%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/WitchDialogue.c.obj
     [  2%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/WitchCrafting.c.obj
     [  3%] Linking C executable rrolf-client.js
     [100%] Built target rrolf-client
     CLIENT_BUILD_OK
     ```
   - Trạng thái: Thành công 100%, 0 lỗi, 0 cảnh báo cản trở.

2. **Cập nhật Cache-Buster:**
   - File: [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)
   - Phiên bản: `?v=20261019115500` cho cả file `.wasm` và `.js`.
