# Báo Cáo: Cập Nhật Discord Webhooks Gửi Text Đậm Kèm Màu Rarity (Bỏ Ảnh Đính Kèm)

## 1. Yêu Cầu Của Người Dùng
- "thôi không cần ảnh đâu ghi tên là được có màu ý"
- Bỏ phần render và gửi ảnh thumbnail / card tự tạo.
- Giữ thông báo gọn gàng, rõ ràng, ghi rõ tên Petal / Mob nổi bật và có màu sắc đặc trưng của từng Rarity (Hyper / Omega) trên Discord Embed.
- Tuân thủ quy định: Text của thông báo 100% bằng tiếng Anh, không chứa icon emoji.

---

## 2. Các Thay Đổi Đã Thực Hiện

### 2.1. Cập Nhật [MasterServer/discordWebhook.js](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/discordWebhook.js)
1. **Loại bỏ hoàn toàn dependencies tạo ảnh**:
   - Gỡ bỏ `cardRenderer.js` và `sharp`.
   - Chuyển `sendEmbed` sang gửi JSON payload trực tiếp qua HTTP POST (`application/json`), loại bỏ multipart form-data.
2. **Cấu hình bảng màu chuẩn Rarity (Rarity Color Palette)**:
   - **Hyper (Rarity 8)**: `0x5c74b0` (Màu xanh đá / Hyper Slate Blue).
   - **Omega (Rarity 9)**: `0xf329d9` (Màu hồng tím rực / Omega Neon Magenta).
   - Đầy đủ các màu từ Common đến Super hỗ trợ mở rộng.
3. **Định dạng tin nhắn có màu và tên đậm**:
   - **Kênh `⌈craft-log⌋`**:
     - **Petal Crafted (Hyper)**:
       - Embed Color: `0x5c74b0` (Hyper Blue)
       - Title: `Petal Crafted!`
       - Description: `A **Hyper [PetalName]** was crafted by [Mention]!`
     - **Petal Forged (Omega)**:
       - Embed Color: `0xf329d9` (Omega Magenta)
       - Title: `Petal Forged!`
       - Description: `An **Omega [PetalName]** was forged by [Mention]!`
   - **Kênh `⌈mob-logs⌋`**:
     - **Omega Mob Spawned**:
       - Embed Color: `0xf329d9` (Omega Magenta)
       - Title: `Mob Spawned!`
       - Description: `An **Omega [MobName]** has spawned in **[BiomeName]**!`
     - **Omega Mob Defeated**:
       - Embed Color: `0xf329d9` (Omega Magenta)
       - Title: `Mob Defeated!`
       - Description: `An **Omega [MobName]** was defeated by [Mention]!`
4. **Player Mention Resolution**:
   - Tự động tag `<@discord_id>` nếu người chơi đã liên kết tài khoản Discord qua OAuth2.
   - Fallback hiển thị `@PlayerName` nếu chưa liên kết.

---

## 3. Bằng Chứng Thực Tế & Kiểm Tra (Verification & Evidence)

1. **Test kiểm tra gửi Webhook trực tiếp đến 2 kênh Discord**:
```text
Testing Discord Webhooks (no image attachments, colored embeds)...
[Discord Webhook] Sent Craft Notification: Petal Crafted! - Hyper Magnet by Rise
[Discord Webhook] Sent Mob Spawn Notification: Omega Ghost in Hell Creek
Test finished.
```
- Cả hai tin nhắn đều được gửi thành công đến 2 webhook của Discord mà không gặp bất kỳ lỗi nào.

2. **Kiểm tra trạng thái các tiến trình và Port trong WSL**:
```text
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   (rrolf-server)
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   (http.server 8080)
LISTEN 0      511                 *:55554            *:*   (MasterServer main.js)
```
- Port 8080 trả về `HTTP/1.0 200 OK`.
- `rrolf-server` kết nối thành công đến `MasterServer` (opcode 100).
