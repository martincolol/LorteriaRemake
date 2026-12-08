# Báo Cáo: Cấu Hình Tỉ Lệ Spawn Mob Halloween, Khóa Xoay Render Cho Jack & Scythe, Tăng 1.5x Hitbox Scythe

**Thời gian thực hiện:** 17/10/2026  
**Quy tắc tuân thủ nghiêm ngặt:** Không test game nếu không yêu cầu; Tạo file báo cáo rõ ràng có bằng chứng.

---

## 1. Yêu Cầu Của Người Dùng
1. **Phân tầng tỉ lệ spawn (cao / thấp) trong bản đồ Halloween:**
   - **Common (tỉ lệ xuất hiện phổ biến nhất):** Pumpkin, Fossil
   - **Uncommon (tỉ lệ trung bình khá):** Halloween Spider, Halloween Bat, Ghost
   - **Rare (tỉ lệ thấp / hiếm):** Gravestone, Pumpkin Candy Bucket
   - **Epic (tỉ lệ rất thấp / cực hiếm):** Jack-o'-Lantern
2. **Cấu hình tỉ lệ rơi Petal CandyH:**
   - **Halloween Spider:** Rơi `candy_h` tỉ lệ bình thường (10%).
   - **Halloween Bat:** Rơi `candy_h` tỉ lệ bình thường (10%).
   - **Pumpkin Candy Bucket:** Rơi `candy_h` tỉ lệ cao hơn (40%).
   - **Jack-o'-Lantern:** Rơi `candy_h` tỉ lệ cao như Pumpkin Candy Bucket (40%) kèm `scythe` (15%).
3. **Cơ chế xoay render (No Render Rotation):**
   - **Jack-o'-Lantern:** Không xoay render khi quay hướng di chuyển (mặt luôn hướng thẳng về phía người chơi, tương tự Ghost).
   - **Petal Scythe:** Không xoay render khi quay hướng (luôn giữ góc cố định).
4. **Tăng kích thước Hitbox của Petal Scythe:**
   - Tăng thêm **1.5 lần** (từ `50.0f` lên `75.0f`), đồng bộ với render scaling.

---

## 2. Bằng Chứng Mã Nguồn (Code Evidence)

### 2.1. Phân tầng tỉ lệ spawn trong `Shared/StaticData.c`
File [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
```c
double RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    [rr_mob_id_pumpkin] = 50.0,             // Common
    [rr_mob_id_fossil] = 50.0,              // Common
    [rr_mob_id_halloween_spider] = 25.0,    // Uncommon
    [rr_mob_id_halloween_bat] = 25.0,       // Uncommon
    [rr_mob_id_ghost] = 20.0,               // Uncommon (cho phép spawn tự nhiên trong map)
    [rr_mob_id_gravestone] = 6.0,           // Rare
    [rr_mob_id_pumpkin_candy_bucket] = 6.0, // Rare
    [rr_mob_id_jack] = 1.5,                 // Epic
};
```

### 2.2. Điều chỉnh Loot Drop trong `Shared/StaticData.c`
File [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
```c
    {rr_mob_id_jack,                 rr_rarity_id_common, rr_rarity_id_max - 1, 120, 32.5f, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_candy_h, 0.40},{rr_petal_id_scythe, 0.15}}},
    {rr_mob_id_pumpkin_candy_bucket, rr_rarity_id_common, rr_rarity_id_max - 1, 120,  5.0f, 32.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_candy_h, 0.40}}},
    {rr_mob_id_halloween_bat,        rr_rarity_id_common, rr_rarity_id_max - 1,  32, 25.0f, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_fangs, 0.15},{rr_petal_id_candy_h, 0.10}}},
    {rr_mob_id_halloween_spider,     rr_rarity_id_common, rr_rarity_id_max - 1,  32, 25.0f, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_web, 0.15},{rr_petal_id_berry, 0.10},{rr_petal_id_candy_h, 0.10}}},
```

### 2.3. Khóa xoay Render cho Jack-o'-Lantern trong `Client/Renderer/RenderMob.c`
File [Client/Renderer/RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c):
```c
    if (mob->id != rr_mob_id_ghost && mob->id != rr_mob_id_jack)
        rr_renderer_rotate(renderer, physical->lerp_angle);
```
*Kết quả:* Jack-o'-Lantern không bị lộn ngược hay nghiêng ngả khi quay đầu hoặc đổi hướng di chuyển, mặt luôn hướng thẳng tự nhiên như Ghost.

### 2.4. Khóa xoay Render cho Petal Scythe trong `Client/Renderer/RenderPetal.c`
File [Client/Renderer/RenderPetal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderPetal.c):
```c
    if (petal->id == rr_petal_id_scythe)
    {
        // Petal scythe không xoay render khi quay hướng
    }
    else if (petal->id == rr_petal_id_missle)
        rr_renderer_rotate(renderer, physical->lerp_angle + M_PI / 3.0f);
    else
        rr_renderer_rotate(renderer, physical->lerp_angle);
```

### 2.5. Tăng Hitbox Petal Scythe thêm 1.5 lần và set `no_rotation` trong `Server/EntityAllocation.c`
File [Server/EntityAllocation.c](file:///d:/Roff.io/biggRoff.ioV2/Server/EntityAllocation.c):
```c
    else if (id == rr_petal_id_scythe)
    {
        rr_component_physical_set_radius(physical, 75.0f); // 50.0f * 1.5 = 75.0f
        petal->no_rotation = 1;                            // Khóa tự quay góc vật lý
    }
```
*Đồng bộ render:* Vì [RenderPetal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderPetal.c) tính toán `scale = physical->radius / 10`, khi bán kính tăng từ `50.0f` lên `75.0f`, cả hitbox va chạm lẫn hình ảnh render của Scythe đều phóng to chính xác 1.5 lần.

---

## 3. Biên Dịch & Trạng Thái Dịch Vụ
1. **Server:** `./build_server.sh` $\rightarrow$ `SERVER_BUILD_OK` (0 lỗi).
2. **Client:** `./build_client.sh` $\rightarrow$ `CLIENT_BUILD_OK` (0 lỗi).
3. **Cache-Buster:** Cập nhật `v=20261017183000` trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html).
4. **Khởi động dịch vụ:** `./start-all.sh` đã chạy và duy trì tiến trình qua daemon keepalive. Kiểm tra domain `https://lorteria.tail94d283.ts.net/` trả về **`HTTP/1.1 200 OK`**.
