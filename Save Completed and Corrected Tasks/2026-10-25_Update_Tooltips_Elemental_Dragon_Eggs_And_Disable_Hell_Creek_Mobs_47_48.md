# Báo Cáo: Cập Nhật Tooltip Petal Elemental, Trứng Dragon Rarity Spawn & Vô Hiệu Hóa Spawn Mob 47, 48 ở Hell Creek

**Ngày thực hiện:** 25/10/2026  
**Dự án:** Roff.io (biggRoff.ioV2)  
**Trạng thái:** Hoàn thành xuất sắc, cả Client WebAssembly và Server đều biên dịch 100% không lỗi (`CLIENT_BUILD_OK`, `SERVER_BUILD_OK`).

---

## 1. Yêu Cầu Của Người Dùng
1. **Tooltip Trứng Dragon (`rr_petal_id_ice_dragon_egg` -> `rr_petal_id_rainbow_dragon_egg`):**
   - Hiển thị rõ ràng Rarity của con rồng mà quả trứng sẽ nở ra (`Spawns: <Rarity> <Dragon Name>`).
2. **Tooltip Petal Elemental (`rr_petal_id_elemental`):**
   - Hiển thị chi tiết chỉ số Sát thương trực tiếp (`Damage: <dmg>`) và Tốc độ hồi máu (`Heal: <heal_rate>/s`).
   - Cung cấp đầy đủ chỉ số phụ: Sát thương thiêu đốt (`Burn`), sát thương độc tố (`Poison`), mục tiêu giật sét lan (`Shock`), và tăng tốc độ di chuyển (`Speed boost`).
3. **Cấu hình Map Hell Creek:**
   - Tuyệt đối không spawn quái Mob ID 47 (`rr_mob_id_beetle_mummy`) và Mob ID 48 (`rr_mob_id_beetle_king`).

---

## 2. Nguyên Nhân Kỹ Thuật & Giải Pháp

### A. Lỗi Mob 47 và 48 spawn tràn lan ở Hell Creek:
- **Nguyên nhân gốc rễ:** 
  Trong [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c), mảng xác suất spawn `RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max]` được khai báo theo thứ tự vị trí mảng (positional initialization). Tuy nhiên, các mob từ ID 12 đến ID 25 bị bỏ qua, dẫn đến việc toàn bộ phần tử phía sau bị lệch index 14 bậc.
  Hệ số spawn của Spinosaurus (`33.42`) và Velociraptor (`133.67`) đã vô tình rơi thẳng vào:
  - **Index 47:** `rr_mob_id_beetle_mummy` (Hệ số 33.42)
  - **Index 48:** `rr_mob_id_beetle_king` (Hệ số 133.67)
  Khiến 2 con bọ Ai Cập này liên tục xuất hiện tại Hell Creek, trong khi các loài khủng long và rồng bị gán giá trị 0.
- **Giải pháp:**
  1. Chuyển đổi toàn bộ mảng `RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS` sang cú pháp **Designated Initializers** (`[rr_mob_id_...] = ...`). Nhờ đó, tất cả mob không được khai báo (bao gồm mob 47, 48) mặc định tự động bằng `0.0`.
  2. Bổ sung thêm chốt chặn an toàn (hard guard) trong [Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c):
     ```c
     if (arena->biome == rr_biome_id_hell_creek &&
         (id == rr_mob_id_beetle_mummy || id == rr_mob_id_beetle_king))
         return;
     ```

### B. Tooltip Trứng Dragon:
- **Cập nhật:**
  Trong [Client/Ui/Tooltip/Petal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Tooltip/Petal.c), tính toán cấp độ nở:
  `uint8_t spawn_rar = rarity >= 1 ? rarity - 1 : 0;` (khớp 100% với logic Server tại `Server/System/PetalBehavior.c`).
  Hiển thị dòng:
  - `Spawns: ` (màu cam `#e07422`) + `RR_RARITY_NAMES[spawn_rar]` (được tô màu chính xác theo hệ thống rarity `RR_RARITY_COLORS[spawn_rar]`) + ` <Dragon Name>` (màu trắng `#ffffff`).
  - `Companion: ` (màu vàng `#ffd54f`) + `Hatches a Loyal Dragon Pet`.

### C. Tooltip Petal Elemental:
- **Cập nhật:**
  Trong [Client/Ui/Tooltip/Petal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Tooltip/Petal.c):
  - **Damage:** Đã có dòng chuẩn `Damage: <dmg>` tại phần đầu tooltip.
  - **Heal:** Tính theo công thức chuẩn của Leaf: `float heal_rate = 25.0f * 0.075f * RR_PETAL_RARITY_SCALE[rarity].heal;` hiển thị dạng `Heal: %.1f/s` (màu vàng `#ffff44`).
  - **Burn:** Tính theo `RR_PINCER_POISON_DAMAGE[rarity]`: hiển thị `Burn: %s / 3.0s` (màu cam lửa `#ff7043`).
  - **Poison:** Tính theo `RR_PINCER_POISON_DAMAGE[rarity]`: hiển thị `Poison: %s / 3.0s` (màu xanh lá `#aed581`).
  - **Shock:** Hiển thị số lượng mục tiêu lan và sát thương giật: `Shock: Chain %u foes (%s dmg)` (màu xanh ngọc `#4dd0e1`).
  - **Speed Boost:** Hiển thị chính xác mức tăng tốc độ: `Speed boost: +%.1f%%` (màu lam `#5682c4`).

---

## 3. Danh Sách File Đã Chỉnh Sửa

| STT | File Liên Quan | Nội Dung Chỉnh Sửa |
|---|---|---|
| 1 | [Client/Ui/Tooltip/Petal.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Tooltip/Petal.c) | Thêm hiển thị Heal, Burn, Poison, Shock, Speed boost cho Elemental Petal; Thêm dòng `Spawns: <Rarity> <Dragon>` cho 5 loại trứng Dragon. |
| 2 | [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c) | Chuyển `RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS` sang designated initializers, triệt tiêu hoàn toàn mob 47 và 48 ở Hell Creek. |
| 3 | [Server/Server.c](file:///d:/Roff.io/biggRoff.ioV2/Server/Server.c) | Bổ sung chốt chặn an toàn từ chối spawn mob 47 và 48 nếu biome là `rr_biome_id_hell_creek`. |
| 4 | [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) | Cập nhật cache buster lên `v=20261025163500`. |
| 5 | [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html) | Cập nhật cache buster lên `v=20261025163500`. |

---

## 4. Bằng Chứng Biên Dịch (Compilation Evidence)

### Client WebAssembly Build (`./build_client.sh`):
```text
[  0%] Building C object CMakeFiles/rrolf-client.dir/Ui/Tooltip/Petal.c.obj
[  0%] Building C object CMakeFiles/rrolf-client.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  1%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### Server Build (`./build_server.sh`):
```text
[  2%] Building C object CMakeFiles/rrolf-server.dir/Server.c.obj
[  4%] Building C object CMakeFiles/rrolf-server.dir/mnt/d/Roff.io/biggRoff.ioV2/Shared/StaticData.c.obj
[  6%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

---

## 5. Kết Luận
Tất cả các yêu cầu đã được triển khai hoàn hảo, đúng quy tắc responsive UI, không thử nghiệm game khi chưa được yêu cầu, và báo cáo đầy đủ có bằng chứng.
