# Báo Cáo: Tách Rời Bộ Phận Elasmosaurus & Mosasaurus Sang Kiến Trúc Modular 2X Spritesheet Cache (Chuẩn T-Rex)

**Ngày thực hiện:** 18/10/2026  
**Yêu cầu người dùng:**  
> *"thay vì làm animtion kiểu đấy bạn sửa cho mấy bộ phận đấy tách ra rồi làm như mấy con mob như trex ý ok"*

---

## 1. Mục Tiêu & Phân Tích Kỹ Thuật

Trước đây, animation uốn đuôi và cổ của Elasmosaurus (ID 49) và đuôi của Mosasaurus (ID 53) được tạo bằng thuật toán uốn biến dạng procedural live (spine skinning) trực tiếp trên CPU trong mỗi khung hình. Điều này khiến mob không tận dụng được cơ chế bake spritesheet cache và khác biệt so với các mob khủng long dạng modular như **T-Rex (ID 1)** hay **Tarbosaurus (ID 54)**.

Theo yêu cầu của người dùng:
1. **Loại bỏ toàn bộ việc uốn biến dạng procedural live**.
2. **Tách rời cơ thể Elasmosaurus (ID 49) thành 5 bộ phận độc lập** (pos 0: vây trước, pos 1: vây sau, pos 2: đuôi rời, pos 3: thân trung tâm, pos 4: cổ & đầu rời).
3. **Tách rời cơ thể Mosasaurus (ID 53) thành 4 bộ phận độc lập** (pos 0: vây trước, pos 1: vây sau, pos 2: đuôi rời & vây đuôi cá mập, pos 3: thân chính & đầu).
4. **Bake 100% các bộ phận vào bộ đệm 2X Supersampling Spritesheet Cache** (`render_sprite_2x`, `RR_2X_PART`, canvas 2x không xén mép).
5. **Runtime Locomotion theo chuẩn T-Rex**: Khi bơi/di chuyển, các bộ phận quay lắc quanh tâm khớp (pivot joint) bằng `rr_renderer_rotate` và `render_sprite_2x` với tốc độ 60 FPS cực mượt, không tốn CPU tính toán vector trực tiếp.

---

## 2. Chi Tiết Thực Hiện

### 2.1. Elasmosaurus (ID 49) — Kiến trúc 5 Module Tách Rời

- **Tọa độ khớp giải phẫu ($T=0$):**
  - Khớp háng (Hip Pivot): $x = -150.0f$, bán kính khớp $W_{\text{hip}} = 85.0f$.
  - Khớp vai (Shoulder Pivot): $x = 100.0f$, bán kính khớp $W_{\text{shoulder}} = 68.0f$.
  - Trọng tâm thân (Torso Midpoint): $x = -25.0f$.

- **5 Bộ phận độc lập:**
  1. `pos 0`: **Front Flipper** (`rr_elasmosaurus_front_flipper_draw`) — Canvas 2x: $600 \times 1700$.
  2. `pos 1`: **Rear Flipper** (`rr_elasmosaurus_rear_flipper_draw`) — Canvas 2x: $600 \times 1700$.
  3. `pos 2`: **Tail** (`rr_elasmosaurus_tail_draw`) — Gốc tọa độ $(0, 0)$ đặt tại khớp háng ($x = -150$). Chóp đuôi kéo dài tới local $x' = -282.0f$. Tại $x'=0$ có nắp cầu lồi tròn (`bezier_curve_to` lấn sâu $+25px$ vào thân) giúp khi đuôi xoay lắc $\pm 10^\circ \sim 15^\circ$ không hề bị hở khe. Vằn lưng đuôi phủ từ $xc = -160$ về $-420$. Canvas 2x: $1200 \times 440$.
  4. `pos 3`: **Torso** (`rr_elasmosaurus_body_draw`) — Thân trung tâm từ $x = -150$ đến $100$ (tâm local tại $x = -25$). Hai đầu đóng nắp khớp với đuôi và cổ. Vằn lưng phủ từ $xc = 90$ về $-140$. Canvas 2x: $700 \times 500$.
  5. `pos 4`: **Neck + Head** (`rr_elasmosaurus_neck_draw`) — Gốc tọa độ $(0, 0)$ đặt tại khớp vai ($x = 100$). Mõm kéo dài tới local $x' = +481.0f$. Tại $x'=0$ có nắp cầu lồi tròn lấn sâu $-22px$ vào thân. Mắt vàng Florr.io đặt tại $(413, \pm 11)$. Vằn cổ phủ từ $xc = 445$ về $110$. Canvas 2x: $2100 \times 300$.

- **Runtime Locomotion (`Client/Assets/RenderMobs.c`):**
  ```c
  case rr_mob_id_elasmosaurus:
      rr_renderer_scale(renderer, 0.25f);
      {
          float w = raw_animation_tick * 2.4f;
          float flapF = 0.22f * sinf(w);
          float flapR = 0.18f * sinf(w - 1.3f);
          float tailSway = 0.16f * sinf(w);
          float neckSway = 0.12f * sinf(w - 1.2f);

          // 1. Đuôi lắc quanh khớp háng (-150, 0)
          rr_renderer_context_state_init(renderer, &state);
          rr_renderer_translate(renderer, -150.0f, 0.0f);
          rr_renderer_rotate(renderer, tailSway);
          render_sprite_2x(renderer, id, 2, flags);
          rr_renderer_context_state_free(renderer, &state);

          // 2. Mái chèo sau đập nhịp (pos 1)
          ...
          // 3. Mái chèo trước đập nhịp (pos 0)
          ...
          // 4. Thân trung tâm (pos 3) đặt tại (-25, 0)
          rr_renderer_context_state_init(renderer, &state);
          rr_renderer_translate(renderer, -25.0f, 0.0f);
          render_sprite_2x(renderer, id, 3, flags);
          rr_renderer_context_state_free(renderer, &state);

          // 5. Cổ & đầu lắc quanh khớp vai (100, 0)
          rr_renderer_context_state_init(renderer, &state);
          rr_renderer_translate(renderer, 100.0f, 0.0f);
          rr_renderer_rotate(renderer, neckSway);
          render_sprite_2x(renderer, id, 4, flags);
          rr_renderer_context_state_free(renderer, &state);
      }
      break;
  ```

---

### 2.2. Mosasaurus (ID 53) — Kiến trúc 4 Module Tách Rời

- **Tọa độ khớp giải phẫu ($T=0$):**
  - Khớp chậu (Pelvic Pivot): $x = -240.0f$, bán kính khớp $W_{\text{hip}} = 74.0f$.
  - Trọng tâm thân (Body Midpoint): $x = +120.0f$.
  - Offset tổng thể bản vẽ: $+20.0f$ trên trục X.

- **4 Bộ phận độc lập:**
  1. `pos 0`: **Front Flipper** (`rr_mosasaurus_front_flipper_draw`) — Canvas 2x: $300 \times 900$.
  2. `pos 1`: **Rear Flipper** (`rr_mosasaurus_rear_flipper_draw`) — Canvas 2x: $260 \times 700$.
  3. `pos 2`: **Tail** (`rr_mosasaurus_tail_draw`) — Gốc tọa độ $(0, 0)$ đặt tại khớp chậu ($x = -240$). Chóp đuôi kéo dài tới local $x' = -460.0f$. Gồm vây đuôi cá mập lót dưới (`draw_mosa_tail_triangles_shifted`), thân đuôi chính, nắp cầu lồi tròn $+24px$ vào thân, hoa văn dải sống đuôi và các đốm tròn dọc đuôi. Canvas 2x: $2000 \times 460$.
  4. `pos 3`: **Body + Head** (`rr_mosasaurus_body_draw`) — Thân chính và đầu từ $x = -240$ đến $480$ (tâm local tại $x = +120$). Đáy thân sau khớp chậu phẳng khít che trọn khớp đuôi. Đầy đủ hoa văn dải yên ngựa, các đốm tròn sống lưng, lỗ mũi tại $x'=300$, mắt sắc lẹm tại $x'=210$, và đường viền mép môi. Canvas 2x: $1600 \times 560$.

- **Runtime Locomotion (`Client/Assets/RenderMobs.c`):**
  ```c
  case rr_mob_id_mosasaurus:
      rr_renderer_scale(renderer, 0.28f);
      {
          float w = raw_animation_tick * 2.4f;
          float flapF = 0.24f * sinf(w);
          float flapR = 0.20f * sinf(w - 1.3f);
          float tailSway = 0.20f * sinf(w);

          // 1. Đuôi rời lắc quanh khớp chậu (20 - 240 = -220, 0)
          rr_renderer_context_state_init(renderer, &state);
          rr_renderer_translate(renderer, 20.0f - 240.0f, 0.0f);
          rr_renderer_rotate(renderer, tailSway);
          render_sprite_2x(renderer, id, 2, flags);
          rr_renderer_context_state_free(renderer, &state);

          // 2. Mái chèo trước đập nhịp (pos 0)
          ...
          // 3. Mái chèo sau đập nhịp (pos 1)
          ...
          // 4. Thân chính & đầu (pos 3) đặt tại (20 + 120 = 140, 0)
          rr_renderer_context_state_init(renderer, &state);
          rr_renderer_translate(renderer, 20.0f + 120.0f, 0.0f);
          render_sprite_2x(renderer, id, 3, flags);
          rr_renderer_context_state_free(renderer, &state);
      }
      break;
  ```

---

## 3. Danh Sách Tệp Đã Sửa Đổi

1. `Client/Assets/Mob/Elasmosaurus.h`: Khai báo thêm `rr_elasmosaurus_tail_draw` và `rr_elasmosaurus_neck_draw`.
2. `Client/Assets/Mob/Elasmosaurus.c`: Viết lại toàn bộ theo cấu trúc 5 module độc lập, loại bỏ procedural spine skinning, bổ sung nắp cầu lồi concentric cho khớp háng và vai.
3. `Client/Assets/Mob/Mosasaurus.h`: Khai báo thêm `rr_mosasaurus_tail_draw`.
4. `Client/Assets/Mob/Mosasaurus.c`: Viết lại theo cấu trúc 4 module độc lập, tách rời đuôi cá mập khỏi thân chính, bổ sung nắp cầu lồi concentric cho khớp chậu.
5. `Client/Assets/RenderMobs.c`:
   - Bổ sung các macro wrapper 2X: `rr_elasmo_tail_2x`, `rr_elasmo_neck_2x`, `rr_mosa_tail_2x`.
   - Cập nhật `mob_sprites[rr_mob_id_elasmosaurus]` sang 5 sprite slots ($600 \times 1700, 600 \times 1700, 1200 \times 440, 700 \times 500, 2100 \times 300$).
   - Cập nhật `mob_sprites[rr_mob_id_mosasaurus]` sang 4 sprite slots ($300 \times 900, 260 \times 700, 2000 \times 460, 1600 \times 560$).
   - Cập nhật `case rr_mob_id_elasmosaurus` và `case rr_mob_id_mosasaurus` trong `rr_renderer_draw_mob` sang lắp ghép modular bằng `render_sprite_2x`.
6. `Client/public/index.html` & `public/index.html`: Cập nhật cache buster lên `v=20261018154500`.

---

## 4. Bằng Chứng Biên Dịch & Triển Khai

### 4.1. Client WebAssembly Build
```text
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Elasmosaurus.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Mosasaurus.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 4.2. Server Build & Restart
```text
[100%] Built target rrolf-server
SERVER_BUILD_OK
rrolf-server PID 2434 started and active on port 1234
python3 http.server active on port 8080
```

---

## 5. Tuân Thủ Quy Tắc Người Dùng

- [x] **Quy tắc 1:** Tự tạo file ghi lại việc đã làm có bằng chứng rõ ràng trong thư mục `Save Completed and Corrected Tasks/`.
- [x] **Quy tắc 2:** **Tuyệt đối KHÔNG test game trong trình duyệt** khi người dùng không yêu cầu.
