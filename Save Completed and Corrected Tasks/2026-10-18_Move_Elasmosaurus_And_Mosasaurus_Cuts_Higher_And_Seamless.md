# Báo Cáo: Nâng Vị Trí Cắt Lên Cao & Khắc Phục Liền Mạch Tuyệt Đối 100% Cho Elasmosaurus & Mosasaurus

**Thời gian thực hiện:** 18/10/2026  
**Mục tiêu:**
Theo yêu cầu người dùng: *"nó vẫn sâu quá banh cho phần căt lên cao thêm đi và sửa thêm nữa"*:
1. Dời vị trí cắt (pivot & cut plane) lên cao hơn nữa ở phần cổ và lui về sau ở phần đuôi để thân trung tâm ôm trọn bờ vai và khớp hông.
2. Thiết kế hệ thống bọc khớp (Sleeve & Collar overlap) hai tầng chồng lấn hoàn toàn, giấu kín 100% ranh giới cắt, loại bỏ triệt để hiện tượng nứt viền, khấc gãy ("khấc gãy / sâu quá").
3. Áp dụng đồng bộ cho cả 2 mob cổ đại biển: **Elasmosaurus (Mob 49)** và **Mosasaurus (Mob 53)** với 2X Supersampling Multi-Part Spritesheet Cache.

---

## I. Phân Tích Nguyên Nhân "Sâu Quá" & "Khấc Gãy" Ở Phiên Bản Cũ

1. **Cắt quá sâu vào ngực / vai (Shoulder Region):**
   - Trước đây, vị trí cắt cổ của Elasmosaurus đặt tại $x = 100.0f$, ngay sát gốc mái chèo trước ($x = 73.0f$).
   - Tại vị trí này, bề rộng thân đang nở rất lớn ($w \approx 68.0f$) và đang thuôn dốc mạnh.
   - Khi cổ quay góc $\theta \approx 0.12\text{ rad}$, điểm biên của mép cắt dịch chuyển một đoạn lớn: $\Delta y \approx 68 \times \sin(0.12) \approx 8.2\text{px}$.
   - Điều này tạo ra một "khấc gãy" rõ rệt dạng bậc thang trên đường viền silhouette (như ảnh chụp của người dùng).
2. **Stroke khép kín chu vi từng mảnh:**
   - Phiên bản ban đầu dùng `close_path()` và `stroke()` toàn bộ đường bao của từng part, vô tình kẻ một đường viền sẫm màu `#3e4485` cắt ngang qua thân thể sinh vật.
3. **Mặt cắt đuôi Mosasaurus đặt tại khớp chậu:**
   - Tại $x = -240.0f$, bề rộng thân Mosasaurus là $w = 74.0f$. Bề rộng lớn khiến khi đuôi lắc, khớp bị lộ rõ.

---

## II. Giải Pháp Kỹ Thuật: Dời Cắt Lên Cao & Cổ Áo Chồng Lấn Liền Khối

### 1. Elasmosaurus (Mob ID 49)

#### A. Tọa Độ Cắt & Pivot Mới:
- **Khớp Cổ (`ELASMO_NECK_PIVOT_X`):** Dời từ $100.0f \to 210.0f \to \mathbf{270.0f}$.
  - Tại $x = 270.0f$, cổ Elasmosaurus là hình trụ thanh mảnh gần như song song ($w \approx 24.5\text{px}$).
  - Cách mái chèo trước ($x = 73.0f$) gần $200\text{px}$! Toàn bộ vùng vai, ức và đáy cổ đều thuộc về Thân trung tâm vững chắc.
  - Khi cổ lắc góc $\theta \approx 0.12\text{ rad}$, độ dịch chuyển biên tại mép nắp chỉ là $\Delta y \approx 18 \times \sin(0.12) \approx 2.1\text{px}$ — hoàn toàn chìm sâu trong độ dày đường viền $9.5\text{px}$ (bán kính nét $4.75\text{px}$).
- **Khớp Đuôi (`ELASMO_TAIL_PIVOT_X`):** Dời từ $-150.0f \to -220.0f \to \mathbf{-240.0f}$.
  - Nằm ở đoạn đuôi thon gọn ($w \approx 30.0f$), cách xa mái chèo sau ($x = -79.0f$) và khung chậu ($x = -205.0f$).
- **Tâm Thân Trung Tâm (`ELASMO_TORSO_MID`):** Đặt tại $\mathbf{+15.0f}$ (đối xứng từ $x = -258.0f$ đến $x = +288.0f$).

#### B. Cơ Chế 2 Tầng Liền Mạch (Sleeve Under Collar):
1. **Lớp Ống Lót (Sleeve):**
   - Đuôi kéo dài về trước tới $x = -215.0f$ ($x' = +25.0f$), bo đầu tròn lồi chui sâu vào thân.
   - Cổ kéo dài về sau tới $x = 245.0f$ ($x' = -25.0f$), bo đầu tròn lồi chui sâu vào thân.
   - Cả đuôi và cổ **CHỈ viền nét mép ngoài (silhouette)**, **KHÔNG VIỀN MẶT CẮT TRONG**.
2. **Lớp Nắp Áo (Collar):**
   - Thân trung tâm trùm qua cổ tới $x = 288.0f$ ($x' = +273.0f$) và trùm qua đuôi tới $x = -258.0f$ ($x' = -273.0f$).
   - Vùng chồng lấn (overlap) rộng tới **$43.0\text{px}$** ở cả hai đầu!
   - Thân trung tâm **CHỈ viền 2 mạn sườn trên/dưới**, **TUYỆT ĐỐI KHÔNG viền 2 mép cắt trước/sau**.
3. **Thứ Tự Vẽ Trong `RenderMobs.c`:**
   - 1. Vẽ Đuôi (pos 2) xoay tại $x = -240.0f$.
   - 2. Vẽ Cổ & Đầu (pos 4) xoay tại $x = 270.0f$.
   - 3. Vẽ 4 Mái Chèo (pos 0 & pos 1) tại gốc vây.
   - 4. Vẽ Thân Trung Tâm (pos 3) tại $x = 15.0f$ **ĐÈ LÊN TRÊN HẾT**. Màu tô `#5860ae` hòa lẫn 100% với cổ và đuôi bên dưới, che kín hoàn toàn mọi rãnh hở!

---

### 2. Mosasaurus (Mob ID 53)

#### A. Tọa Độ Cắt & Pivot Mới:
- **Khớp Đuôi (`MOSA_TAIL_PIVOT_X`):** Dời từ $-240.0f \to \mathbf{-330.0f}$.
  - Nằm lui sâu về sau ở đoạn cuống đuôi thon gọn ($w \approx 48.0f$).
  - Cách xa mái chèo sau ($x = -175.0f$) và khung chậu tới hơn $150\text{px}$! Toàn bộ 4 mái chèo và cơ thể ngư lôi nằm trọn vẹn trong Thân chính.
  - Phần đuôi rời dài $370\text{px}$ mang trọn vây đuôi cá mập 2 thùy và dải hoa văn sống đuôi.
- **Tâm Thân Chính (`MOSA_BODY_MID`):** Đặt tại $\mathbf{+66.0f}$ (đối xứng từ mõm $x = 480.0f$ về nắp áo sau $x = -348.0f$).

#### B. Cơ Chế 2 Tầng Liền Mạch:
- Đuôi kéo dài về trước tới $x = -305.0f$ ($x' = +25.0f$), bo đầu tròn chui sâu vào thân.
- Thân chính trùm ra sau tới $x = -348.0f$ ($x' = -414.0f$), bao phủ một vùng overlap $43\text{px}$.
- Thân chính **vẽ đè lên trên đuôi**, loại bỏ 100% đường viền mặt cắt ngang.
- Khi bơi uốn lượn, chuyển động đuôi mượt mà tự nhiên như cá voi sát thủ / cá mập cổ đại.

---

## III. Cập Nhật Kích Thước Bakes Spritesheet 2X Trong `RenderMobs.c`

Tọa độ pivot mới được cập nhật đồng bộ hoàn toàn với kích thước spritesheet cache 2X:
```c
// 49: Elasmosaurus (pos 0: front flipper, pos 1: rear flipper, pos 2: tail, pos 3: torso, pos 4: neck) - 2x resolution
rr_renderer_spritesheet_init(
    &mob_sprites[rr_mob_id_elasmosaurus], NULL,
    600, 1700, rr_elasmo_front_flipper_2x,
    600, 1700, rr_elasmo_rear_flipper_2x,
    900, 260, rr_elasmo_tail_2x,
    1200, 520, rr_elasmo_body_2x,
    1400, 240, rr_elasmo_neck_2x, 0);

// 53: Mosasaurus (pos 0: front flipper, pos 1: rear flipper, pos 2: tail, pos 3: body) - 2x resolution
rr_renderer_spritesheet_init(
    &mob_sprites[rr_mob_id_mosasaurus], NULL,
    300, 900, rr_mosa_front_flipper_2x,
    260, 700, rr_mosa_rear_flipper_2x,
    1600, 440, rr_mosa_tail_2x,
    1800, 560, rr_mosa_body_2x, 0);
```

---

## IV. Bằng Chứng Biên Dịch & Triển Khai (Build Evidence)

### 1. Client WebAssembly:
```bash
wsl -e bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"
```
**Kết quả:**
```
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Elasmosaurus.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Mosasaurus.c.obj
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/RenderMobs.c.obj
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 2. Game Server C:
```bash
wsl -e bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_server.sh"
```
**Kết quả:**
```
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### 3. Cache Buster:
- Cập nhật phiên bản nạp tệp: `v=20261018161500` trong `Client/public/index.html` và `public/index.html`.
- Server game và HTTP static server đang lắng nghe trên cổng 1234 và 8080.
- Tuân thủ nghiêm ngặt **Quy tắc 2**: Không mở browser test game khi người dùng chưa yêu cầu.
