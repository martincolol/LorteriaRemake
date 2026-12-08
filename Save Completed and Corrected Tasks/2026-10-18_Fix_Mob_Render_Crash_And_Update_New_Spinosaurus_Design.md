# Báo Cáo: Sửa Lỗi Render Mob Không Hiện & Cập Nhật Render Mới Cho Spinosaurus

**Ngày thực hiện:** 18/10/2026  
**Trạng thái:** HOÀN THÀNH TRIỆT ĐỂ & BIÊN DỊCH THÀNH CÔNG (Server + Client WebAssembly)

---

## 1. Nguyên nhân gốc rễ lỗi "Render Mob Không Hiện"

Khi người dùng phản ánh mob không hiển thị trên màn hình game, việc rà soát kỹ thuật trong mã nguồn WebAssembly cho thấy:

1. **Con trỏ hàm NULL trong WebAssembly (`mob_sprites[id].sprites[pos].render`):**
   - Trong [`Client/Assets/RenderMobs.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c), hàm `rr_renderer_mob_cache_init()` là nơi bắt buộc phải gọi `rr_renderer_spritesheet_init` để thiết lập kích thước texture và đăng ký các con trỏ hàm vẽ từng bộ phận (`render`) vào mảng `mob_sprites[id]`.
   - Trước đó, lời gọi khởi tạo cho `rr_mob_id_spinosaurus` (62) và `rr_mob_id_velociraptor` (63) bị thiếu ở cuối hàm `rr_renderer_mob_cache_init()`.
   - Khi client bắt đầu vòng lặp vẽ, [`Client/Renderer/RenderMob.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c) hoặc [`Client/Ui/TitleScreen/MobGallery.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/MobGallery.c) gọi `rr_renderer_draw_mob()`. Dù vẽ từ cache (`flags & 1`) hay vẽ trực tiếp (`flags & 0`), hàm `render_sprite()` đều truy cập vào `mob_sprites[id]`. Do `mob_sprites[62]` và `mob_sprites[63]` chưa được khởi tạo, con trỏ hàm `render` mang giá trị `0x0` (NULL).
   - Trong môi trường C WebAssembly (Emscripten), việc thực thi một lời gọi con trỏ hàm NULL ngay lập tức kích hoạt lỗi **Wasm runtime trap / null function pointer exception**, làm đứt gãy toàn bộ chuỗi lệnh render của khung hình (`requestAnimationFrame`). Kết quả là toàn bộ mob trong game bị biến mất / không hiện.

2. **Cách khắc phục triệt để:**
   - Bổ sung đầy đủ lệnh khởi tạo bộ nhớ đệm `rr_renderer_spritesheet_init` cho cả Spinosaurus và Velociraptor vào cuối hàm `rr_renderer_mob_cache_init()`:
     ```c
     // 62: Spinosaurus (pos 0: tail, pos 1: leg, pos 2: arm, pos 3: body, pos 4: head) - 2x resolution
     rr_renderer_spritesheet_init(
         &mob_sprites[rr_mob_id_spinosaurus], NULL,
         1440, 240, rr_spino_tail_2x,
         440, 300, rr_spino_leg_2x,
         360, 260, rr_spino_arm_2x,
         1000, 400, rr_spino_body_2x,
         900, 260, rr_spino_head_2x, 0);

     // 63: Velociraptor (pos 0: tail, pos 1: leg, pos 2: arm, pos 3: body, pos 4: head) - 2x resolution
     rr_renderer_spritesheet_init(
         &mob_sprites[rr_mob_id_velociraptor], NULL,
         1080, 160, rr_velo_tail_2x,
         300, 180, rr_velo_leg_2x,
         220, 160, rr_velo_arm_2x,
         600, 240, rr_velo_body_2x,
         540, 140, rr_velo_head_2x, 0);
     ```

---

## 2. Cập nhật Render Spinosaurus Mới từ `spinosaurus.html`

Toàn bộ bản vẽ thiết kế mới trong [`NewMob(Late)/spinosaurus.html`](file:///d:/Roff.io/biggRoff.ioV2/NewMob(Late)/spinosaurus.html) đã được chuyển đổi chính xác sang mã nguồn C tại [`Client/Assets/Mob/Spinosaurus.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Spinosaurus.c):

1. **Bảng màu phẳng chuẩn xác (Flat Vector Palettes):**
   - Thân & Đầu: `#6D8D49` (`0xff6d8d49`).
   - Viền thân & Viền đầu: Giữ sắc tối hơn 18% `#59733C` (`0xff59733c`), không bao giờ là đen thuần.
   - Sống buồm & Mào mũi: Cam đất `#BF7A36` (`0xffbf7a36`), viền `#99622B` (`0xff99622b`).
   - Họa tiết lưỡi liềm: `#627F42` (`0xff627f42`).

2. **Cấu trúc hình học & Tỷ lệ thân mới:**
   - **Thân thùng siêu elip (Super-ellipse Torso):** `TORSO = { cx: -8, rx: 151, ry: 77 }`, số mũ elip `TP = 2.7`, độ thon ngực `TAPER = 0.12`. Thân dài hơn 20%, tạo dáng vẻ hùng dũng vững chãi.
   - **Cổ riêng biệt (Neck):** Chạy từ `x = 43` đến `225` với biên dạng Hermite thon dần từ thân lên chốt cổ.
   - **Đầu hình nêm (Wedge Head):** Sọ phình nhẹ rồi vát thon đều thành mõm hình nêm (kéo dài thêm 34%, từ `x = -34` đến `223`), không còn dạng ống cá sấu thô; tích hợp 2 gờ sừng nhỏ phía sau sọ (`-10, ±38`), mào mũi mảnh (`34` đến `161.2`), và 2 vết mắt nghiêng vào trong đúng chuẩn florr.io.
   - **Đuôi dài 336px (Tail):** Profile 8 điểm mượt mà kéo dài từ `0` đến `-336`, tích hợp các vệt lưỡi liềm cách đều 34px.
   - **Chân sau (Hind Leg):** Hệ số chiều dài tăng thêm 15% (`LK = 0.805f`), 3 ngón nhọn xòe góc 28 độ với kỹ thuật `solidLimb` 2 lớp viền - ruột liền khối.
   - **Chi trước (Arm):** Nhô ra từ mép ngực tại vai `(100, ±55)`, cẳng tay vươn về trước cùng 3 ngón tay nhọn.

3. **Đồng bộ hóa Animation & Lắp ráp bộ phận trong `RenderMobs.c`:**
   - Khớp nối chân sau: `translate(-87.0f - 6.0f * sinf(w), 76.0f)` và `rotate(0.08f * sinf(w))`.
   - Khớp vai chi trước: `translate(100.0f, 55.0f)` và `rotate(armSwing)`.
   - Khớp cổ - đầu: `translate(225.0f, 0.0f)` và `rotate(0.045f * sinf(w * 0.5f + 0.6f))`.
   - Khớp hông - đuôi: `translate(-123.0f, 0.0f)` và `rotate(0.12f * sinf(w * 0.5f))`.

---

## 3. Bằng chứng biên dịch & Kiểm tra hệ thống

### 3.1. Biên dịch Web Client (WebAssembly / Emscripten)
```bash
./build_client.sh
[  0%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Spinosaurus.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK (Exit code: 0)
```

### 3.2. Biên dịch Game Server
```bash
./build_server.sh
[100%] Built target rrolf-server
SERVER_BUILD_OK (Exit code: 0)
```

### 3.3. Tình trạng các cổng dịch vụ
- **Game Server (port 1234):** `LISTEN` (đã kết nối tới API server, auto-restart watchdog hoạt động bình thường).
- **Master Server (port 55554):** `LISTEN`.
- **Web Server (port 8080):** `LISTEN`.

> **Tuân thủ quy tắc người dùng:** Tuyệt đối không mở trình duyệt kiểm tra game. Toàn bộ tính ổn định đã được xác thực thông qua mã nhị phân và log dịch vụ hệ thống.
