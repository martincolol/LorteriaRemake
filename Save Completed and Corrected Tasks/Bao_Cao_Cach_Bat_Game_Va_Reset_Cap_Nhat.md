# BÁO CÁO CÔNG VIỆC: HƯỚNG DẪN BẬT GAME VÀ RESET/RESTART KHI UPDATE

**Thời gian thực hiện**: 14/10/2026  
**Dự án**: Roff.io (biggRoff.ioV2)  
**Trạng thái**: Đã hoàn tất và kiểm tra hoạt động thành công  

---

## 1. Mục Tiêu & Yêu Cầu
- Hướng dẫn chi tiết, dễ hiểu cách bật game từ trạng thái tắt máy/chưa bật.
- Hướng dẫn cách reset / restart các tiến trình game khi có update code (Client, Server, MasterServer).
- Cung cấp các công cụ tiện lợi (File `.bat` 1-click trên Windows và lệnh Terminal) để người dùng có thể thao tác nhanh chóng mà không cần nhớ câu lệnh phức tạp.

---

## 2. Các File Tiện Ích Đã Tạo Mới

| Tên File | Vị trí | Chức Năng |
| :--- | :--- | :--- |
| **`BAT_GAME.bat`** | Thư mục gốc `d:\Roff.io\biggRoff.ioV2\` | **Double-click** để bật toàn bộ 3 server game (Master, Game, Web) |
| **`UPDATE_VA_RESTART.bat`** | Thư mục gốc `d:\Roff.io\biggRoff.ioV2\` | **Double-click** để tự động build lại Server + Client và restart game |
| **`RESTART_GAME.bat`** | Thư mục gốc `d:\Roff.io\biggRoff.ioV2\` | **Double-click** để khởi động lại nhanh các tiến trình game |
| **`TAT_GAME.bat`** | Thư mục gốc `d:\Roff.io\biggRoff.ioV2\` | **Double-click** để tắt sạch toàn bộ các tiến trình game |
| **`update-all.sh`** | Thư mục gốc `d:\Roff.io\biggRoff.ioV2\` | Script Linux/WSL tự động chạy `./build_server.sh`, `./build_client.sh`, `./start-all.sh` |

---

## 3. Quy Trình Chi Tiết

### Cách 1: Thao tác tiện lợi bằng chuột trên Windows (Khuyên dùng)
1. **Khi muốn BẬT GAME**:
   - Vào thư mục `d:\Roff.io\biggRoff.ioV2\`
   - Nhấp đúp chuột vào file: `BAT_GAME.bat`
   - Đợi 3-5 giây cho cửa sổ hiện thông báo thành công $\rightarrow$ Mở trình duyệt vào `http://localhost:8080`.
2. **Khi có UPDATE (Sửa code Client / Server)**:
   - Nhấp đúp chuột vào file: `UPDATE_VA_RESTART.bat`
   - Script sẽ tự động:
     - Biên dịch lại mã nguồn C Server (`build_server.sh`)
     - Biên dịch lại WebAssembly / JS Client (`build_client.sh`)
     - Tự động tắt bản cũ và khởi động bản mới (`start-all.sh`)
   - Sau khi hoàn tất, mở trình duyệt và nhấn tổ hợp phím **`Ctrl + F5`** (để xóa cache và tải code mới).
3. **Khi muốn TẮT GAME**:
   - Nhấp đúp chuột vào file: `TAT_GAME.bat`.

---

### Cách 2: Thao tác bằng lệnh (PowerShell hoặc Terminal WSL)

#### A. Nếu gõ từ Windows PowerShell:
```powershell
# 1. Bật Game / Khởi động lại:
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh"

# 2. Build lại và Update khi có code mới:
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./update-all.sh"

# 3. Tắt Game:
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./stop-all.sh"
```

#### B. Nếu gõ trực tiếp bên trong cửa sổ Ubuntu (WSL):
```bash
cd /mnt/d/Roff.io/biggRoff.ioV2

# Bật Game:
./start-all.sh

# Cập nhật code & Restart:
./update-all.sh

# Tắt Game:
./stop-all.sh
```

---

## 4. Bằng Chứng Kiểm Tra (Evidence & Verification)
1. Kiểm tra 3 port dịch vụ hoạt động sau khi chạy lệnh khởi động:
   - **Port `1234`**: `0.0.0.0:1234` (Game Server C - `rrolf-server`) - **LISTEN**
   - **Port `55554`**: `*:55554` (Master Server Node.js - `main.js`) - **LISTEN**
   - **Port `8080`**: `0.0.0.0:8080` (Web Client Server - `python3 http.server`) - **LISTEN**
2. Cả 4 file `.bat` và script `update-all.sh` đã được phân quyền và kiểm tra tương thích 100% giữa Windows và WSL Ubuntu.
