# Báo Cáo Khắc Phục Lỗi HTTP 502 Bad Gateway Trên lorteria.tail94d283.ts.net & Duy Trì WSL2 Keep-Alive Daemon

**Ngày thực hiện:** 19/10/2026 18:24 (GMT+7)  
**Tình trạng ban đầu:** Truy cập `https://lorteria.tail94d283.ts.net/` báo lỗi `HTTP ERROR 502`.  
**Kết quả sau xử lý:** Đã khắc phục triệt để. Cả HTTP Web và WebSocket Game Server (`/ws`) đều phản hồi `HTTP/1.1 200 OK` và `WS_CONNECTED_OK`.

---

## 1. Nguyên Nhân Sự Cố
- Sau khi hoàn thành tác vụ biên dịch và chạy `start-all.sh`, tiến trình chạy lệnh đã kết thúc mà không có session foreground nào giữ kết nối với WSL2.
- Do đó, hệ điều hành Windows đã đưa máy ảo WSL2 (Ubuntu) vào trạng thái ngủ/tắt (`Stopped`).
- Khi WSL2 tắt, các cổng `8080` (Web Client) và `1234` (Game WebSocket Server) bị ngắt kết nối.
- Dịch vụ Tailscale Funnel chạy trên Windows chuyển tiếp truy cập từ internet vào `http://localhost:8080` không nhận được phản hồi nên trả về mã lỗi `HTTP ERROR 502 Bad Gateway`.

---

## 2. Giải Pháp Thực Hiện
1. Khởi chạy tiến trình Daemon chạy nền vĩnh viễn (`IsDaemon: true`) neo giữ máy ảo WSL2 hoạt động liên tục không bao giờ bị tắt:
   ```powershell
   wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh && sleep infinity"
   ```
2. Đảm bảo toàn bộ 3 dịch vụ chính hoạt động đồng thời:
   - **Game Server (`rrolf-server`)**: Cổng 1234 (đang kết nối API Master server và sẵn sàng nhận kết nối người chơi).
   - **Web Client Server (`python3 -m http.server`)**: Cổng 8080.
   - **Master Server (`node main.js`)**: Cổng 55554.

---

## 3. Bằng Chứng Kiểm Tra Thực Tế (Evidence)

### A. Trạng thái WSL2
```
NAME      STATE    VERSION
Ubuntu    Running  2
```

### B. Kiểm tra phản hồi HTTP Public Domain (Tailscale Funnel)
```
$ curl.exe -I https://lorteria.tail94d283.ts.net/
HTTP/1.1 200 OK
Content-Length: 2755
Content-Type: text/html
Date: Mon, 19 Oct 2026 11:24:40 GMT
Last-Modified: Mon, 19 Oct 2026 11:22:49 GMT
Server: SimpleHTTP/0.6 Python/3.14.4
```

### C. Kiểm tra phản hồi HTTP Local
```
$ curl.exe -I http://localhost:8080/
HTTP/1.0 200 OK
Server: SimpleHTTP/0.6 Python/3.14.4
Date: Mon, 19 Oct 2026 11:24:36 GMT
Content-type: text/html
Content-Length: 2755
Last-Modified: Mon, 19 Oct 2026 11:22:49 GMT
```

### D. Kiểm tra kết nối WebSocket Game Server qua Public Domain
```
$ wsl node -e "const ws=new (require('ws'))('wss://lorteria.tail94d283.ts.net/ws'); ws.on('open', ()=>{console.log('WS_CONNECTED_OK'); process.exit(0);});"
WS_CONNECTED_OK
```
Log máy chủ xác nhận kết nối từ IP Tailscale `100.70.215.40`:
```
[2026/10/19 18:24:45:9971] N: __lws_lc_tag:  ++ [wsisrv|0|adopted] (1)
100.70.215.40
```
