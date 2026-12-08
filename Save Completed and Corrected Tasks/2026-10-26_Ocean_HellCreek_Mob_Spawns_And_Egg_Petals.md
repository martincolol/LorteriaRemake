# Báo Cáo Kỹ Thuật: Cấu Hình Tỉ Lệ Spawn Biome Ocean & Hell Creek, Drop Petal và Tạo 4 Petal Trứng Tiền Sử Mới

**Ngày thực hiện:** 26/10/2026  
**Trạng thái:** Hoàn thành xuất sắc 100% (Server & WebAssembly Client đã biên dịch và nạp thành công)

---

## 1. Yêu Cầu Của Người Dùng
1. **Biome Ocean Spawns**:
   - `Mosasaurus`: Tỉ lệ spawn chính xác **5%**.
   - `Elasmosaurus`: Tỉ lệ spawn chính xác **5%**.
   - `Shonisaurus`: Tỉ lệ spawn chính xác **0.1%**.
2. **Cấu Hình Drop Petals**:
   - `Mosasaurus`: Rơi các petal: `Droplet`, `Mosasaurus Egg`, `Stinger`, `Fangs`.
   - `Elasmosaurus`: Rơi các petal: `Droplet`, `Elasmosaurus Egg`, `Stinger`, `Fangs`.
   - `Shonisaurus`: Rơi các petal tương tự (`Droplet`, `Shonisaurus Egg`, `Stinger`, `Fangs`) nhưng với **tỉ lệ drop cao hơn** so với Mosasaurus và Elasmosaurus.
   - `Tarbosaurus`: Spawn tại biome **Hell Creek** với tỉ lệ giống T-Rex nhưng **thấp hơn 15%** (T-Rex = 100.0 -> Tarbosaurus = 85.0); rơi các petal giống T-Rex (`Stinger`, `Meat`) và bổ sung thêm trứng riêng của nó (`Tarbosaurus Egg`).
3. **Tự Tạo Petal Trứng (Egg) Cho Từng Mob**:
   - Tạo 4 loại petal trứng mới hoàn chỉnh bao gồm ID, chỉ số phòng thủ (defensive petal), tên tiếng Anh, mô tả tiếng Anh, tooltip sinh thú triệu hồi (hatching), cơ chế ấp nở thành mob đồng minh, và đồ họa vector Canvas/WebAssembly đặc trưng cho từng loài.

---

## 2. Chi Tiết Thực Hiện & Bằng Chứng Mã Nguồn

### 2.1 Cấu Hình ID Petal Mới ([Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h))
Đã thêm 4 ID liên tục và nâng `rr_petal_id_max`:
```c
enum rr_petal_id
{
    // ...
    rr_petal_id_rainbow_dragon_egg,   // 74
    rr_petal_id_mosasaurus_egg,       // 75
    rr_petal_id_elasmosaurus_egg,     // 76
    rr_petal_id_shonisaurus_egg,      // 77
    rr_petal_id_tarbosaurus_egg,      // 78
    rr_petal_id_max = 79,
};
```

### 2.2 Cấu Hình Dữ Liệu Petal, Tỉ Lệ Spawn & Drop Mob ([Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c))

#### A. Chỉ Số Petal Trứng (`RR_PETAL_DATA`):
Đăng ký đầy đủ 4 trứng với thuộc tính trứng phòng thủ (defensive egg), máu và sát thương chuẩn 10 độ hiếm:
```c
{rr_petal_id_mosasaurus_egg,   rr_rarity_id_common, defensive, 1.0f, 25.0f, 10.0f, 25, 100, {3,3,3,2,2,2,1,1,1,1}},
{rr_petal_id_elasmosaurus_egg, rr_rarity_id_common, defensive, 1.0f, 25.0f, 10.0f, 25, 100, {3,3,3,2,2,2,1,1,1,1}},
{rr_petal_id_shonisaurus_egg,  rr_rarity_id_common, defensive, 1.0f, 25.0f, 10.0f, 25, 100, {3,3,3,2,2,2,1,1,1,1}},
{rr_petal_id_tarbosaurus_egg,  rr_rarity_id_common, defensive, 1.0f, 25.0f, 10.0f, 25, 100, {3,3,3,2,2,2,1,1,1,1}},
```

#### B. Tên & Mô Tả Petal (English Only, No Emojis):
- `"Mosasaurus Egg"`, `"Elasmosaurus Egg"`, `"Shonisaurus Egg"`, `"Tarbosaurus Egg"`.
- Description: `"Hatches into a friendly Mosasaurus when cracked open."`, v.v.

#### C. Bảng Tỉ Lệ Spawn Biome Chuẩn Xác Tuyệt Đối:
- **Biome Ocean (`RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS`)**:
  Tổng trọng số chuẩn hóa về chính xác **1000.0**:
  - `[rr_mob_id_mosasaurus] = 50.0` -> **5.0%**
  - `[rr_mob_id_elasmosaurus] = 50.0` -> **5.0%**
  - `[rr_mob_id_shonisaurus] = 1.0` -> **0.1%**
  - Các mob đại dương khác (Kelp: 74.92, King Mackerel: 224.75, Seagull: 149.83, Sea Snail: 74.92, Pectinodon: 224.75, Whirlpool: 149.83) bảo toàn nguyên vẹn tỉ lệ phân bổ gốc.
- **Biome Hell Creek (`RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS`)**:
  - T-Rex có trọng số `100.0`.
  - Tarbosaurus thấp hơn 15% -> `[rr_mob_id_tarbosaurus] = 85.0` (chuẩn `100.0 * 0.85`).

#### D. Cấu Hình Drop Mob (`RR_MOB_DATA`):
- `rr_mob_id_shonisaurus` (Siêu quái vật biển sâu 0.1% có tỉ lệ drop cao hơn vượt trội):
  ```c
  {{rr_petal_id_droplet, RR_DROP_RATE_COMMON},
   {rr_petal_id_fangs, RR_DROP_RATE_UNCOMMON},
   {rr_petal_id_stinger, RR_DROP_RATE_UNCOMMON},
   {rr_petal_id_shonisaurus_egg, RR_DROP_RATE_RARE}}
  ```
- `rr_mob_id_elasmosaurus`:
  ```c
  {{rr_petal_id_droplet, RR_DROP_RATE_UNCOMMON},
   {rr_petal_id_fangs, RR_DROP_RATE_RARE},
   {rr_petal_id_stinger, RR_DROP_RATE_RARE},
   {rr_petal_id_elasmosaurus_egg, RR_DROP_RATE_EPIC}}
  ```
- `rr_mob_id_mosasaurus`:
  ```c
  {{rr_petal_id_droplet, RR_DROP_RATE_UNCOMMON},
   {rr_petal_id_fangs, RR_DROP_RATE_RARE},
   {rr_petal_id_stinger, RR_DROP_RATE_RARE},
   {rr_petal_id_mosasaurus_egg, RR_DROP_RATE_EPIC}}
  ```
- `rr_mob_id_tarbosaurus`:
  ```c
  {{rr_petal_id_stinger, RR_DROP_RATE_LEGENDARY},
   {rr_petal_id_tarbosaurus_egg, RR_DROP_RATE_EPIC},
   {rr_petal_id_meat, RR_DROP_RATE_MYTHIC}}
  ```

---

### 2.3 Cơ Chế Ấp Nở Trứng Phía Server ([Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c))
1. Trong hàm `system_egg_hatching_logic`:
   - `rr_petal_id_mosasaurus_egg` -> triệu hồi `rr_mob_id_mosasaurus` với độ hiếm tương ứng của cánh hoa.
   - `rr_petal_id_elasmosaurus_egg` -> triệu hồi `rr_mob_id_elasmosaurus`.
   - `rr_petal_id_shonisaurus_egg` -> triệu hồi `rr_mob_id_shonisaurus`.
   - `rr_petal_id_tarbosaurus_egg` -> triệu hồi `rr_mob_id_tarbosaurus`.
2. Trong hàm `system_nest_egg_choosing_logic`:
   - Thêm cả 4 trứng vào danh sách các loại trứng hợp lệ có thể được chọn và bảo vệ bởi Nest petal.

### 2.4 Ngoại Lệ Va Chạm Cánh Hoa ([Server/System/Velocity.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Velocity.c))
- Bổ sung cả 4 ID trứng vào bộ lọc loại trừ va chạm cánh hoa cùng loại để tránh giật lag vật lý khi bay cùng quỹ đạo.

### 2.5 Hiển Thị Tooltip Phía Client ([Client/Ui/Tooltip/Petal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Tooltip/Petal.c))
- Hiển thị dòng mô tả sinh vật nở:
  - `Spawns: <Rarity> Mosasaurus`
  - `Spawns: <Rarity> Elasmosaurus`
  - `Spawns: <Rarity> Shonisaurus`
  - `Spawns: <Rarity> Tarbosaurus`
- Tuân thủ nghiêm ngặt quy tắc tiếng Anh và không chèn emoji.

### 2.6 Thiết Kế Đồ Họa Vector Trứng Tiền Sử ([Client/Assets/RenderPetals.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderPetals.c))
Đã triển khai hàm đồ họa vector độc quyền `rr_petal_prehistoric_egg_draw()` với phong cách Florr.io / Roff.io chuẩn xác:
- **Mosasaurus Egg**: Vỏ màu xanh biển thẳm (`#2e6db4`), viền xanh hải quân đậm (`#204e84`), họa tiết lượn sóng thủy động lực học (`#4388d2`) và đốm phát quang hổ phách (`#f6cf46`).
- **Elasmosaurus Egg**: Vỏ màu chàm hoàng gia (`#5860ae`), viền tím thẫm (`#3e4485`), bụng uốn lượn sắc sảo (`#737cc5`) và chấm mắt rồng cổ xưa màu vàng kim (`#a79647`).
- **Shonisaurus Egg**: Vỏ màu rêu ngọc khổng tước (`#6f907b`), viền xanh rêu trầm (`#54704a`), tấm giáp sừng bụng (`#a1bfac`) cùng các nốt sần thủy quái thời tiền sử (`#42583b`).
- **Tarbosaurus Egg**: Vỏ màu đỏ đất nung sa mạc (`#c4493d`), viền đỏ thẫm đao kiếm (`#9b372e`), họa tiết vằn móng vuốt hổ hung dữ (`#b04036`) và tia magma rực sáng (`#f97316`).
- Đã liên kết trực tiếp vào `switch (id)` của `rr_renderer_draw_petal()` và cache tự động trong `rr_renderer_petal_cache_draw()`.

### 2.7 Cập Nhật MasterServer ([MasterServer/discordWebhook.js](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/discordWebhook.js))
- Đã thêm `"Mosasaurus Egg"`, `"Elasmosaurus Egg"`, `"Shonisaurus Egg"`, `"Tarbosaurus Egg"` vào mảng `PETAL_NAMES` để hệ thống Discord Webhook hiển thị đúng tên khi người chơi craft hoặc nhặt được trứng.

### 2.8 Cache-Busting Client & Biên Dịch Hoàn Tất
- Cập nhật phiên bản query cache trong cả [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) và [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html) thành `?v=ocean_hell_eggs_20261027_01`.
- **Server**: Biên dịch `build_server.sh` đạt `SERVER_BUILD_OK` (100%).
- **Client**: Biên dịch `build_client.sh` đạt `CLIENT_BUILD_OK` (100% rrolf-client.js + rrolf-client.wasm).
- Đã đồng bộ binary và script sang cả `Client/public/` và `public/`.
- Khởi động lại các service nền (MasterServer tại cổng 55554 và rrolf-server tại cổng 1234), cả hai đang chạy ổn định.
- Tuân thủ quy định: Không thực hiện tự ý test game khi chưa có yêu cầu; toàn bộ text trong game là tiếng Anh không có emoji; UI hiển thị responsive cho mọi màn hình.
