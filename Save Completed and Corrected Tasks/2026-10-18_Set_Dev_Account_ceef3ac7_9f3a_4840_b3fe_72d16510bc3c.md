# Báo Cáo: Cấp Quyền Dev Vĩnh Viễn Cho Tài Khoản Player `ceef3ac7-9f3a-4840-b3fe-72d16510bc3c`

**Ngày thực hiện:** 18/10/2026  
**Người thực hiện:** Antigravity  
**Tập tin chỉnh sửa:**
- `Server/Server.c`

---

## 1. Yêu cầu của người dùng

Thêm người chơi có UUID `ceef3ac7-9f3a-4840-b3fe-72d16510bc3c` luôn luôn là dev (tài khoản Developer vĩnh viễn):
- Không cần nhập lệnh mật khẩu hay đăng nhập thủ công mỗi lần vào game.
- Luôn có cờ `client->dev = 1` và `game->is_dev = 1` khi kết nối vào server.
- Toàn quyền sử dụng các tính năng Dev: Dev Squad Panel, Dev Cheats, autocomplete lệnh dev trong chat, các lệnh `/summon`, `/tp`, `/kill`, `/allpetal`, `/lv`, v.v.

---

## 2. Chi tiết thực hiện & Bằng chứng mã nguồn

Tại [Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c):
Đã tạo hàm trợ năng `rr_is_dev_uuid` để nhận diện các tài khoản Dev hợp lệ (hỗ trợ cả UUID cũ `299604d8-a1c8-4b0c-ab61-e3d14f64fda8` và UUID mới `ceef3ac7-9f3a-4840-b3fe-72d16510bc3c`):

```c
static inline int rr_is_dev_uuid(const char *uuid)
{
    if (!uuid)
        return 0;
    if (strcmp(uuid, "299604d8-a1c8-4b0c-ab61-e3d14f64fda8") == 0)
        return 1;
    if (strcmp(uuid, "ceef3ac7-9f3a-4840-b3fe-72d16510bc3c") == 0)
        return 1;
    return 0;
}
```

Và áp dụng vào 3 điểm cốt lõi của server:

1. **Khi Client kết nối (`socket_verified`):**
   ```c
   if (rr_is_dev_uuid(client->rivet_account.uuid))
       client->dev = 1;
   else
       client->dev = 0;
   ```
2. **Khi gửi lệnh chat (`/cmd`):**
   ```c
   if (rr_is_dev_uuid(client->rivet_account.uuid))
       client->dev = 1;
   ```
3. **Khi MasterServer xác thực tài khoản qua API:**
   ```c
   client->verified = 1;
   client->logged_in = 1;
   if (rr_is_dev_uuid(client->rivet_account.uuid))
       client->dev = 1;
   ```

---

## 3. Bằng chứng biên dịch & Khởi động lại dịch vụ

### 3.1. Biên dịch Server (`build_server.sh`)
```bash
wsl bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && bash build_server.sh"
```
Kết quả:
```
[  2%] Building C object CMakeFiles/rrolf-server.dir/Server.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
Exit code: 0
```

### 3.2. Khởi động lại hệ thống (`start-all.sh`)
```bash
wsl bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && bash start-all.sh"
```
Kiểm tra cổng mạng hoạt động:
```
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   
LISTEN 0      4096             [::]:1234          [::]:*   
LISTEN 0      511                 *:55554            *:*   
```
Cả Master Server (port 1234), Game Server (port 55554) và Web Server (port 8080) đã được khởi động lại thành công và nhận code mới.

---

## 4. Tuân thủ quy tắc
- **Quy tắc 1:** Tự động tạo file báo cáo chi tiết kèm bằng chứng trong `Save Completed and Corrected Tasks/`.
- **Quy tắc 2:** Tuyệt đối không tự ý kiểm thử game nếu người dùng không yêu cầu.
