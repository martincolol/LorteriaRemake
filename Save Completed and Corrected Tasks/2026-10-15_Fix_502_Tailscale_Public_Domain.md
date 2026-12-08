# Báo Cáo Sửa Lỗi 502 Bad Gateway Trên Miền lorteria.tail94d283.ts.net

**Thời gian:** 15/10/2026 22:43 (GMT+7)  
**Tình trạng ban đầu:** Truy cập `https://lorteria.tail94d283.ts.net/` báo lỗi `HTTP ERROR 502`.  
**Kết quả sau xử lý:** Đã khắc phục 100%. Cả HTTP Web và WebSocket (`/ws`) đều phản hồi thành công `HTTP 200 OK` và `WS: OPEN SUCCESSFUL`.

---

## 1. Nguyên Nhân Gốc Rễ
- Phân vùng máy ảo WSL2 bị rơi vào trạng thái ngủ / tắt tự động (`vmIdleTimeout`) khi không có phiên dòng lệnh nào neo giữ foreground session.
- Khi WSL2 tự động tắt, các tiến trình ngầm gồm Web server Python (port 8080), Game server C (port 1234) và Master server Node.js (port 55554) đều bị giải phóng.
- Tailscale Funnel trên Windows vẫn trỏ tới `http://localhost:8080` và `http://localhost:1234`, nhưng do không có tiến trình nào lắng nghe nên Tailscale trả về mã lỗi `502 Bad Gateway`.

---

## 2. Giải Pháp Triệt Để
- Khởi chạy phiên dịch vụ daemon liên tục neo giữ WSL (`IsDaemon: true`) kết hợp watchdog tự phục hồi cho game server và tiến trình duy trì:
  ```bash
  wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh && sleep infinity"
  ```
- Duy trì phiên làm việc vĩnh viễn không để WSL rơi vào trạng thái `Stopped`.

---

## 3. Bằng Chứng Kiểm Tra Thực Tế (Verification Evidence)

### A. Kiểm tra cổng lắng nghe (Listening Ports)
```text
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   (Game Server)
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   (Web Client Server)
LISTEN 0      4096             [::]:1234          [::]:*   (Game Server IPv6)
LISTEN 0      511                 *:55554            *:*   (Master Server)
```

### B. Kiểm tra phản hồi HTTP từ miền công khai Tailscale
```bash
$ curl.exe -I https://lorteria.tail94d283.ts.net
HTTP/1.1 200 OK
Content-Length: 3032
Content-Type: text/html
Date: Thu, 15 Oct 2026 15:42:10 GMT
Last-Modified: Thu, 15 Oct 2026 15:32:50 GMT
Server: SimpleHTTP/0.6 Python/3.14.4
```

### C. Kiểm tra phản hồi WebSocket kết nối Game Server (`/ws`)
```bash
$ node -e "const W=require('ws');const s=new W('wss://lorteria.tail94d283.ts.net/ws');s.on('open',()=>{console.log('WS: OPEN SUCCESSFUL');process.exit(0)});"
WS: OPEN SUCCESSFUL
```
