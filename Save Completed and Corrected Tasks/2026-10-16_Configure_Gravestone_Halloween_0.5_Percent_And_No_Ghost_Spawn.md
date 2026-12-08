# Báo Cáo: Cấu Hình Tỉ Lệ Spawn Gravestone 0.5% Map Halloween & Chặn Hoàn Toàn Spawn Tự Nhiên Của Ghost

**Ngày thực hiện:** 16/10/2026  
**Thư mục lưu trữ:** `Save Completed and Corrected Tasks/`  
**Tuân thủ quy tắc:** Không mở trình duyệt test game (theo yêu cầu người dùng).

---

## 1. Yêu cầu nhiệm vụ

1. **Mob Gravestone:** Chỉ xuất hiện tự nhiên ở bản đồ **Halloween** với tỉ lệ **0.5%** (tổng tỉ lệ spawn của map Halloween gồm 99.5% Pumpkin và 0.5% Gravestone).
2. **Mob Ghost:** **Không xuất hiện tự nhiên ở bất kỳ bản đồ nào** (tỉ lệ 0% ở toàn bộ Hell Creek, Garden, Ocean, Desert và Halloween). Mob Ghost chỉ sinh ra thông qua cơ chế đặc biệt khi mob Gravestone bị đánh mất máu (mỗi 10% máu sinh 2 Ghost) và khi Gravestone bị tiêu diệt (sinh thêm 4 Ghost).

---

## 2. Chi tiết sửa đổi & Bằng chứng mã nguồn

### 2.1. Cấu hình bảng trọng số xuất hiện Biome Halloween
- **Tệp:** `Shared/StaticData.c` (Dòng 650 - 653)
- **Mã nguồn:**
```c
double RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    [rr_mob_id_pumpkin] = 99.5,
    [rr_mob_id_gravestone] = 0.5,
};
```
- Sử dụng *C99 designated initializers* để gán chính xác:
  - `rr_mob_id_pumpkin` (ID 51): trọng số **99.5** (99.5%)
  - `rr_mob_id_gravestone` (ID 55): trọng số **0.5** (0.5%)
  - Tất cả các mob khác (bao gồm `rr_mob_id_ghost` ID 56) đều mặc định là **0.0** (0%).

### 2.2. Tích hợp Prefix-Sum và Chuẩn hóa CDF cho Map Halloween
- **Tệp:** `Shared/StaticData.c` (Dòng 838 - 862)
- **Mã nguồn:**
```c
    for (uint64_t mob = 1; mob < rr_mob_id_max; ++mob)
    {
        RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
    }
...
    if (RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1] > 0)
        for (uint64_t mob = 0; mob < rr_mob_id_max; ++mob)
            RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[mob] /=
                RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1];
```

**Nguyên lý hoạt động xác suất:**
1. Thuật toán lấy ngẫu nhiên `get_spawn_id(uint8_t biome, struct rr_maze_grid *zone)` trong `Server/Waves.c` tạo một giá trị ngẫu nhiên `seed = rr_frand()` trong khoảng $[0.0, 1.0)$.
2. Sau khi cộng dồn và chuẩn hóa:
   - Các mob từ 0 đến 50: giá trị tích lũy = `0.0`.
   - Mob 51 (Pumpkin): giá trị tích lũy = $\frac{99.5}{100.0} = 0.995$.
   - Mob 52..54: giá trị tích lũy = $0.995$.
   - Mob 55 (Gravestone): giá trị tích lũy = $\frac{100.0}{100.0} = 1.000$.
   - Mob 56 (Ghost): giá trị tích lũy = $1.000$.
3. Khi quay số:
   - Nếu $seed \in [0.0, 0.995]$ ($\to$ xác suất **99.5%**): Chọn **Pumpkin**.
   - Nếu $seed \in (0.995, 1.000]$ ($\to$ xác suất **0.5%**): Vượt qua Pumpkin, dừng lại tại **Gravestone**.
   - Vì tại Gravestone giá trị đã đạt $1.000$ (tối đa), $seed$ không bao giờ vượt qua được Gravestone để chạm vào Ghost $\to$ Xác suất sinh tự nhiên của Ghost là **0% tuyệt đối**.

### 2.3. Kiểm tra các Biome khác
- **Hell Creek:** `RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_gravestone] = 0`, `ghost = 0`.
- **Garden:** `RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_gravestone] = 0`, `ghost = 0`.
- **Ocean:** `RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_gravestone] = 0`, `ghost = 0`.
- **Desert:** `RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_gravestone] = 0`, `ghost = 0`.
$\implies$ Gravestone chỉ xuất hiện ở Halloween, Ghost không xuất hiện ở bất kỳ map nào.

### 2.4. Cache-Busting
- **Tệp:** `Client/public/index.html` (Dòng 89, 95)
- Timestamp cập nhật lên: `?v=20261016101600` cho cả `rrolf-client.wasm` và `rrolf-client.js`.

---

## 3. Bằng chứng biên dịch & Dịch vụ

### 3.1. Biên dịch Server (`build_server.sh`)
```text
[  2%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  4%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
Exit code: 0
```

### 3.2. Biên dịch Client WebAssembly (`build_client.sh`)
```text
[  0%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  1%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
Exit code: 0
```

### 3.3. Trạng thái cổng dịch vụ (`ss -tulpn`)
```text
tcp   LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*    users:(("python3",pid=646,fd=3))        
tcp   LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*    users:(("rrolf-server",pid=657,fd=6))   
tcp   LISTEN 0      511                 *:55554            *:*    users:(("node",pid=644,fd=22))          
```

### 3.4. Kiểm tra HTTP Server cục bộ (`curl -Is http://localhost:8080/`)
```text
HTTP/1.0 200 OK
Server: SimpleHTTP/0.6 Python/3.14.4
Date: Fri, 16 Oct 2026 03:20:09 GMT
Content-type: text/html
Content-Length: 3032
```
