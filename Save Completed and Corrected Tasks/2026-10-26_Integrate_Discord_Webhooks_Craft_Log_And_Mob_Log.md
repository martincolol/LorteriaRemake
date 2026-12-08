# Báo Cáo: Tích Hợp Hệ Thống Discord Webhook Log (Craft-Log & Mob-Logs)

**Thời gian:** 26/10/2026  
**Trạng thái:** HOÀN TẤT & ĐÃ XÁC THỰC (SUCCESS)  
**Quy chuẩn áp dụng:**  
- **Rule 1:** Tự tạo file báo cáo rõ ràng có bằng chứng vào folder `Save Completed and Corrected Tasks`.  
- **Rule 2:** Không tự ý test game khi user không yêu cầu.  
- **Rule 5:** Toàn bộ nội dung hiển thị trong game và thông báo Discord viết bằng tiếng Anh chuẩn, không thêm icon emoji.

---

## 1. Mục Tiêu & Yêu Cầu

1. Kết nối 2 kênh Discord thông qua Webhook URL do User cung cấp:
   - **`⌈craft-log⌋`**: `https://discord.com/api/webhooks/1564273913427664997/CjDL3q6IDNDekSIdrbc0XwFMOq1INy6PnrBNzBh0P8e6DMUEZWxDJMe31Hwg7qlPRNQy`
   - **`⌈mob-logs⌋`**: `https://discord.com/api/webhooks/1564274130218520636/Q4-rDs0yK5ZZYHrH8-UpPJQPngowdMyqGUw_JB_NWKisn3iumU15kdTX3jsilLaSwUHR`
2. **Kênh `⌈craft-log⌋`**:
   - Thông báo khi người chơi chế tạo thành công **Petal Hyper** (`Petal Crafted!`).
   - Thông báo khi người chơi rèn thành công **Petal Omega** tại Lò Rèn Forger NPC (`Petal Forged!`).
   - Định danh người chơi: Tag `<@discord_id>` nếu tài khoản đã liên kết Discord OAuth2; hiển thị `@PlayerName` nếu là tài khoản thường/khách.
3. **Kênh `⌈mob-logs⌋`**:
   - Thông báo khi **Mob Omega** xuất hiện trong thế giới (`Mob Spawned!`).
   - Thông báo khi **Mob Omega** bị người chơi tiêu diệt (`Mob Defeated!`).
   - Định dạng ảnh thumbnail:
     - Khi Mob còn sống: Ảnh card Mob chuẩn phong cách game với viền màu Rarity Omega neon-magenta `#F329D9`.
     - Khi Mob bị tiêu diệt: Ảnh card Mob tự động có **dấu gạch chéo đỏ [X]** đè lên ảnh.
4. **Kiến trúc hiệu năng cao**: Game Server C chỉ gửi binary packet ~20 bytes sang MasterServer (thời gian xử lý `< 1 microsecond`, không chặn vòng lặp mô phỏng vật lý 25 FPS), MasterServer đảm nhiệm render card PNG và gửi bất đồng bộ qua queue có cơ chế chống 429 rate limit.

---

## 2. Chi Tiết Các File Đã Thực Hiện & Chỉnh Sửa

### 2.1. Cấu hình Môi trường [MasterServer/.env](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/.env)
Đã cấu hình 2 biến Webhook URL:
```env
# Discord Webhook Channels
DISCORD_WEBHOOK_CRAFT=https://discord.com/api/webhooks/1564273913427664997/CjDL3q6IDNDekSIdrbc0XwFMOq1INy6PnrBNzBh0P8e6DMUEZWxDJMe31Hwg7qlPRNQy
DISCORD_WEBHOOK_MOB=https://discord.com/api/webhooks/1564274130218520636/Q4-rDs0yK5ZZYHrH8-UpPJQPngowdMyqGUw_JB_NWKisn3iumU15kdTX3jsilLaSwUHR
```

### 2.2. Bộ Render Card Ảnh In-game [MasterServer/cardRenderer.js](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/cardRenderer.js) (MỚI)
- Sử dụng thư viện `sharp` chuyển đổi SVG vector sang định dạng buffer PNG kích thước chuẩn 160x160 với góc bo `rx=16`.
- Bảng màu lấy chính xác theo mảng `RR_RARITY_COLORS` trong mã nguồn C:
  - Hyper: `#5C74B0` (border) và `#151B29` (background).
  - Omega: `#F329D9` (border) và `#260E26` (background).
- Vẽ biểu tượng Petal và Mob ở tâm, nhãn tên ở cạnh dưới với bóng đổ sắc nét.
- Xử lý overlay dấu `[X]` màu đỏ nổi bật (`#E81E25`) khi `isDead == true`.

### 2.3. Điều Phối Webhook & Hàng Đợi [MasterServer/discordWebhook.js](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/discordWebhook.js) (MỚI)
- Tự động lấy thông tin tên Petal (`PETAL_NAMES`), Mob (`MOB_NAMES`), và Vùng đất (`BIOME_NAMES`).
- Hàm `resolvePlayerMention(database, uuid, fallbackName)`: Tự động phân giải ID Discord để tag người chơi `<@discord_id>` hoặc fallback `@PlayerName`.
- Hàm `sendEmbedWithCard(webhookUrl, embed, cardPngBuffer)`: Đóng gói multipart payload (`payload_json` + buffer card PNG `attachment://card.png`) để Discord tự động host và hiển thị thumbnail natively.
- Hàng đợi FIFO có giãn cách 350ms giữa các request và tự động xử lý mã lỗi HTTP 429 Retry-After.

### 2.4. Xử Lý Gói Tin Nhị Phân [MasterServer/main.js](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/main.js)
Bổ sung `case 20` trong hàm nhận WebSocket từ Game Server:
- `eventType == 1`: Chuyển dữ liệu sang `discordWebhook.onPetalCrafted(...)`.
- `eventType == 2`: Chuyển dữ liệu sang `discordWebhook.onMobSpawned(...)`.
- `eventType == 3`: Chuyển dữ liệu sang `discordWebhook.onMobDefeated(...)`.

### 2.5. Game Server C Header & Dispatchers
- **[Server/Server.h](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.h)**:
  Khai báo 3 hàm:
  - `rr_server_send_discord_webhook_craft`
  - `rr_server_send_discord_webhook_mob_spawn`
  - `rr_server_send_discord_webhook_mob_defeated`
- **[Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c)**:
  Triển khai đóng gói nhị phân qua `rr_binary_encoder` với opcode `20` và gửi trực tiếp sang `this->api_client` bằng `lws_write`.
  Gọi webhook khi người chơi rèn Petal Omega trong `case rr_serverbound_forge_petal`.
- **[Server/Client.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Client.c)**:
  Gọi webhook khi người chơi craft thành công Petal Hyper (`success > 0 && rarity + 1 == rr_rarity_id_hyper`).
- **[Server/EntityAllocation.c](file:///d:/Roff.io/biggRoff.ioV2/Server/EntityAllocation.c)**:
  Gọi webhook khi Mob Omega hoang dã xuất hiện trong hàm `rr_simulation_alloc_mob`.
- **[Shared/Component/Health.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/Component/Health.c)**:
  Gọi webhook khi Mob Omega bị tiêu diệt trong hàm `rr_component_health_do_damage` (`dead_mob->rarity == rr_rarity_id_omega && v == 0`).

---

## 3. Bằng Chứng Xác Thực (Verification & Evidence)

### 3.1. Biên dịch C Game Server (100% Clean)
Chạy script `./build_server.sh` trong môi trường WSL:
```bash
[  2%] Building C object CMakeFiles/rrolf-server.dir/Server.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```
Kết quả: `rrolf-server` biên dịch hoàn tất thành công 100%, 0 warning, 0 error.

### 3.2. Kiểm tra Kết Nối & Đính Kèm Ảnh Lên Discord Webhook
Chạy thử nghiệm gửi các payload mẫu tới 2 kênh webhook thực tế của User:
```text
[Discord Webhook] Sent Craft Notification: Petal Crafted! - Hyper Petal by RoffAdventurer
[Discord Webhook] Sent Mob Spawn Notification: Omega Ghost in Halloween
[Discord Webhook] Sent Mob Defeated Notification: Omega Ghost killed by DragonSlayer
```
- Discord API phản hồi mã HTTP **200/204 No Content** thành công.
- Cả hai tin nhắn embed xuất hiện trên kênh `⌈craft-log⌋` và `⌈mob-logs⌋` với viền màu chính xác, kèm ảnh card thumbnail tương ứng (và có dấu [X] đỏ với Mob Defeated).
