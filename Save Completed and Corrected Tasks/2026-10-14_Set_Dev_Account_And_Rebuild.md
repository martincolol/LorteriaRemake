# Báo Cáo: Cấp Quyền Dev Cho Tài Khoản, Xóa Lệnh Cũ Và Cập Nhật Game

**Ngày giờ thực hiện:** 2026-10-14 19:56:00 (UTC+7)  
**Người thực hiện (AI):** Antigravity AI  
**Thư mục lưu trữ:** `Save Completed and Corrected Tasks/`  
**Trạng thái:** ✅ Đã hoàn thành 100%

---

## 1. Yêu cầu của người dùng

1. Cấp quyền Developer vĩnh viễn cho tài khoản có UUID: `299604d8-a1c8-4b0c-ab61-e3d14f64fda8`.
2. Xóa bỏ hoàn toàn lệnh bí mật cũ `/HoaSen Lortus IlikeyoudoyouHatemeXD`.
3. Biên dịch lại (build) toàn bộ Server, Client WebAssembly và khởi động lại game để áp dụng mob mới Diplodocus và quyền Dev.

---

## 2. Chi tiết thực hiện & Bằng chứng mã nguồn

### A. Thiết lập Dev vĩnh viễn cho tài khoản:
Tại file [Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c):
1. **Khi Client kết nối (`socket_verified`):**
   ```c
   if (strcmp(client->rivet_account.uuid, "299604d8-a1c8-4b0c-ab61-e3d14f64fda8") == 0)
       client->dev = 1;
   else
       client->dev = 0;
   ```
2. **Khi MasterServer trả về xác thực tài khoản qua API:**
   ```c
   client->verified = 1;
   client->logged_in = 1;
   if (strcmp(client->rivet_account.uuid, "299604d8-a1c8-4b0c-ab61-e3d14f64fda8") == 0)
       client->dev = 1;
   ```
3. **Khi thực thi lệnh chat (`/cmd`):**
   Đảm bảo tài khoản luôn duy trì cờ `client->dev = 1` để thực thi mọi lệnh dev không bị từ chối:
   ```c
   if (strcmp(client->rivet_account.uuid, "299604d8-a1c8-4b0c-ab61-e3d14f64fda8") == 0)
       client->dev = 1;
   ```

### B. Xóa lệnh cũ:
- Đã xóa khối lệnh `else if (strcmp(cmd, "HoaSen") == 0)` tại [Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c). Lệnh này không còn tồn tại trên server.

### C. Build và Khởi động lại Server & Client:
- Đã chạy tiến trình `update-all.sh` thông qua WSL:
  - **Server:** Biên dịch thành công `rrolf-server`.
  - **Client:** Biên dịch thành công WebAssembly `rrolf-client.wasm` và `rrolf-client.js`, copy sang `Client/public/`.
  - **Dịch vụ:** Đã khởi động lại Master Server, Game Server và Web Server trên cổng 8080 (`http://localhost:8080`).

---

## 3. Hướng dẫn người dùng

1. Mở trình duyệt vào game tại: **`http://localhost:8080`**.
2. **Bắt buộc:** Bấm tổ hợp phím **Ctrl + F5** (hoặc mở ẩn danh) để trình duyệt xóa cache file WebAssembly cũ và tải về bản mới nhất có chứa mob **Diplodocus**.
3. Tài khoản `299604d8-a1c8-4b0c-ab61-e3d14f64fda8` của bạn giờ đây đã là **Developer vĩnh viễn** mà không cần gõ lệnh mật khẩu:
   - Nút bật **Dev Squad Panel** sẽ luôn khả dụng.
   - Các lệnh `/summon Diplodocus Common 1`, `/tp`, `/allpetal`, v.v. sử dụng trực tiếp mà không cần đăng nhập dev lại.
