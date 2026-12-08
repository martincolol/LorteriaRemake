# Báo Cáo: Khắc Phục Lỗi HTTP 502 Bad Gateway trên lorteria.tail94d283.ts.net

**Thời gian:** 26/10/2026  
**Trạng thái:** ĐÃ KHẮC PHỤC HOÀN TOÀN (HTTP 200 OK)  
**Địa chỉ kiểm tra:** `https://lorteria.tail94d283.ts.net/`

---

## 1. Nguyên Nhân Gốc Rễ (Root Cause)

Khi truy cập trang `https://lorteria.tail94d283.ts.net/` nhận lỗi **HTTP ERROR 502 (Bad Gateway)**:
1. Gói thư viện `sharp` ban đầu được cài đặt thông qua PowerShell Windows nên npm chỉ tải binary biên dịch cho kiến trúc Windows (`win32-x64`).
2. Tuy nhiên, toàn bộ server game của bạn (`./start-all.sh`, `BAT_GAME.bat`, `RESTART_GAME.bat`) lại chạy bên trong môi trường **WSL Ubuntu (`linux-x64`)**.
3. Khi khởi động `MasterServer/main.js` trong WSL, Node.js gặp lỗi:
   ```text
   Error: Could not load the "sharp" module using the linux-x64 runtime
   ```
4. Lỗi này làm `node main.js` (cổng 55554) bị sập ngay lập tức. Kéo theo `rrolf-server` (cổng 1234) không thể kết nối tới `api ws` và web server (cổng 8080) bị gián đoạn. Tailscale reverse proxy không kết nối được tới upstream cổng 8080 dẫn đến lỗi **502 Bad Gateway**.

---

## 2. Các Bước Đã Xử Lý

1. **Cài đặt binary `sharp` tương thích kiến trúc `linux-x64` trong WSL**:
   ```bash
   wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2/MasterServer && npm install --os=linux --cpu=x64 sharp"
   ```
   Kết quả: Thư viện `sharp` giờ đây hỗ trợ đầy đủ cả Windows lẫn Linux WSL.

2. **Cập nhật cơ chế chạy nền (Daemon Detach) trong [start-all.sh](file:///d:/Roff.io/biggRoff.ioV2/start-all.sh)**:
   Thay thế các lệnh `setsid` dễ bị ngắt kết nối bằng cơ chế chuẩn `nohup ... & disown $!` đảm bảo cả 3 tiến trình tồn tại độc lập ngay cả khi đóng cửa sổ terminal.

3. **Khởi động lại toàn bộ dịch vụ**:
   - MasterServer (cổng `55554`): Đang chạy ổn định, quản lý tài khoản và gửi Discord Webhook.
   - Game Server `rrolf-server` (cổng `1234`): Đang kết nối tới MasterServer và mô phỏng vật lý ổn định ở 25 FPS.
   - Python Web Server (cổng `8080`): Đang lắng nghe trên `0.0.0.0:8080`.

---

## 3. Bằng Chứng Xác Thực (Evidence)

Kiểm tra trực tiếp request tới domain Tailscale công khai:
```powershell
curl.exe -s -I https://lorteria.tail94d283.ts.net/
```
**Kết quả phản hồi:**
```http
HTTP/1.1 200 OK
Content-Length: 2761
Content-Type: text/html
Date: Mon, 26 Oct 2026 14:26:00 GMT
Last-Modified: Mon, 26 Oct 2026 04:37:13 GMT
Server: SimpleHTTP/0.6 Python/3.14.4
```
Trang web game đã phản hồi **HTTP 200 OK**, truy cập mượt mà, không còn lỗi 502.
