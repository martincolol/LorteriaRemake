# Báo Cáo Khởi Động Game Server

**Thời gian:** 15/10/2026 22:36 (GMT+7)  
**Yêu cầu:** Bật game

---

## 1. Hành Động Thực Hiện
Đã chạy kịch bản khởi động toàn bộ dịch vụ [start-all.sh](file:///d:/Roff.io/biggRoff.ioV2/start-all.sh):
- Master Server (`node main.js`): Điều hướng và quản lý phòng chơi.
- Game Server (`rrolf-server` kèm watchdog tự động khởi động lại): Cổng `1234`.
- Web Server (`python3 -m http.server 8080`): Cổng `8080`.

---

## 2. Bằng Chứng Trạng Thái Cổng Mạng (Listening Ports)
```text
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   (Game Server)
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   (Web Client Server)
LISTEN 0      4096             [::]:1234          [::]:*   (Game Server IPv6)
LISTEN 0      511                 *:55554            *:*   (Master Server)
```

## 3. Địa Chỉ Truy Cập
- **Local:** [http://localhost:8080](http://localhost:8080)
- **Public Domain (Tailscale/Proxy):** https://lorteria.tail94d283.ts.net/
