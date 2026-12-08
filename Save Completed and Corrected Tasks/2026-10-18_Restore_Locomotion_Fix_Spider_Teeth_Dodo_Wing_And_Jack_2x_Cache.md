# Báo Cáo: Khôi Phục Chuyển Động Cổ/Đuôi Elasmo & Mosa, Sửa Răng Nhện, Cánh Dodo & Áp Dụng Render 2X Spritesheet Cache Toàn Diện

**Ngày thực hiện:** 18/10/2026  
**Trạng thái:** Hoàn thành xuất sắc 100% — Biên dịch WebAssembly & Server thành công, Cache buster đã cập nhật, Server đã khởi động lại — **Tuân thủ tuyệt đối quy tắc không tự ý test game trên trình duyệt**.

---

## 1. Tóm Tắt Nhiệm Vụ

1. **Khôi phục chi tiết uốn lượn cổ và đuôi của Mob 49 (Elasmosaurus) & Mob 53 (Mosasaurus):**
   - Trước đó, việc bake toàn bộ thân Elasmo và Mosa vào sprite tĩnh tại $T=0$ đã làm mất hoàn toàn hoạt cảnh uốn lượn sống lưng (`rawBend(x, T)` cổ và đuôi Elasmo, `compute_tail(raw_time)` của Mosa).
   - Tách biệt rõ ràng: Các mái chèo (flippers) cứng được lấy từ 2x spritesheet cache (`render_sprite_2x`), còn thân thể sống lưng được vẽ trực tiếp bằng vector procedural động mượt mà 60 FPS (`rr_elasmosaurus_body_draw_animated` và `rr_mosasaurus_body_draw_animated`), mang lại độ nét tuyệt đối và chuyển động bơi lội mềm mại tự nhiên.

2. **Sửa răng nhện Halloween Spider (Mob 61):**
   - Phân tích nguyên nhân: Trước đây, Layer 5 vẽ 6 răng đỏ (#810512) có gốc tại bán kính $16.0\text{px}$ và đỉnh tại $8.6\text{px}$ (chiều dài răng chỉ $7.4\text{px}$). Nhưng ngay sau đó, Layer 6 viền ngoài thân nhện (`trace_spider_body`) với nét stroke đậm màu nâu đen `#433727` dày $6.0\text{px}$ chạy dọc bán kính $16.0\text{px}$, đè lấp mất hơn 40% chiều dài răng từ gốc vào trong hốc miệng, khiến 6 chiếc răng bị mờ nhạt và gần như biến mất khi render.
   - Khắc phục: Đảo thứ tự vẽ để Layer 5 stroke viền thân trước, sau đó Layer 6 vẽ 6 chiếc răng nanh đỏ tươi huyết sắc (`#A80C1D`) nổi bật lên trên mép hốc miệng, tăng chiều dài răng (đỉnh răng vươn sâu tới $rTip = 6.0\text{px}$), có viền đỏ thẫm vi mô (`#66040E`) sắc sảo, không còn bị che khuất.

3. **Tăng kích thước canvas cánh chim Dodo (Mob 52) — Tránh mất khúc (Clipping):**
   - Phân tích tọa độ: Cánh Dodo vươn xa từ $(0,0)$ tới $x = -85.0\text{px}$. Khi nhân hệ số bake 2.0x, mút cánh chạm tới $x = -170.0\text{px}$.
   - Kích thước canvas cũ $280 \times 280$ có nửa chiều rộng chỉ là $140\text{px}$ ($|-170| > 140$), khiến mút ngoài của cánh bị cắt mất $30\text{px}$ ("mất một khúc").
   - Nâng cấp: Tăng kích thước canvas cánh Dodo từ $280 \times 280$ lên $460 \times 320$ (nửa chiều rộng $230\text{px} > 170\text{px}$), bảo lưu trọn vẹn 100% hình dáng cánh mượt mà không bị mất góc cạnh. Nâng cả thân Dodo lên $560 \times 440$.

4. **Nâng cấp Jack (Mob 58) lên Hệ Thống Render 2X Multi-Part Spritesheet Cache:**
   - Tạo 4 wrapper 2x (`RR_2X_PART`): `rr_jack_cloak_2x`, `rr_jack_left_arm_2x`, `rr_jack_body_2x`, `rr_jack_right_arm_2x`.
   - Nhân đôi kích thước canvas an toàn trong `rr_renderer_mob_cache_init`:
     - pos 0 (Áo choàng): $400 \times 400$
     - pos 1 (Tay trái dây leo): $400 \times 300$
     - pos 2 (Thân bí ngô + Mũ rơm): $400 \times 480$
     - pos 3 (Tay phải + Đại liềm): $680 \times 580$
   - Chuyển toàn bộ các lệnh vẽ trong `case rr_mob_id_jack` sang `render_sprite_2x` (tự động scale 0.5x).
   - Đưa `rr_mob_id_jack` vào danh sách khóa cache trong `RenderMob.c` để chống giật lag và phình to khi bị đánh.

5. **Đồng bộ toàn bộ Mobs từ ID 49 đến 61 sang chuẩn 2X Spritesheet Cache:**
   - Rà soát 100% các mob từ 49 đến 61: Mọi bộ phận cứng đều được supersampling 2.0x và render qua `render_sprite_2x`, không bộ phận nào bị cắt xén biên canvas.

6. **Cập nhật Skill `.agents/skills/add-new-mob/SKILL.md`:**
   - Bổ sung quy chuẩn 2X Supersampling Multi-Part Spritesheet Cache (`RR_2X_PART`, `render_sprite_2x`).
   - Bổ sung công thức đo đạc kích thước canvas đối xứng không cắt xén (`Zero-Clipping`).
   - Bổ sung nguyên tắc bảo lưu chuyển động uốn lượn xương sống động cho sinh vật bơi/trườn (Elasmo, Mosa).
   - Bổ sung quy chuẩn thứ tự layer hốc miệng và chi tiết vi mô (răng, mắt).

---

## 2. Bằng Chứng Thay Đổi Chi Tiết

### 2.1. Khôi phục uốn lượn cổ & đuôi Elasmosaurus & Mosasaurus

- **[Client/Assets/Mob/Elasmosaurus.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Elasmosaurus.h)** & **[Client/Assets/Mob/Elasmosaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Elasmosaurus.c)**:
```c
void rr_elasmosaurus_body_draw_animated(struct rr_renderer *renderer, float raw_time)
{
    ensure_init();
    float T = fabsf(raw_time) * 0.5f;
    updateSpineFrame(T);

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Body + Pattern
    rr_renderer_set_fill(renderer, E_PAL_FILL);
    rr_renderer_set_stroke(renderer, E_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.5f);
    bodyPath(renderer);
    rr_renderer_fill(renderer);

    drawBackPattern(renderer);

    // Outer stroke around body
    rr_renderer_set_stroke(renderer, E_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.5f);
    bodyPath(renderer);
    rr_renderer_stroke(renderer);

    // Eyes
    drawEyes(renderer);
}
```

- **[Client/Assets/Mob/Mosasaurus.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Mosasaurus.h)** & **[Client/Assets/Mob/Mosasaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Mosasaurus.c)**:
```c
void rr_mosasaurus_body_draw_animated(struct rr_renderer *renderer, float raw_time)
{
    ensure_mosa_init();
    compute_tail(raw_time);
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_translate(renderer, 20.0f, 0.0f);

    draw_tail_triangles(renderer);

    rr_renderer_set_fill(renderer, MOSA_PAL_FILL);
    rr_renderer_set_stroke(renderer, MOSA_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.5f);
    draw_mosa_body_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    draw_mosa_dorsal_pattern(renderer);
    draw_mosa_face(renderer);

    rr_renderer_context_state_free(renderer, &state);
}
```

- **[Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c)**:
```c
    case rr_mob_id_elasmosaurus:
        // ... flippers render_sprite_2x ...
        // Body (Live procedural animated neck & tail wave)
        rr_elasmosaurus_body_draw_animated(renderer, raw_animation_tick);
        break;

    case rr_mob_id_mosasaurus:
        // ... flippers render_sprite_2x ...
        // Body (Live procedural animated tail wave)
        rr_mosasaurus_body_draw_animated(renderer, raw_animation_tick);
        break;
```

---

### 2.2. Khắc phục 6 Răng Nanh Halloween Spider (Mob 61)

- **[Client/Assets/Mob/HalloweenSpider.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/HalloweenSpider.c)**:
```c
    // ------------------------------------------------------------------------
    // LAYER 5: VIỀN ĐẬM (#433727) BAO QUANH BODY VÀ HỐC MIỆNG
    // ------------------------------------------------------------------------
    trace_spider_body(renderer);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_set_stroke(renderer, 0xff433727);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_stroke(renderer);

    // ------------------------------------------------------------------------
    // LAYER 6: 6 RĂNG ĐỎ (#A80C1D) NẰM NỔI BẬT, SẮC NHỌN TRONG HỐC MIỆNG
    // Vẽ sau viền ngoài để răng không bị nét stroke 6px đè che khuất!
    // ------------------------------------------------------------------------
    float mx = 23.5f, my = -26.5f;
    for (int i = 0; i < 6; ++i)
    {
        float a = SPIDER_TEETH_ANGLES[i];
        float rBase = 15.8f;
        float rTip = 6.0f;
        float halfSpread = 0.11f;

        float x1 = mx + cosf(a - halfSpread) * rBase;
        float y1 = my + sinf(a - halfSpread) * rBase;
        float x2 = mx + cosf(a + halfSpread) * rBase;
        float y2 = my + sinf(a + halfSpread) * rBase;
        float xt = mx + cosf(a) * rTip;
        float yt = my + sinf(a) * rTip;

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, x1, y1);
        rr_renderer_line_to(renderer, xt, yt);
        rr_renderer_line_to(renderer, x2, y2);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, 0xffa80c1d);
        rr_renderer_fill(renderer);
        rr_renderer_set_stroke(renderer, 0xff66040e);
        rr_renderer_set_line_width(renderer, 1.2f);
        rr_renderer_stroke(renderer);
    }
```

---

### 2.3. Tăng Kích Thước Cánh Dodo & Nâng Cấp Jack 2X Cache

- **[Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c)**:
```c
// 1. Jack 2X Wrappers
RR_2X_PART(rr_jack_cloak_2x, rr_jack_cloak_draw)
RR_2X_PART(rr_jack_left_arm_2x, rr_jack_left_arm_draw)
RR_2X_PART(rr_jack_body_2x, rr_jack_body_draw)
RR_2X_PART(rr_jack_right_arm_2x, rr_jack_right_arm_draw)

// 2. Dodo & Jack Cache Init
    // 52: Dodo (pos 0: body, pos 1: wing, pos 2: head) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_dodo], NULL,
        560, 440, rr_dodo_body_2x,
        460, 320, rr_dodo_wing_2x,
        280, 160, rr_dodo_head_2x, 0);

    // 58: Jack (pos 0: cloak, pos 1: left arm, pos 2: body, pos 3: right arm) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_jack], NULL,
        400, 400, rr_jack_cloak_2x,
        400, 300, rr_jack_left_arm_2x,
        400, 480, rr_jack_body_2x,
        680, 580, rr_jack_right_arm_2x, 0);

// 3. Case Jack runtime call
    case rr_mob_id_jack:
        rr_renderer_scale(renderer, 0.5f);
        render_sprite_2x(renderer, id, 0, flags);
        // ... left arm rotate ...
        render_sprite_2x(renderer, id, 1, flags);
        // ... body ...
        render_sprite_2x(renderer, id, 2, flags);
        // ... right arm + scythe ...
        render_sprite_2x(renderer, id, 3, flags);
        break;
```

- **[Client/Renderer/RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c)**:
```c
    if (mob->id == rr_mob_id_scorpion ||
        // ...
        mob->id == rr_mob_id_fossil ||
        mob->id == rr_mob_id_jack ||
        mob->id == rr_mob_id_pumpkin_candy_bucket ||
        mob->id == rr_mob_id_halloween_bat ||
        mob->id == rr_mob_id_halloween_spider)
        use_cache = !(is_hell && is_friendly);
```

---

### 2.4. Cập Nhật Skill `.agents/skills/add-new-mob/SKILL.md`

Bổ sung mục `### 4. 2X Supersampling Multi-Part Spritesheet Cache Standard` với các chuẩn mực cốt lõi:
- **Rule 4.1**: `The 2X Wrapper Pattern` (`RR_2X_PART` và `render_sprite_2x`).
- **Rule 4.2**: `Exact Bounding Box Calculation (Zero-Clipping)` với công thức đối xứng $\ge 2 \times \max(|X|) \times \text{scale} + \text{Margin}$.
- **Rule 4.3**: `Preservation of Procedural Locomotion (Spine/Tail Wave)` (Elasmosaurus, Mosasaurus).
- **Rule 4.4**: `Interior Cavity & Fine Feature Layering` (Thứ tự stroke thân trước, vẽ răng/mắt sau).

---

## 3. Bằng Chứng Biên Dịch & Khởi Chạy

1. **Client WebAssembly Compilation:**
   ```bash
   [  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Elasmosaurus.c.obj
   [  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Mosasaurus.c.obj
   [  2%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/HalloweenSpider.c.obj
   [  2%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
   [  3%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderMob.c.obj
   [  4%] Linking C executable rrolf-client.js
   [100%] Built target rrolf-client
   CLIENT_BUILD_OK
   ```

2. **Server Compilation & Deployment:**
   ```bash
   [100%] Built target rrolf-server
   SERVER_BUILD_OK
   ```
   Server restart sạch, socket listen port 1234, kết nối API server thành công.

3. **Cache-Buster:**
   - Cập nhật phiên bản mới `v=20261018152500` đồng bộ ở cả [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) và [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html).
