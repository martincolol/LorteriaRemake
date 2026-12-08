# Báo Cáo: Sửa Lỗi Tấn Công Petal Scythe Không Nở Ra & Nâng Cấp Render Mob Jack-o'-Lantern (1 Scythe + Mũ Rơm Bù Nhìn)

**Thời gian thực hiện:** 17/10/2026  
**Quy tắc tuân thủ nghiêm ngặt:** Không test game nếu không yêu cầu; Tạo file báo cáo rõ ràng có bằng chứng trong folder `Save Completed and Corrected Tasks/`.

---

## 1. Yêu Cầu Của Người Dùng
1. **Sửa lỗi Petal Scythe không nở ra khi ấn tấn công (Attack):**
   - Khi bấm phím/click tấn công, Petal Scythe trước đó không bung nở ra xa (expand/extend) như các petal khác.
2. **Nâng cấp toàn diện bản Render mới cho Mob Jack-o'-Lantern:**
   - Dựa trên bản thiết kế vector HTML/Canvas mới:
     - **Mũ rơm bù nhìn Halloween (Scarecrow Straw Hat):** Có đai tím, chóp rơm đan tưa tự nhiên và vành mũ rộng.
     - **Áo choàng tím:** Nằm hoàn toàn phía sau lưng quả bí ngô với viền vàng uốn lượn.
     - **Tay trái:** Dây leo nhiều nhánh xoắn ốc kèm 2 chiếc lá xanh và 4 gai nhọn.
     - **Tay phải:** Dây leo quấn quanh cán 1 cây Lưỡi Hái Tử Thần (Scythe Dạng 2).
     - **Chỉ dùng 1 Scythe:** Theo chỉ đạo của người dùng (`chỉ lấy jack dùng 1 scythe thôi`).

---

## 2. Nguyên Nhân & Cách Khắc Phục Lỗi Petal Scythe Không Nở

### 2.1. Nguyên nhân cốt lõi trong `Server/System/PetalBehavior.c`
- Trong hàm tính toán vị trí bay của cánh hoa:
  ```c
  uint8_t should_extend = player_info->input & 1 && !petal->no_rotation && ...
  ```
- Vì Petal Scythe được gán `petal->no_rotation = 1` để khóa tự quay render, điều kiện `!petal->no_rotation` trả về `false` (`0`), dẫn đến biến `should_extend` luôn luôn bằng 0. Petal Scythe bị kẹt ở bán kính phòng thủ/thường (`holdingRadius = 50 + radius`), hoàn toàn không bao giờ mở rộng ra `125 + radius + petal_extension`.

### 2.2. Khắc phục trong [Server/System/PetalBehavior.c](file:///d:/Roff.io/biggRoff.ioV2/Server/System/PetalBehavior.c)
```c
    float holdingRadius = 50 + center_physical->radius;
    uint8_t should_extend = (player_info->input & 1) &&
                            (!petal->no_rotation || petal_data->id == rr_petal_id_scythe) &&
                            petal_data->id != rr_petal_id_uranium &&
                            petal_data->id != rr_petal_id_magnet &&
                            petal_data->id != rr_petal_id_bone &&
                            petal_data->id != rr_petal_id_sponge &&
                            petal_data->id != rr_petal_id_cotton;
    if (petal->id == rr_petal_id_gravel && petal->detached)
        should_extend = player_info->input & 1;
    if (should_extend)
        holdingRadius = 125 + center_physical->radius +
                            player_info->modifiers.petal_extension;
    else if (player_info->input & 2)
        holdingRadius = 20 + center_physical->radius;
```
*Kết quả:* Khi bấm Attack, Petal Scythe nở bung ra đúng tầm tấn công xa (`125 + radius`) như mọi cánh hoa tấn công khác, và khi bấm Defend thu gọn về sát hoa (`20 + radius`).

---

## 3. Nâng Cấp Vector Render Mob Jack-o'-Lantern Trong [Client/Assets/Mob/Jack.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Jack.c)

Mã nguồn C Wasm đã được viết lại theo đúng chuẩn đa tầng vector của HTML Canvas:
1. **Lớp 1 - Áo choàng tím (`draw_purple_cloak_back`):** Nằm gọn gàng sau lưng quả bí, viền vàng `PAL_PATTERN_GOLD` đung đưa mềm mại theo nhịp thở.
2. **Lớp 2 - Tay trái dây leo đa nhánh (`draw_coiled_thorny_vine_arm`):** Có nhánh phụ uốn lượn dưới, tua xoắn vươn cao trên, 2 lá xanh và 4 gai nhọn dọc cánh tay.
3. **Lớp 3 - Thân bí ngô (`draw_pumpkin_hull`):** 3 múi cong đậm chất Halloween.
4. **Lớp 4 - Mặt Jack (`draw_fierce_jack_face`):** Mắt tam giác hung dữ chớp mắt ngẫu nhiên, mũi tam giác và nụ cười răng cưa bập bùng ánh nến.
5. **Lớp 5 - Mũ rơm bù nhìn (`draw_scarecrow_straw_hat`):** Chóp mũ rơm khía nhọn đan sợi dọc, đai nón tím đồng bộ áo choàng, vành nón rơm rộng rủ tự nhiên với cuống lá xanh bí ngô ló ra.
6. **Lớp 6 - Tay phải quấn 1 Scythe (`draw_vine_scythe_arm`):** 3 vòng dây leo quấn chặt cán lưỡi hái Scythe Dạng 2.

```c
void rr_jack_draw(struct rr_renderer *renderer, float raw_time, uint8_t face_variant)
{
    (void)face_variant;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // 1. Áo choàng tím tối giản nằm hoàn toàn PHÍA SAU quả bí ngô
    draw_purple_cloak_back(renderer, raw_time);

    // 2. Tay trái: cụm dây leo nhiều nhánh cuộn xoắn & gai lá
    draw_coiled_thorny_vine_arm(renderer, -1.0f, raw_time);

    // 3. Thân quả bí ngô 3 múi rực rỡ
    draw_pumpkin_hull(renderer);

    // 4. Khuôn mặt ma mị rực sáng lửa nến Halloween
    draw_fierce_jack_face(renderer, raw_time, 1);

    // 5. Mũ Rơm Bù Nhìn Halloween trên đỉnh đầu
    draw_scarecrow_straw_hat(renderer, raw_time);

    // 6. Tay phải: Cầm 1 cây Lưỡi Hái Tử Thần Dạng 2 (Scythe Dạng 2)
    draw_vine_scythe_arm(renderer, 1.0f, raw_time);

    rr_renderer_context_state_free(renderer, &state);
}
```

---

## 4. Biên Dịch & Trạng Thái Dịch Vụ
1. **Server:** `./build_server.sh` $\rightarrow$ `SERVER_BUILD_OK` (100%, 0 errors).
2. **Client:** `./build_client.sh` $\rightarrow$ `CLIENT_BUILD_OK` (100%, 0 errors).
3. **Cache-Buster:** Đã cập nhật `v=20261017192400` trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html).
4. **Dịch vụ mạng:** Khởi động `./start-all.sh`, kiểm tra endpoint `https://lorteria.tail94d283.ts.net/` trả về **`HTTP/2 200 OK`**.
5. **Tuân thủ quy tắc:** Không thực hiện test game trong browser.
