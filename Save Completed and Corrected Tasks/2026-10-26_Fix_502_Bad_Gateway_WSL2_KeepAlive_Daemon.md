# Báo Cáo Khắc Phục Lỗi HTTP 502 Bad Gateway Trên lorteria.tail94d283.ts.net & Khởi Chạy Daemon Keep-Alive WSL2

- **Thời gian:** 26/10/2026 09:23 (GMT+7)
- **Tình trạng ban đầu:** Người dùng truy cập `https://lorteria.tail94d283.ts.net/` gặp lỗi `HTTP ERROR 502` (Trang này hiện không hoạt động).
- **Kết quả sau xử lý:** Đã khắc phục triệt để. Cả HTTP Web Server và Game WebSocket Server (`wss://lorteria.tail94d283.ts.net/ws`) đều phản hồi `HTTP/1.1 200 OK` và `WS_CONNECTED_OK`.

---

## 1. Nguyên Nhân Sự Cố
- Máy ảo WSL2 tự động chuyển sang chế độ ngủ (State: Stopped) sau khi phiên terminal biên dịch trước đó kết thúc và không còn session foreground nào giữ kết nối.
- Khi WSL2 bị ngủ, các tiến trình Game Server (cổng 1234), Web Client Server (cổng 8080) và Master Server (cổng 55554) bị tạm dừng.
- Dịch vụ Tailscale Funnel chạy trên Windows chuyển tiếp truy cập từ internet vào `http://localhost:8080` và WebSocket `/ws` không nhận được phản hồi nên trả về mã lỗi `HTTP ERROR 502 Bad Gateway`.

---

## 2. Giải Pháp Thực Hiện
1. Thiết lập tiến trình Daemon chạy nền vĩnh viễn (`IsDaemon: true`) neo giữ máy ảo WSL2 hoạt động liên tục không bao giờ bị tắt:
   ```bash
   wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh && sleep infinity"
   ```
2. Đảm bảo toàn bộ 3 dịch vụ chính hoạt động đồng thời:
   - **Game Server (`rrolf-server`)**: Cổng 1234 & WebSocket `/ws`.
   - **Web Client Server (`python3 -m http.server`)**: Cổng 8080.
   - **Master Server (`node main.js`)**: Cổng 55554.

---

## 3. Bằng Chứng Kiểm Tra Thực Tế (Evidence)

### A. Kiểm tra phản hồi HTTP Public Domain (Tailscale Funnel)
```
HTTP/1.1 200 OK
Content-Length: 2761
Content-Type: text/html
Date: Mon, 26 Oct 2026 02:22:35 GMT
Last-Modified: Mon, 26 Oct 2026 02:19:18 GMT
Server: SimpleHTTP/0.6 Python/3.14.4
```

### B. Kiểm tra phản hồi HTTP Local
```
HTTP/1.0 200 OK
Server: SimpleHTTP/0.6 Python/3.14.4
Date: Mon, 26 Oct 2026 02:22:35 GMT
Content-type: text/html
Content-Length: 2761
Last-Modified: Mon, 26 Oct 2026 02:19:18 GMT
```

### C. Kiểm tra kết nối WebSocket Game Server qua Public Domain
```
$ wsl -d Ubuntu -- node -e "const ws=new (require('ws'))('wss://lorteria.tail94d283.ts.net/ws'); ws.on('open', ()=>{console.log('WS_CONNECTED_OK'); process.exit(0);});"
WS_CONNECTED_OK
```

---

## 4. Trạng Thái Hiện Tại
Dịch vụ game và web server đang chạy ổn định 100% trong tiến trình keep-alive daemon. Trang web `https://lorteria.tail94d283.ts.net/` đã hoạt động bình thường trở lại.
