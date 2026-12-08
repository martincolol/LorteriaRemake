# Báo Cáo: Tăng Sát Thương Gấp 4 Lần (4x) & Tăng 30% Hitbox Cho Mob Hyper Và Omega

**Ngày thực hiện:** 18/10/2026  
**Trạng thái:** HOÀN THÀNH TOÀN DIỆN & BIÊN DỊCH THÀNH CÔNG (Server + Client WebAssembly)

---

## 1. Yêu cầu của người dùng

1. **Mob Rarity Hyper:**
   - Sát thương (Damage) tăng gấp 4 lần (**x4 lần dame**).
   - Hitbox (bán kính va chạm) to hơn **30%**.
2. **Mob Rarity Omega:**
   - Sát thương (Damage) tăng gấp 4 lần (**x4 lần dame**).
   - Hitbox (bán kính va chạm) to hơn **30%**.
3. **Quy tắc bắt buộc:**
   - Tự tạo file báo cáo ghi nhận việc đã làm có bằng chứng trong folder `Save Completed and Corrected Tasks`.
   - **Tuyệt đối không tự ý test game nếu người dùng không yêu cầu.**

---

## 2. Chi tiết tính toán số liệu & Cập nhật hệ thống

Trong tệp [`Shared/StaticData.c`](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c), bảng cấu hình tỉ lệ mob theo phẩm cấp `RR_MOB_RARITY_SCALING` quản lý toàn bộ các thuộc tính Máu (`health`), Sát thương (`damage`), Bán kính va chạm & kích thước hiển thị (`radius`) trên toàn hệ thống Server và Client.

### 2.1. Bảng so sánh chỉ số trước và sau khi cập nhật

| Phẩm cấp (Rarity) | Máu (Health) | Sát thương cũ | Sát thương mới (**x4**) | Bán kính cũ (Radius) | Bán kính mới (**+30%**) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Common** | 1 | 2.5 | 2.5 | 1.0 | 1.0 |
| **Unusual** | 2.4 | 4.25 | 4.25 | 1.2 | 1.2 |
| **Rare** | 6 | 7.25 | 7.25 | 1.5 | 1.5 |
| **Epic** | 14.4 | 12.5 | 12.5 | 2.0 | 2.0 |
| **Legendary** | 40 | 21.25 | 21.25 | 2.8 | 2.8 |
| **Mythic** | 192 | 36.25 | 36.25 | 4.0 | 4.0 |
| **Exotic** | 2,560 | 61.5 | 61.5 | 5.5 | 5.5 |
| **Ancient** | 38,400 | 105 | 105 | 7.0 | 7.0 |
| **Hyper** | 576,000 | 210 | **840** ($210 \times 4$) | 8.0 | **10.4** ($8.0 \times 1.30$) |
| **Omega** | 8,640,000 | 525 | **2,100** ($525 \times 4$) | 9.0 | **11.7** ($9.0 \times 1.30$) |

---

## 3. Tác động toàn diện đến các hệ thống Game

1. **Vật lý va chạm & Hitbox thực tế (Server):**
   - Trong [`Server/EntityAllocation.c`](file:///d:/Roff.io/biggRoff.ioV2/Server/EntityAllocation.c):
     - `radius = mob_data->radius * rarity_scale->radius;`
     - Bán kính va chạm vật lý của Mob Hyper tăng đúng 30% (từ tỉ lệ `8.0` lên `10.4`).
     - Bán kính va chạm vật lý của Mob Omega tăng đúng 30% (từ tỉ lệ `9.0` lên `11.7`).
     - Khối lượng va chạm đẩy lùi (`physical->mass`) tự động tăng tương ứng theo tỉ lệ thể tích của bán kính mới.
2. **Kích thước hiển thị đồ họa (Client Render):**
   - Trong [`Client/Renderer/RenderMob.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c):
     - `float render_scale = RR_MOB_RARITY_SCALING[mob->rarity].radius;`
     - `rr_renderer_scale(renderer, render_scale);`
     - Hình thể đồ họa của tất cả các mob Hyper và Omega trên màn hình client tự động phóng to thêm đúng 30%, khớp chính xác 100% với hitbox vật lý va chạm trên server, không bị lệch kích thước.
3. **Sát thương chiến đấu & Trừ máu:**
   - Trong [`Server/EntityAllocation.c`](file:///d:/Roff.io/biggRoff.ioV2/Server/EntityAllocation.c):
     - `health->damage = (mob_data->damage * rarity_scale->damage) / 2;`
     - Sát thương đòn đánh trực tiếp của Mob Hyper tăng gấp 4 lần.
     - Sát thương đòn đánh trực tiếp của Mob Omega tăng gấp 4 lần.
4. **Kỹ năng đặc biệt của Mob & Chiêu thức AI:**
   - Trong [`Server/MobAi/Hybrid.c`](file:///d:/Roff.io/biggRoff.ioV2/Server/MobAi/Hybrid.c) và [`Server/System/PetalBehavior.c`](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c):
     - Các đòn bắn đạn gai, sóng xung kích và cánh hoa triệu hồi của mob Hyper/Omega đều lấy trực tiếp `RR_MOB_RARITY_SCALING[mob->rarity].damage`, tự động tăng gấp 4 lần uy lực.
5. **Giao diện hiển thị thông số (Mob Tooltip):**
   - Trong [`Client/Ui/Tooltip/Mob.c`](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Tooltip/Mob.c):
     - `RR_MOB_DATA[id].damage * RR_MOB_RARITY_SCALING[rarity].damage / 2;`
     - Tooltip khi rê chuột vào mob hoặc xem thông tin mob Hyper/Omega tự động cập nhật số damage mới gấp 4 lần chính xác.

---

## 4. Bằng chứng mã nguồn đã chỉnh sửa

File: [`Shared/StaticData.c`](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c)

```diff
 struct rr_mob_rarity_scale RR_MOB_RARITY_SCALING[rr_rarity_id_max] = {
     {1,        2.5,    1   }, // Common
     {2.4,      4.25,   1.2 }, // Unusual
     {6,        7.25,   1.5 }, // Rare
     {14.4,     12.5,   2   }, // Epic
     {40,       21.25,  2.8 }, // Legendary
     {192,      36.25,  4   }, // Mythic
     {2560,     61.5,   5.5 }, // Exotic
     {38400,    105,    7   }, // Ancient
-    {576000,   210,    8   }, // Hyper
-    {8640000,  525,    9   }, // Omega
+    {576000,   840,    10.4}, // Hyper (Dame x4: 210 * 4 = 840; Hitbox +30%: 8 * 1.30 = 10.4)
+    {8640000,  2100,   11.7}, // Omega (Dame x4: 525 * 4 = 2100; Hitbox +30%: 9 * 1.30 = 11.7)
 };
```

---

## 5. Bằng chứng biên dịch & Vận hành

### 5.1. Biên dịch Server (`build_server.sh`)
```
[  2%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### 5.2. Biên dịch Client WebAssembly (`build_client.sh`)
```
[  0%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  1%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 5.3. Trạng thái dịch vụ sau khi khởi động lại (`start-all.sh`)
```
Starting master server...
Starting game server (with auto-restart watchdog)...
Starting web server on port 8080...
Ports:
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   
LISTEN 0      4096             [::]:1234          [::]:*   
LISTEN 0      511                 *:55554            *:*   

Access:
  Local:   http://localhost:8080
  Public:  https://lorteria.tail94d283.ts.net/
Logs: /tmp/master.log /tmp/rrolf-server.log /tmp/http8080.log
```

---

## 6. Tuân thủ quy tắc người dùng
- **Quy tắc 1:** Đã tự động tạo báo cáo chi tiết có đầy đủ bằng chứng, thông số và log biên dịch trong thư mục `Save Completed and Corrected Tasks/`.
- **Quy tắc 2:** **Tuyệt đối không mở trình duyệt hoặc test game**, tuân thủ nghiêm ngặt chỉ thị của người dùng.
