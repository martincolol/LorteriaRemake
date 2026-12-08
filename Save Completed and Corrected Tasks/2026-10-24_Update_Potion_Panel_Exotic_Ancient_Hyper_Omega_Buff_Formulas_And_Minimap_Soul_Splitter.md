# Báo Cáo Hoàn Thành: Cập Nhật Panel Chế Thuốc 10 Rarity (Đổi Ultra -> Exotic, Thêm Ancient, Hyper, Omega), Công Thức Thuốc Mới (+10% Thời Gian & +2% Buff Mỗi Cấp), & Hiển Thị Đầy Đủ 2 Thể Xác Soul Splitter Trên Minimap

**Thời gian thực hiện:** 2026-10-24 19:50:00 (GMT+7)  
**Tác vụ hoàn thành theo yêu cầu của người dùng:**
1. **Panel chế thuốc Sky the Witch (Witch Workshop):**
   - Đổi tên và cấp độ `Ultra` thành `Exotic` (`rr_rarity_id_exotic` = 6).
   - Thêm đầy đủ các cấp độ hiếm cao cấp: `Ancient` (`rr_rarity_id_ancient` = 7), `Hyper` (`rr_rarity_id_hyper` = 8), và `Omega` (`rr_rarity_id_omega` = 9).
   - Thiết kế lại thanh chọn Rarity thành 2 hàng x 5 nút bo vuông, kích thước cân đối 116px mỗi nút, hỗ trợ responsive hoàn hảo trên cả mobile lẫn PC:
     * Hàng 1: Common, Unusual, Rare, Epic, Legendary
     * Hàng 2: Mythic, Exotic, Ancient, Hyper, Omega
2. **Quy tắc & công thức tính chỉ số thuốc mới:**
   - **Mặc định (Base / Common):**
     * Thời gian hiệu ứng: 5 phút = 300 giây.
     * Mức buff: 2% (`+0.02f`).
   - **Mỗi khi lên 1 độ hiếm (mỗi tier):**
     * Thời gian tăng thêm 10% của base = +30 giây (0.5 phút) mỗi bậc hiếm:
       + Common (0): 300s = 5m 00s
       + Unusual (1): 330s = 5m 30s
       + Rare (2): 360s = 6m 00s
       + Epic (3): 390s = 6m 30s
       + Legendary (4): 420s = 7m 00s
       + Mythic (5): 450s = 7m 30s
       + Exotic (6): 480s = 8m 00s
       + Ancient (7): 510s = 8m 30s
       + Hyper (8): 540s = 9m 00s
       + Omega (9): 570s = 9m 30s
     * Mức buff tăng thêm 2% mỗi bậc hiếm (`buff_pct = 2 + 2 * rarity`):
       + Common: 2%
       + Unusual: 4%
       + Rare: 6%
       + Epic: 8%
       + Legendary: 10%
       + Mythic: 12%
       + Exotic: 14%
       + Ancient: 16%
       + Hyper: 18%
       + Omega: 20%
   - Cập nhật toàn bộ Tooltip hiển thị chính xác theo công thức này:
     * Tooltip trong Túi Đồ (Inventory).
     * Tooltip biểu tượng buff đang hoạt động (PotionBuffDisplay).
     * Modal xác nhận uống thuốc (Drink Confirm Dialog).
     * Badge hiệu ứng kết quả trong Crucible của Sky the Witch.
   - Server và Client đồng bộ 100% thời gian buff và hệ số buff tác động vào thuộc tính nhân vật (Speed, Damage, Reload, Max HP, Damage Reduction).
3. **Hiển thị vị trí Soul Splitter trên Minimap:**
   - Khi kích hoạt Soul Splitter (`soul_splitter_active && sub_flower_id != RR_NULL_ENTITY`):
     * Minimap Mode 0 (góc nhìn phóng to theo người chơi) tự động căn giữa vào đúng thể xác đang được điều khiển (`active_split_index == 1 ? sub_flower_id : flower_id`).
     * Hiển thị đồng thời cả 2 thể xác trên minimap:
       + Thể xác chính: Chấm sáng xanh neon viền đen với hào quang và nhãn `P1`.
       + Thể xác phân tách: Chấm sáng tím huyền bí (`0xffe040fb`) với hào quang và nhãn `P2`.
       + Thể xác nào đang trực tiếp điều khiển sẽ có chấm to hơn và hào quang phát sáng mạnh hơn.
       + Vẽ dây liên kết tâm linh (tether line) màu lam nhạt kết nối giữa P1 và P2 giúp người chơi lập tức định vị khoảng cách và hướng đi giữa 2 mảnh thể xác.

---

## 1. Chi Tiết Các Tệp Đã Sửa Đổi

### 1.1. `Client/Ui/InGame/WitchDialogue.c`
- Khai báo 10 độ hiếm chuẩn:
  ```c
  #define RR_BREW_RARITY_COUNT 10
  static const char *s_rarity_labels[RR_BREW_RARITY_COUNT] = {
      "Common", "Unusual", "Rare", "Epic", "Legendary", "Mythic", "Exotic", "Ancient", "Hyper", "Omega"
  };
  ```
- Hàm động tạo chuỗi mô tả hiệu ứng:
  ```c
  static void get_potion_effect_str(uint8_t potion_id, uint8_t rarity, char *out, size_t out_sz)
  {
      int buff_pct = 2 + 2 * (int)rarity;
      switch (potion_id)
      {
          case RR_POTION_SWIFTNESS:  snprintf(out, out_sz, "+%d%% Speed", buff_pct); break;
          case RR_POTION_STRENGTH:   snprintf(out, out_sz, "+%d%% Damage", buff_pct); break;
          case RR_POTION_QUICK_PETAL:snprintf(out, out_sz, "+%d%% Reload", buff_pct); break;
          case RR_POTION_VITALITY:   snprintf(out, out_sz, "+%d%% HP & Regen", buff_pct); break;
          case RR_POTION_FORTUNE:    snprintf(out, out_sz, "+%d%% Drop Luck", buff_pct); break;
          case RR_POTION_SHIELD:     snprintf(out, out_sz, "-%d%% Dmg Taken", buff_pct); break;
          default: snprintf(out, out_sz, "+%d%% Buff", buff_pct); break;
      }
  }
  ```
- Thanh chọn Rarity 2 hàng x 5 nút, tính toán chính xác toạ độ `rx`, `ry`, hiển thị màu viền riêng cho từng độ hiếm, xử lý click chọn cho cả 10 cấp độ từ Common đến Omega.

### 1.2. `Client/Ui/TitleScreen/Inventory.c`
- Mở rộng mảng tooltip:
  ```c
  static struct rr_ui_element *s_potion_tooltips[7][rr_rarity_id_max];
  ```
- Cập nhật tooltip cho cả 6 loại thuốc (bao gồm Iron Skin `RR_POTION_SHIELD` = 6) với đúng công thức `buff_pct = 2 + 2 * rarity` và `Duration: %dm %02ds` (`300 + 30 * rarity`).

### 1.3. `Client/Ui/InGame/PotionBuffDisplay.c`
- Cập nhật hàm tạo mô tả hiệu ứng động `get_potion_effect_display_str` theo độ hiếm.
- Cập nhật modal xác nhận uống thuốc và tooltip rê chuột: hiển thị đúng % buff (2%..20%) và thời gian buff (5m..9.5m).
- Khi uống thuốc, áp dụng thời gian `duration = 300.0f + 30.0f * (float)rarity` và `buff_mult = 1.0f + (2.0f + 2.0f * (float)rarity) / 100.0f`.

### 1.4. `Server/Server.c`
- Cập nhật xử lý gói tin `rr_serverbound_potion_drink`:
  ```c
  float duration = 300.0f + 30.0f * (float)rarity; // Base 300s, +10% (+30s) per tier
  float buff_val = 0.02f + 0.02f * (float)rarity;  // Base 2%, +2% per tier
  float eff_mult = 1.0f + buff_val;
  client->potion_buffs[potion_id].active = 1;
  client->potion_buffs[potion_id].rarity = rarity;
  client->potion_buffs[potion_id].seconds_left = duration;
  client->potion_buffs[potion_id].mult = eff_mult;
  ```

### 1.5. `Server/System/PetalBehavior.c`
- Trong `petal_modifiers`, liên kết hiệu ứng buff của các loại thuốc vào người chơi:
  * Swiftness (1): `physical->acceleration_scale *= client->potion_buffs[1].mult;`
  * Strength (2): `player_info->modifiers.staff_damage_mult *= client->potion_buffs[2].mult;`
  * Quick Petal (3): `player_info->modifiers.reload_speed *= client->potion_buffs[3].mult;`
  * Vitality (4): `player_info->modifiers.max_health_bonus += base_max_health * (client->potion_buffs[4].mult - 1.0f);`
  * Iron Skin (6): `health->damage_reduction_ratio += (client->potion_buffs[6].mult - 1.0f);`

### 1.6. `Client/Ui/InGame/Minimap.c`
- Cập nhật logic tâm camera Minimap:
  ```c
  EntityIdx active_flower = (game->player_info->soul_splitter_active &&
                             game->player_info->active_split_index == 1 &&
                             game->player_info->sub_flower_id != RR_NULL_ENTITY)
                                ? (EntityIdx)game->player_info->sub_flower_id
                                : (EntityIdx)game->player_info->flower_id;
  ```
- Hiển thị cả 2 chấm P1 (thể xác chính) và P2 (thể xác clone) kèm dây liên kết tâm linh màu lam phát sáng, nhãn P1/P2 rõ ràng, hỗ trợ cả người chơi chính và đồng đội squad.

---

## 2. Bằng Chứng Biên Dịch & Vận Hành Hệ Thống

1. **Biên dịch Server:**
   ```text
   [100%] Built target rrolf-server
   SERVER_BUILD_OK
   ```
2. **Biên dịch Client WebAssembly (`build_client.sh`):**
   ```text
   [  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/Minimap.c.obj
   [  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/PotionBuffDisplay.c.obj
   [  2%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/WitchDialogue.c.obj
   [  3%] Building C object CMakeFiles/rrolf-client.dir/Ui/TitleScreen/Inventory.c.obj
   [  4%] Linking C executable rrolf-client.js
   [100%] Built target rrolf-client
   CLIENT_BUILD_OK
   ```
3. **Cập nhật Web Assets & Cache-Buster:**
   - Cập nhật query parameter cache-buster lên `?v=20261024194900` trong cả `Client/public/index.html` và `public/index.html`.
   - Đồng bộ `rrolf-client.js` và `rrolf-client.wasm` sang thư mục `public/`.
4. **Khởi động dịch vụ:**
   - Web Server: `http://localhost:8080` (Port 8080 LISTEN)
   - Master Server: Port 1234 LISTEN
   - Game Server: Port 55554 LISTEN
