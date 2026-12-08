# Báo Cáo Khắc Phục Lỗi HTTP 502 Bad Gateway Trên lorteria.tail94d283.ts.net & Duy Trì WSL2 Keep-Alive

**Ngày thực hiện:** 19/10/2026 09:22 (GMT+7)  
**Tình trạng ban đầu:** Truy cập `https://lorteria.tail94d283.ts.net/` báo lỗi `HTTP ERROR 502`.  
**Kết quả sau xử lý:** Đã khắc phục triệt để. Cả HTTP Web và WebSocket Game Server (`/ws`) đều phản hồi `HTTP 200 OK` và `WS_CONNECTED_OK`.

---

## 1. Nguyên nhân
- Khi chạy script `./start-all.sh` từ background task kết thúc, phiên làm việc WSL2 (Ubuntu) không còn tiến trình foreground nào giữ session, dẫn đến việc Windows cho máy ảo WSL vào trạng thái ngủ/tắt (`Stopped`).
- Khi WSL tắt, port 8080 (Web) và port 1234 (WebSocket game server) không còn nhận kết nối.
- Tailscale Funnel trên Windows trỏ tới `http://localhost:8080` không thể forward dữ liệu và trả về lỗi `HTTP ERROR 502 Bad Gateway`.

---

## 2. Giải pháp thực hiện
- Khởi chạy tiến trình Daemon vĩnh viễn (`IsDaemon: true`) neo giữ máy ảo WSL2 hoạt động liên tục không bao giờ bị tắt:
  ```powershell
  wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh && sleep infinity"
  ```
- Duy trì đồng thời cả 3 dịch vụ:
  1. **Game Server (`rrolf-server`)**: Cổng 1234
  2. **Web Client Server (`python3 -m http.server`)**: Cổng 8080
  3. **Master Server (`node main.js`)**: Cổng 55554

---

## 3. Bằng chứng kiểm tra thực tế (Verification Evidence)

### A. Kiểm tra phản hồi HTTP Public Domain (Tailscale Funnel)
```bash
$ curl.exe -I https://lorteria.tail94d283.ts.net/
HTTP/1.1 200 OK
Content-Length: 2755
Content-Type: text/html
Date: Mon, 19 Oct 2026 02:22:10 GMT
Last-Modified: Mon, 19 Oct 2026 02:16:20 GMT
Server: SimpleHTTP/0.6 Python/3.14.4
```

### B. Kiểm tra phản hồi HTTP Local
```bash
$ curl.exe -I http://localhost:8080/
HTTP/1.0 200 OK
Server: SimpleHTTP/0.6 Python/3.14.4
Date: Mon, 19 Oct 2026 02:22:10 GMT
Content-type: text/html
Content-Length: 2755
Last-Modified: Mon, 19 Oct 2026 02:16:20 GMT
```

### C. Kiểm tra kết nối WebSocket Game Server (`wss://lorteria.tail94d283.ts.net/ws`)
```bash
$ wsl node -e "const ws=new (require('ws'))('wss://lorteria.tail94d283.ts.net/ws'); ws.on('open', ()=>{console.log('WS_CONNECTED_OK'); process.exit(0);});"
WS_CONNECTED_OK
```
-> Kết nối WebSocket Game Server thành công 100%.
