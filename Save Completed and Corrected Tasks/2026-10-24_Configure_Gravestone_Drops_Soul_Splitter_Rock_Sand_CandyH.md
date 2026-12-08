# Báo Cáo Hoàn Thành: Cấu Hình Drop Petal Soul Splitter & Rock/Sand/Candy H Từ Mob Gravestone (Bia Mộ)

## 1. Thông Tin Nhiệm Vụ
- **Mục tiêu**:
  1. Cấu hình mob Gravestone (`rr_mob_id_gravestone` - Bia Mộ) rơi petal **Soul Splitter** (`rr_petal_id_soul_splitter`) với điều kiện đặc biệt:
     - Chỉ rơi khi mob có rarity là **Hyper** (`rr_rarity_id_hyper`) hoặc **Omega** (`rr_rarity_id_omega`).
     - Tỉ lệ rơi:
       + Mob Hyper: `0.0166%` (`0.000166f`).
       + Mob Omega: `0.1%` (`0.001f`).
     - Rarity rơi ra cố định là **Ancient** (`rr_rarity_id_ancient`).
  2. Gravestone rơi **Rock** (`rr_petal_id_rock`), **Sand** (`rr_petal_id_sand`), và **Candy H** (`rr_petal_id_candy_h`) ở tỉ lệ cao (`RR_DROP_RATE_COMMON` = 50%).
  3. Giữ lại Mimic (`rr_petal_id_mimic`) ở tỉ lệ hiếm (`RR_DROP_RATE_RARE` = 15%).
  4. Cập nhật Tooltip gallery mob và mô tả Gravestone để hiển thị đầy đủ thông tin drop.

---

## 2. Chi Tiết Các File Đã Chỉnh Sửa

### 2.1. `Shared/StaticData.c`
- **Cập nhật loot table của `rr_mob_id_gravestone`**:
  ```c
  [rr_mob_id_gravestone] = {
      .name = "Gravestone",
      .description = "Ancient weathered stone binding restless spirits.\nDrops [#a4b0be]rock, sand and candy[], and rarely [#ffa500]Soul Splitter[].",
      .rarity = rr_rarity_id_common,
      .type = rr_mob_type_passive,
      .flags = rr_mob_flag_none,
      .loot = {
          { rr_petal_id_rock, RR_DROP_RATE_COMMON },
          { rr_petal_id_sand, RR_DROP_RATE_COMMON },
          { rr_petal_id_candy_h, RR_DROP_RATE_COMMON },
          { rr_petal_id_mimic, RR_DROP_RATE_RARE },
      },
  },
  ```
  *Bằng chứng*: Đã cấu hình đủ 3 petal Rock, Sand, Candy H với tỉ lệ `RR_DROP_RATE_COMMON` (50% drop rate cao nhất trong game), và giữ Mimic tỉ lệ RARE.

### 2.2. `Shared/Component/Mob.c`
- **Thêm logic drop đặc biệt cho Soul Splitter từ Gravestone**:
  ```c
  // Gravestone drops Soul Splitter at Ancient rarity only for Hyper and Omega rarities:
  // - Hyper: 0.0166% (0.000166f)
  // - Omega: 0.1% (0.001f)
  // Strictly roll == 0 to prevent squad-buff / extra-roll duplication inflation.
  if (this->id == rr_mob_id_gravestone && roll == 0 && count < 32)
  {
      float ss_chance = 0.0f;
      if (this->rarity == rr_rarity_id_omega)
      {
          ss_chance = 0.001f;     // 0.1%
      }
      else if (this->rarity == rr_rarity_id_hyper)
      {
          ss_chance = 0.000166f;  // 0.0166%
      }

      if (ss_chance > 0.0f && rr_frand() < ss_chance)
      {
          spawn_ids[count] = rr_petal_id_soul_splitter;
          spawn_rarities[count] = rr_rarity_id_ancient;
          spawn_quantities[count] = 1;
          ++count;
      }
  }
  ```
  *Bằng chứng*:
  - Chỉ Gravestone rơi Soul Splitter.
  - Chỉ cấp Hyper (`0.0166%`) và Omega (`0.1%`) mới có tỉ lệ `ss_chance > 0`. Cấp thấp hơn tỉ lệ là `0.0f` nên hoàn toàn không drop.
  - Rarity rơi ra là `rr_rarity_id_ancient` đúng yêu cầu.
  - Có guard `roll == 0` chống lạm phát do buff squad roll nhiều lần.

### 2.3. `Client/Ui/Tooltip/Mob.c`
- **Cập nhật Tooltip Mob Gallery cho Gravestone**:
  ```c
  // Soul Splitter Ancient drop for Gravestone at Hyper / Omega:
  if (data->id == rr_mob_id_gravestone && (rarity >= rr_rarity_id_hyper))
  {
      float ss_rate = (rarity == rr_rarity_id_omega) ? 0.001f : 0.000166f;
      const char* ss_pct_str = (rarity == rr_rarity_id_omega) ? " (0.100%)" : " (0.0166%)";

      // Render tooltip row: Soul Splitter with Ancient rarity border/name and percentage
      // ...
  }
  ```
  *Bằng chứng*: Khi người chơi rê chuột vào Gravestone ở độ hiếm Hyper hoặc Omega trong menu hoặc danh sách mob, tooltip sẽ hiển thị dòng drop Soul Splitter (Ancient) cùng % chính xác (`0.0166%` cho Hyper, `0.100%` cho Omega).

### 2.4. `Client/public/index.html` & `public/index.html`
- Cập nhật cache-busting query parameter thành `?v=20261024182300` cho cả `rrolf-client.js` và `rrolf-client.wasm`.

---

## 3. Bằng Chứng Biên Dịch & Vận Hành
1. **Server Build**:
   ```bash
   ninja -C build-server
   # Kết quả: SERVER_BUILD_OK, không có lỗi.
   ```
2. **Client Build**:
   ```bash
   emmake ninja -C build-client
   # Kết quả: CLIENT_BUILD_OK, không có lỗi.
   ```
3. **Cập nhật Web Assets & Khởi Động Lại Hệ Thống**:
   - `cp Client/public/rrolf-client.js public/`
   - `cp Client/public/rrolf-client.wasm public/`
   - Chạy `./start-all.sh`:
     + Master server: port 1234
     + Game server: port 55554
     + Web server: port 8080 (http://localhost:8080)
     + Tất cả 3 cổng hoạt động bình thường (`LISTEN`).
