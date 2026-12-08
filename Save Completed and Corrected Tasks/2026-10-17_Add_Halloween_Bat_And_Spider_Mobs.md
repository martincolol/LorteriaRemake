# Báo Cáo: Tích Hợp 2 Mob Mới (Halloween Bat & Halloween Spider)

**Thời gian thực hiện:** 17/10/2026  
**File nguồn thiết kế:** [Halloween_Bat_And_Spider_Canvas.html](file:///d:/Roff.io/biggRoff.ioV2/NewMob(Late)/Halloween_Bat_And_Spider_Canvas.html)  
**Quy tắc tuân thủ nghiêm ngặt:** Không mở trình duyệt test game (tuân thủ User Rule); Tự động tạo báo cáo có bằng chứng đầy đủ.

---

## 1. Yêu Cầu Của Người Dùng
- Tích hợp 2 mob từ file mẫu [Halloween_Bat_And_Spider_Canvas.html](file:///d:/Roff.io/biggRoff.ioV2/NewMob(Late)/Halloween_Bat_And_Spider_Canvas.html):
  1. **Halloween Spider:**
     - Tốc độ di chuyển: nhanh hơn T-Rex 10% (`1.155f * RR_PLAYER_SPEED`).
     - Máu: yếu hơn T-Rex 20% (`32 HP`, T-Rex gốc là `40 HP`).
     - Vật phẩm rơi (Drop): Mạng nhện (`web` - `rr_petal_id_web`) và Dâu tây (`berry` - `rr_petal_id_berry`).
  2. **Halloween Bat:**
     - Tốc độ và máu: tương tự Spider (nhanh hơn T-Rex 10%, máu yếu hơn 20%).
     - Vật phẩm rơi (Drop): Nanh (`fangs` - `rr_petal_id_fangs`) và Kẹo Halloween (`candyh` - `rr_petal_id_candy_h`).

---

## 2. Bảng Phân Bổ ID & Chỉ Số So Sánh Chuẩn (Reference T-Rex)

| Mob | ID | HP (Base) | Damage | Radius | Tốc độ AI (`Ai.c`) | Loot Drop | Trọng số Halloween Biome |
|---|---|---|---|---|---|---|---|
| **T-Rex (Gốc)** | 1 | 40 | 25.0f | 32.0f | `1.05f * PLAYER_SPEED` | Stinger, Egg, Meat | - |
| **Halloween Bat** | **60** | **32** (-20%) | 25.0f | 30.0f | `1.155f * PLAYER_SPEED` (+10%) | `fangs` (15%), `candy_h` (10%) | 20.0 |
| **Halloween Spider** | **61** | **32** (-20%) | 25.0f | 30.0f | `1.155f * PLAYER_SPEED` (+10%) | `web` (15%), `berry` (10%) | 20.0 |

---

## 3. Chi Tiết Thực Hiện & Bằng Chứng Code (Evidence)

### 3.1. Phân bổ ID và Định nghĩa Dữ liệu chung (Shared)
- File [Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h):
  ```c
      rr_mob_id_pumpkin_candy_bucket,// 59
      rr_mob_id_halloween_bat,       // 60
      rr_mob_id_halloween_spider,    // 61

      rr_mob_id_max,                // 62
  ```
- File [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
  - Khai báo chỉ số trong `RR_MOB_DATA`:
    ```c
    {rr_mob_id_halloween_bat,    rr_rarity_id_common, rr_rarity_id_max - 1, 32, 25.0f, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_fangs, 0.15},{rr_petal_id_candy_h, 0.10}}},
    {rr_mob_id_halloween_spider, rr_rarity_id_common, rr_rarity_id_max - 1, 32, 25.0f, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_web, 0.15},{rr_petal_id_berry, 0.10}}},
    ```
  - Tên hiển thị trong `RR_MOB_NAMES`: `"Halloween Bat"`, `"Halloween Spider"`.
  - Mô tả tooltip sinh vật trong `RR_MOB_DESCRIPTIONS`:
    ```c
    // 60: Halloween Bat
    "A nocturnal pumpkin-bucket bat fluttering with [#292929]leathery wings[].\n"
    "Swift and elusive, swoops in to drop sharp fangs and sweet candies.",

    // 61: Halloween Spider
    "A creeping Halloween arachnid wrapped in [#ad1717]blood-red thorny vines[].\n"
    "Moves 10% faster than a T-Rex with snapping crimson teeth and spinning webs."
    ```
  - Hệ số spawn Biome Halloween:
    ```c
    double RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
        [rr_mob_id_pumpkin] = 30.0,
        [rr_mob_id_jack] = 34.5,
        [rr_mob_id_pumpkin_candy_bucket] = 30.0,
        [rr_mob_id_fossil] = 5.0,
        [rr_mob_id_gravestone] = 0.5,
        [rr_mob_id_halloween_bat] = 20.0,
        [rr_mob_id_halloween_spider] = 20.0,
    };
    ```

### 3.2. Cấu hình AI & Tốc độ di chuyển phía Server
- File [Server/System/Ai.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/Ai.c):
  T-Rex di chuyển với tốc độ tấn công cơ sở `1.05f * RR_PLAYER_SPEED`. Nhanh hơn 10% tương đương `1.05 * 1.10 = 1.155f * RR_PLAYER_SPEED`:
  ```c
      case rr_mob_id_halloween_bat:
      case rr_mob_id_halloween_spider:
          tick_ai_default(entity, this, RR_PLAYER_SPEED * 1.155f);
          break;
  ```

### 3.3. Chuyển Đổi Canvas Vector Graphics sang C WebAssembly
1. **Halloween Bat:**
   - [Client/Assets/Mob/HalloweenBat.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/HalloweenBat.h)
   - [Client/Assets/Mob/HalloweenBat.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/HalloweenBat.c):
     - Màng cánh dơi vươn rộng với vuốt nhọn (thumb claw) và 2 xương ngón cánh uốn lượn.
     - Dao động vỗ cánh `flap = sinf(raw_time * 6.0f) * 0.22f` và nhấp nhô `bob = sinf(raw_time * 6.0f) * 1.5f`.
     - Thân dơi tái sử dụng module rổ bí ngô kẹo `rr_pumpkin_candy_bucket_draw(renderer, raw_time, 1)` với tỉ lệ `scale 0.48f`.
     - Hướng bay trong game xoay `-M_PI / 2` để mặt dơi hướng về phía trước theo vector di chuyển; khi vẽ icon tĩnh xoay `-M_PI / 4` khớp 100% card preview HTML.

2. **Halloween Spider:**
   - [Client/Assets/Mob/HalloweenSpider.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/HalloweenSpider.h)
   - [Client/Assets/Mob/HalloweenSpider.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/HalloweenSpider.c):
     - **Layer 1:** 8 chân đen cử động bước chân nhịp nhàng, bao bọc bởi dây leo gai đỏ uốn lượn (border `#8E1616`, fill `#AD1717`) nằm dưới thân nhện, triệt tiêu 100% dấu đỏ trên lưng.
     - **Layer 2:** Thân nhện `#4F412E` đè hoàn toàn lên chân.
     - **Layer 3:** Mạng nhện mờ ở đuôi sau (`webOriginX = -30.0f`).
     - **Layer 4:** Kẹo trên lưng nhện (3 loại: Kẹo bắp Candy Corn, Kẹo bọc giấy xoắn Wrapped Candy, Kẹo mút Lollipop) kèm hiệu ứng lắc nhẹ `candyWiggle`.
     - **Layer 5:** 6 răng đỏ nhọn `#810512` nằm gọn gàng bên trong hốc miệng lõm, chuyển động cắn nhai `chomp = sinf(raw_time * 10.0f + i * 1.1f) * 1.3f`.
     - **Layer 6:** Viền đậm `#433727` bao quanh thân nhện và miệng.
     - Hướng di chuyển trong game xoay `-SPIDER_HEAD_ANGLE = +0.745f` để đầu nhện luôn hướng thẳng về phía trước theo hướng đi; khi vẽ icon tĩnh giữ góc tự nhiên theo card canvas.

### 3.4. Đăng ký Render Pipeline & Hitbox Scale Synchronization
- [Client/CMakeLists.txt](file:///d:/Roff.io/biggRoff.ioV2/Client/CMakeLists.txt):
  Đã bổ sung `Assets/Mob/HalloweenBat.c` và `Assets/Mob/HalloweenSpider.c`.
- [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
  - Bổ sung lệnh vẽ trong `rr_renderer_draw_mob()`:
    - Bat: `rr_renderer_scale(renderer, 0.85f); rr_halloween_bat_draw(renderer, raw_animation_tick);` (khớp chính xác hitbox bán kính 30.0f).
    - Spider: `rr_renderer_scale(renderer, 1.0f); rr_halloween_spider_draw(renderer, raw_animation_tick);` (thân `bodyR = 30.5f` khớp 100% hitbox bán kính 30.0f).
  - Khởi tạo spritesheet tĩnh trong `rr_renderer_mob_cache_init()`:
    ```c
    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_halloween_bat], NULL, 300, 300, rr_halloween_bat_static_draw, 0);
    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_halloween_spider], NULL, 300, 300, rr_halloween_spider_static_draw, 0);
    ```
- [Client/Renderer/RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c):
  - Miễn trừ kẹp chu kỳ animation 2*PI để chuyển động vỗ cánh và bước chân liên tục mượt mà.
  - Bổ sung `use_cache = 0` (vẽ vector live) theo quy tắc người dùng chỉ định cache riêng cho Pumpkin, Bucket, Gravestone.
  - Thêm filter màu khi được triệu hồi đồng minh (`is_friendly`).

---

## 4. Biên Dịch, Cập Nhật Cache Buster & Trạng Thái Dịch Vụ

1. **Biên dịch Server:**
   - Lệnh: `wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_server.sh"`
   - Kết quả: `[100%] Built target rrolf-server -> SERVER_BUILD_OK` (0 lỗi).
2. **Biên dịch WebAssembly Client:**
   - Lệnh: `wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"`
   - Kết quả: `[100%] Built target rrolf-client -> CLIENT_BUILD_OK` (0 lỗi).
3. **Cache Buster:**
   - Đã cập nhật query string phiên bản trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) thành `v=20261017180600`.
4. **Khởi động dịch vụ:**
   - Script `./start-all.sh` đã khởi chạy Master Server (cổng 55554), Game Server (cổng 1234), Web Server (cổng 8080).
   - Tiến trình duy trì liên tục (daemon keepalive).
   - Kiểm tra domain công khai `https://lorteria.tail94d283.ts.net/`:
     ```text
     HTTP/1.1 200 OK
     Content-Length: 3032
     Content-Type: text/html
     Server: SimpleHTTP/0.6 Python/3.14.4
     ```
