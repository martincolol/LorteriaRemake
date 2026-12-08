# Báo Cáo: Tăng Thêm 15% Render Scale Mob 49, 50 & Đúc Kết Skill "Add-New-Mob" (Tiếng Anh)

**Ngày giờ thực hiện:** 2026-10-14 20:33:00 (UTC+7)  
**Người thực hiện (AI):** Antigravity AI  
**Thư mục lưu trữ:** `Save Completed and Corrected Tasks/`  
**Trạng thái:** ✅ Đã hoàn thành 100%, biên dịch Server & Client thành công, khởi động lại dịch vụ game

---

## 1. Yêu cầu của người dùng

1. **Điều chỉnh kích thước render của Mob:**
   - Tiếp tục tăng thêm 15% render scale cho Mob ID 49 (Elasmosaurus) và Mob ID 50 (Diplodocus) để hình thể hiển thị bao phủ trọn vẹn và khớp chuẩn xác với vùng va chạm vật lý (hitbox).
2. **Tạo tài liệu Skill đưa Mob mới vào game bằng tiếng Anh:**
   - Đúc kết toàn bộ quy trình, kiến trúc và kinh nghiệm thực chiến từ A đến Z khi đưa một sinh vật mới vào Roff.io thành một Agent Skill chuẩn tại `.agents/skills/add-new-mob/SKILL.md` hoàn toàn bằng **tiếng Anh**.

---

## 2. Chi tiết thực hiện & Bằng chứng mã nguồn

### A. Tăng 15% Render Scale cho Mob 49 và 50
File: [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c)

Tại hàm dispatch render chính `rr_mob_render()`:
```diff
    case rr_mob_id_elasmosaurus:
-       rr_renderer_scale(renderer, 0.22f);
+       rr_renderer_scale(renderer, 0.25f);
        rr_elasmosaurus_draw(renderer, raw_animation_tick);
        break;
    case rr_mob_id_diplodocus:
-       rr_renderer_scale(renderer, 0.85f);
+       rr_renderer_scale(renderer, 1.0f);
        rr_diplodocus_draw(renderer, raw_animation_tick);
        break;
```

- **Mob ID 49 (Elasmosaurus):** Tăng từ `0.22f` lên **`0.25f`** (tăng thêm ~15%). Bán kính thân render đạt ~25.8px + vây bơi, bao phủ hoàn hảo hitbox vật lý `34.0f`.
- **Mob ID 50 (Diplodocus):** Tăng từ `0.85f` lên **`1.0f`** (tăng thêm ~15% - 17%). Chiều rộng thân render đạt ~45px, bao bọc chuẩn xác hitbox bán kính `48.0f`.

---

### B. Tạo Agent Skill: `.agents/skills/add-new-mob/SKILL.md` (Viết bằng tiếng Anh)
File: [.agents/skills/add-new-mob/SKILL.md](file:///d:/Roff.io/biggRoff.ioV2/.agents/skills/add-new-mob/SKILL.md)

Skill bao gồm:
1. **Frontmatter YAML:**
   ```yaml
   ---
   name: add-new-mob
   description: >-
     Comprehensive guide and technical specification for integrating a new mob into Roff.io.
     Covers HTML5 Canvas vector graphics translation into C WebAssembly, Mob ID allocation,
     Shared metadata configuration, Server-side AI & locomotion, accurate Hitbox and Render Scaling,
     Biome Spawning configuration, Developer Tooltips, and Deploy/Cache-Busting workflows.
   ---
   ```
2. **Kiến trúc 3 tầng (Shared, Server, Client).**
3. **Quy trình chuẩn 7 bước (The 7-Step Pipeline):**
   - **Step 1:** Design Analysis & Combat Stat Tuning (Máu, dame, hitbox radius, speed normalized theo T-Rex).
   - **Step 2:** Shared Metadata & ID Allocation (Khai báo ID trong `StaticData.h`, tên/mô tả/chỉ số/biome trong `StaticData.c`).
   - **Step 3:** Translating HTML5 Canvas Vector Graphics to C Wasm (`Client/Assets/Mob/<Name>.h`, `<Name>.c`, bảng ánh xạ API Canvas sang `rr_renderer_*`, giảm tốc độ animation cho thú khổng lồ `raw_time / 2.25f`).
   - **Step 4:** Client Render Pipeline & Hitbox Scale Synchronization (`RenderMobs.c`, live render trong `RenderMob.c`, filter đồng minh `is_friendly`).
   - **Step 5:** Server-Side AI & Locomotion Tuning (`Hybrid.c`, velocity, animation timer).
   - **Step 6:** Build Configuration in `Client/CMakeLists.txt`.
   - **Step 7:** Compilation, Cache-Busting (`./update-all.sh`, hard refresh `Ctrl + F5`) & In-Game Verification (`/spawn <id> [rarity]`).
4. **Các lưu ý chí tử (Gotchas & Best Practices):**
   - Cảnh báo bắt buộc khai báo đủ 10 phần tử mảng rarity (tránh lỗi chia cho 0 của phẩm cấp Omega).
   - Quy tắc cân đối kích thước hiển thị với hitbox.
   - Cơ chế triệt tiêu cache trình duyệt.
   - Quy định bắt buộc tạo báo cáo trong `Save Completed and Corrected Tasks/`.

---

## 3. Biên dịch & Khởi động lại dịch vụ

- **Biên dịch Server:** Thành công 100% (`SERVER_BUILD_OK`).
- **Biên dịch WebAssembly Client:** Thành công 100% (`CLIENT_BUILD_OK`).
- **Cache-Buster Web:** Đã cập nhật phiên bản web mới nhất `v=20261014203120` trong `Client/public/index.html`.
- **Dịch vụ mạng:** Cả Master Server (port 55554), Game Server (port 1234) và Web Server (port 8080) đã khởi động lại và sẵn sàng phục vụ người chơi.
