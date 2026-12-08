# Báo Cáo Kỹ Thuật: Loại Bỏ Nhiệm Vụ Cho Tài Khoản Dev & Chuẩn Hóa Luồng Nhận/Làm Nhiệm Vụ (Quest Flow)

**Ngày thực hiện:** 20/10/2026  
**Dự án:** Roff.io (biggRoff.ioV2)  
**Trạng thái:** ✅ Đã hoàn thành, biên dịch Client WebAssembly thành công (`CLIENT_BUILD_OK`) và đã cập nhật phiên bản Cache-Buster.

---

## 1. Yêu Cầu Của Người Dùng
1. **Tài khoản Dev không phải làm nhiệm vụ:**
   - Tài khoản Dev (`is_dev = 1`, ví dụ nhân vật `Lortus`) phải được tự động mở khóa 100% công thức của toàn bộ 6 loại thuốc trên toàn bộ 7 cấp độ hiếm (Common -> Ultra).
   - Tài khoản Dev không bao giờ hiển thị Quest Tracker trên màn hình (`quest_tracker_should_show` trả về `0`).
   - Trong giao diện Xưởng Phù Thủy (Witch Workshop), tài khoản Dev luôn hiển thị trực tiếp nút `🧪 Brew`, không bị chặn bởi `📜 Accept Quest` hay `⏳ Quest In Progress`.
   - Bất kỳ dữ liệu quest cũ nào còn sót trong `localStorage` sẽ tự động bị xóa sạch khi tài khoản Dev đăng nhập.

2. **Chuẩn hóa luồng nhận và làm nhiệm vụ (Quest Flow):**
   - **Chỉ khi bấm nhận nhiệm vụ mới bắt đầu làm nhiệm vụ:** Khi người chơi chưa nhận quest, không hiển thị tracker và không tự kích hoạt quest ngầm.
   - **Xóa bỏ dứt điểm quest lỗi từ phiên bản cũ (v5):** Trong phiên bản cũ, mục tiêu Dakotaraptor bị gán nhầm 100 con và cờ `completed` bị bật sẵn = 1 trong localStorage, dẫn tới việc chưa hoàn thành đã hiện *"✨ Completed! Talk to Sky to Claim!"*.
   - **Đánh giá hoàn thành chính xác 100%:** Cờ `completed` chỉ được bật lên `1` khi VÀ CHỈ KHI CẢ HAI mục tiêu quái vật đạt đủ số lượng (`mob1_kills >= mob1_req && mob2_kills >= mob2_req`). Nếu chưa đủ, `completed` bắt buộc phải bằng `0`.
   - **Công thức yêu cầu số lượng quái vật theo độ hiếm:**
     - Common: 3 con Mob 1 & 3 con Mob 2.
     - Higher tiers: `req = 3 + rarity` của đúng bậc hiếm đó.
   - **Hỗ trợ chuyển đổi nhiệm vụ (`📜 Switch Quest`):** Nếu đang nhận dở quest của thuốc/rarity này mà chọn thuốc/rarity khác, nút bấm hiển thị `📜 Switch Quest` để người chơi chuyển đổi sang quest mới một cách minh bạch.

---

## 2. Chi Tiết Các Tệp Đã Sửa Đổi

### 2.1. [Client/Ui/InGame/QuestTracker.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/QuestTracker.c)
- **Bỏ qua hoàn toàn đối với Dev:**
  ```c
  static uint8_t quest_tracker_should_show(struct rr_ui_element *this, struct rr_game *game)
  {
      (void)this;
      if (game->is_dev)
          return 0; // Tài khoản Dev không bao giờ hiển thị Quest Tracker
      ...
  }
  ```
- **Xóa sạch quest còn sót trong animation nếu là Dev:**
  ```c
  if (game->is_dev)
  {
      if (game->potion_quest.active_quest_id > 0)
          memset(&game->potion_quest, 0, sizeof(game->potion_quest));
      return;
  }
  ```
- **Sửa triệt để logic kiểm tra `completed`:**
  - Đảm bảo nếu chưa đủ điều kiện thì `completed` bắt buộc gán `0` (trước đây thiếu nhánh `else` khiến `completed` giữ nguyên `1` nếu đã bị bật trước đó).
  - Tự động chuẩn hóa `mob1_req` và `mob2_req` theo công thức `3 + q_rarity`.

### 2.2. [Client/Ui/InGame/WitchDialogue.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/WitchDialogue.c)
- **Tài khoản Dev luôn mở khóa toàn bộ:**
  - `uint8_t unlocked = (game->is_dev) ? 1 : game->potion_recipe_unlocked[selected_recipe_id][selected_rarity];`
  - Áp dụng đồng bộ cả ở khâu vẽ nút hành động lẫn khâu xử lý sự kiện click chuột.
  - Khi Dev truy cập, tự động xóa sạch `potion_quest` tồn đọng.
- **Nút hành động thông minh cho người chơi thường:**
  - Nếu đã có nhiệm vụ khác đang kích hoạt: Nút hiển thị `📜 Switch Quest (Unlock [Rarity] [Tên Thuốc])`.
  - Nếu chưa có nhiệm vụ: Nút hiển thị `📜 Accept Quest (Unlock [Rarity] [Tên Thuốc])`.
  - Nếu đã nhận nhiệm vụ này: Nút hiển thị tiến độ thời gian thực `⏳ Quest: [Mob 1] X/Y • [Mob 2] X/Y`.
  - Nếu đã hoàn thành: Nút hiển thị `⭐ Claim [Rarity] Recipe & +[Stars]!`.

### 2.3. [Client/Storage.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Storage.c)
- **Loại bỏ hoàn toàn việc nạp quest lỗi từ dữ liệu cũ `rrolf_potions_v5`:**
  - Khi người chơi có save file cũ `v5`, chỉ giữ lại số lượng bình thuốc và công thức đã mở khóa, đồng thời gán `memset(&this->potion_quest, 0, sizeof(this->potion_quest))` để xóa dứt điểm quest 100 Dakotaraptor cũ.
- **Vệ sinh dữ liệu (Sanitization) khi nạp `rrolf_potions_v6`:**
  - Nếu là tài khoản Dev (`this->is_dev`), xóa sạch `potion_quest`.
  - Nếu `mob1_req` hoặc `mob2_req` sai lệch với `3 + target_rarity`, tự động sửa lại về đúng `3 + target_rarity`.
  - Tính toán lại `completed` dựa trên số lượng giết thực tế so với yêu cầu.

### 2.4. [Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c)
- Trong gói tin `rr_clientbound_squad_dump`, ngay khi nhận cờ `this->is_dev = 1`:
  - Cấp 1000 bình cho mọi ô thuốc.
  - Mở khóa toàn bộ 6 loại thuốc trên 7 cấp độ hiếm.
  - Tự động xóa `potion_quest` và ghi xuống LocalStorage để dọn dẹp bộ nhớ đệm trình duyệt.

### 2.5. [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)
- Cập nhật chuỗi Cache-Buster sang `v=20261020091000` cho cả `rrolf-client.js` và `rrolf-client.wasm` để trình duyệt của người dùng luôn tải phiên bản mã mới nhất mà không bị lưu cache cũ.

---

## 3. Bằng Chứng Biên Dịch & Xác Thực Hệ Thống

1. **Biên dịch WebAssembly:**
   - Script `./build_client.sh` thực thi thành công:
     ```text
     [100%] Built target rrolf-client
     CLIENT_BUILD_OK
     ```
   - Tệp nhị phân được tạo mới:
     ```text
     -rwxrwxrwx 1 root root   19423 Oct 20 09:11 Client/public/rrolf-client.js
     -rwxrwxrwx 1 root root 2336880 Oct 20 09:11 Client/public/rrolf-client.wasm
     ```

2. **Dịch vụ mạng đang chạy nền:**
   - Web Server: Port 8080 (`HTTP 200 OK`).
   - Game Server: Port 1234 & Master Server: Port 55554.
   - Tailscale Funnel: `https://lorteria.tail94d283.ts.net/` trỏ trực tiếp đến web server.
