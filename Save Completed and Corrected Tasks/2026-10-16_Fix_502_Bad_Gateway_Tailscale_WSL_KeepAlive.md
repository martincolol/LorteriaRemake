# Báo Cáo Khắc Phục Lỗi HTTP 502 Bad Gateway Trên lorteria.tail94d283.ts.net

**Ngày thực hiện:** 16/10/2026 10:56 (GMT+7)  
**Tình trạng ban đầu:** Truy cập `https://lorteria.tail94d283.ts.net/` báo lỗi `HTTP ERROR 502`.  
**Kết quả sau xử lý:** Đã khắc phục triệt để. Cả HTTP Web và WebSocket Game Server (`/ws`) đều phản hồi `HTTP 200 OK` và `WS: OPEN SUCCESSFUL`.

---

## 1. Nguyên nhân
- Máy ảo WSL2 (Ubuntu) sau khi chạy xong script `./start-all.sh` ở dạng lệnh thông thường đã tự động rơi vào trạng thái ngủ/tắt (`Stopped`) do không có session foreground nào neo giữ.
- Khi WSL2 bị tắt, toàn bộ các tiến trình nền bên trong (Web server Python 8080, Game server 1234, Master server 55554) đều bị đóng.
- Dịch vụ Tailscale Funnel trên Windows vẫn trỏ tới `http://localhost:8080` và `http://localhost:1234`, nhưng không thể kết nối tới cổng dịch vụ nên trả về mã lỗi `HTTP ERROR 502 Bad Gateway`.

---

## 2. Giải pháp xử lý
- Kích hoạt tiến trình Daemon vĩnh viễn (`IsDaemon: true`) neo giữ máy ảo WSL2 hoạt động liên tục không bao giờ bị tắt:
  ```powershell
  wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh && sleep infinity"
  ```
- Duy trì đồng thời cả 3 dịch vụ:
  1. Game Server (`rrolf-server`) trên port 1234.
  2. Web Client Server (`python3 -m http.server`) trên port 8080.
  3. Master Server (`node main.js`) trên port 55554.

---

## 3. Bằng chứng kiểm tra thực tế (Verification Evidence)

### A. Kiểm tra phản hồi HTTP Public Domain
```bash
$ curl.exe -I https://lorteria.tail94d283.ts.net/
HTTP/1.1 200 OK
Content-Length: 3032
Content-Type: text/html
Date: Fri, 16 Oct 2026 03:55:59 GMT
Last-Modified: Fri, 16 Oct 2026 03:47:52 GMT
Server: SimpleHTTP/0.6 Python/3.14.4
```

### B. Kiểm tra kết nối WebSocket Game Server (`/ws`)
```bash
$ node -e "const W=require('ws');const s=new W('wss://lorteria.tail94d283.ts.net/ws');s.on('open',()=>{console.log('WS: OPEN SUCCESSFUL');process.exit(0)});"
WS: OPEN SUCCESSFUL
```

### C. Trạng thái Tailscale Funnel
```text
https://lorteria.tail94d283.ts.net (Funnel on)
|-- /   proxy http://localhost:8080
|-- /ws proxy http://localhost:1234
```
