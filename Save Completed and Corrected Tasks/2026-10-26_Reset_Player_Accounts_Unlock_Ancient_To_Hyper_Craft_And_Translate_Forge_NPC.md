# Báo Cáo: Reset Toàn Bộ Tài Khoản Người Chơi (Trừ Dev), Mở Khóa Craft Ancient Lên Hyper Và Dịch Tiếng Anh Forge NPC

## 1. Yêu Cầu Của Người Dùng
1. Reset toàn bộ dữ liệu của tất cả người chơi về trạng thái khởi đầu game, ngoại trừ tài khoản của dev.
2. Sửa lại Craft Panel cho phép craft Petal Ancient lên bậc Hyper.
3. Sửa lại NPC Forge khi craft thành công hiển thị câu tiếng Anh cho bất kỳ câu nào còn tiếng Việt.

---

## 2. Chi Tiết Thực Hiện

### 2.1. Reset Database Tài Khoản Người Chơi ([MasterServer/database.json](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/database.json))
- **Sao lưu an toàn**: Tự động tạo bản backup `database_backup_1793027971809.json` trước khi ghi đè.
- **Giữ nguyên 3 tài khoản Developer**:
  - `299604d8-a1c8-4b0c-ab61-e3d14f64fda8` (Tài khoản dev chính `Lordtus`)
  - `ceef3ac7-9f3a-4840-b3fe-72d16510bc3c` (Tài khoản dev phụ)
  - `4f97f2dc-c351-4b17-8744-7c0fc6494261` (Tài khoản dev test)
- **Reset 220 tài khoản người chơi khác về ban đầu**:
  - `xp = 0`
  - `petals = { "1:0": 5 }` (5 Petal Basic cấp Common mặc định)
  - `failed_crafts = {}`
  - `mob_gallery = {}`
  - `checkpoint = 0`, `highest_wave = [1, 1, 1, 1]`, `record_wave = [0, 0, 0, 0, 0]`
  - `daily_streak = 0`, `daily_last_claim = 0`, `drop_buff_mult = 1`
  - `loadout = 24 slot trống`
  - Giữ lại thông tin tài khoản (username, password, pin, discord_id) để người chơi vẫn có thể đăng nhập bình thường.

### 2.2. Cho Phép Craft Petal Ancient Lên Hyper
1. **Client UI ([Client/Ui/TitleScreen/Crafting.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/Crafting.c))**:
   - `crafting_rarity_unlocked`: Nâng giới hạn kiểm tra từ `rarity <= rr_rarity_id_exotic` lên `rarity <= rr_rarity_id_ancient`.
   - `can_autocraft`: Mở rộng vòng lặp autocraft tới `rarity <= rr_rarity_id_ancient`.
2. **Server Logic ([Server/Client.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Client.c))**:
   - Trong `rr_server_client_craft_petal`: Cho phép nhận đầu vào tới `rarity <= rr_rarity_id_ancient`. Khi craft thành công, kết quả ra `rarity + 1 == rr_rarity_id_hyper` (Hyper).
   - Tự động phát thông báo global và gửi Discord Webhook tới kênh `⌈craft-log⌋` khi craft ra Petal Hyper.
3. **Cấu hình tỷ lệ craft ([Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c))**:
   - Cập nhật `RR_BASE_CRAFT_CHANCES` tại index 7 (Ancient -> Hyper) từ `0.0` thành `0.0025` (0.25% tỷ lệ cơ bản, tương ứng ~1/400 lần ghép).

### 2.3. Dịch Text NPC Forge Khi Craft Thành Công ([Client/Renderer/RenderForgeNPC.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderForgeNPC.c))
- Sửa câu text tiếng Việt trên đầu khi hoàn tất hoạt ảnh rèn:
  - Cũ: `"RÈN THÀNH CÔNG! +1 PETAL OMEGA"`
  - Mới: `"FORGED SUCCESSFULLY! +1 OMEGA PETAL"`

---

## 3. Bằng Chứng Thực Tế & Kiểm Tra (Evidence & Verification)

1. **Biên dịch Server & Client**:
   ```text
   [build_server.sh] Built target rrolf-server -> SERVER_BUILD_OK
   [build_client.sh] Built target rrolf-client -> CLIENT_BUILD_OK
   ```
2. **Kết quả Reset Database**:
   ```text
   Backup saved to /mnt/d/Roff.io/biggRoff.ioV2/MasterServer/database_backup_1793027971809.json
   Preserving DEV account: 299604d8-a1c8-4b0c-ab61-e3d14f64fda8 (Lordtus)
   Preserving DEV account: ceef3ac7-9f3a-4840-b3fe-72d16510bc3c
   Preserving DEV account: 4f97f2dc-c351-4b17-8744-7c0fc6494261
   Database reset complete!
   - Dev accounts preserved: 3
   - Player accounts reset to starter: 220
   ```
3. **Kiểm tra trạng thái các cổng mạng**:
   ```text
   LISTEN 0 4096  0.0.0.0:1234   (rrolf-server)
   LISTEN 0 5     0.0.0.0:8080   (web server)
   LISTEN 0 511         *:55554  (MasterServer)
   ```
   MasterServer nhận kết nối từ game server: `[game connect]: 100`.
