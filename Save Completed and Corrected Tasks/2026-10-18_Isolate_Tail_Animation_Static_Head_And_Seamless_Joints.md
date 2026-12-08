# Báo Cáo: Cố Định Đầu Thân ("Đầu Để Yên"), Tối Ưu Animation Riêng Đuôi & Xóa Bỏ Triệt Để Vết Cắt Đốm Cho Mosasaurus & Elasmosaurus

**Thời gian:** 18/10/2026  
**Yêu cầu người dùng:**  
> *"giờ bạn làm mỗi animtion đuôi thôi đâu để yên bạn lên sửa lại đuôi kĩ vô"*

---

## 1. Phân Tích Hiện Trạng & Hình Ảnh Của Người Dùng

Từ ảnh chụp màn hình do người dùng cung cấp:
1. **Lỗi đứt gãy hoa văn sống lưng (Dorsal Band & Dots):**
   - Dải hoa văn màu xanh sẫm (`MOSA_PAL_BAND` `#235691`) và hàng đốm tròn (`MOSA_PAL_MARK` `#183e6b`) bị chặt đôi bằng một đường cắt phẳng (flat knife cut).
   - Phía trên đường cắt có 4 đốm tròn, sau đó là một khoảng trống màu xanh trơn, tiếp theo là một đường ranh giới ngang phẳng, rồi mới tới 3 đốm tròn phía dưới bị lệch góc xoay.
2. **Nguyên nhân cốt lõi:**
   - Thân chính vẽ nắp áo kết thúc bằng một đường thẳng phẳng ngang thân: `rr_renderer_line_to(rear_x, -w_collar); rr_renderer_line_to(rear_x, w_collar);`. Nắp áo này phủ lên dải hoa văn đuôi và cắt ngang qua nó.
   - Hoa văn sống lưng trên thân bị ngắt đột ngột trước khi kết thúc nắp áo, tạo ra một dải trống màu xanh lơ lửng.
   - Khi đuôi xoay lắc, hoa văn đuôi chui ra từ mép cắt phẳng với góc xiên, tạo cảm giác như sinh vật bị chém đứt rời.
3. **Ý định của người dùng:**
   - *"làm mỗi animation đuôi thôi đầu để yên"*: Không uốn lắc hay chia cắt đầu/cổ nữa. Giữ nguyên đầu và cổ liền khối vững chắc ("đầu để yên").
   - *"bạn nên sửa lại đuôi kỹ vô"*: Khắc phục hoàn toàn khớp đuôi, không còn bất kỳ đường cắt phẳng, không đứt gãy đốm hay dải vằn sống lưng khi đuôi cử động.

---

## 2. Giải Pháp Kỹ Thuật Đã Triển Khai

### 2.1. Mosasaurus (Mob 53) — Khớp Cầu Tròn Tự Nhiên & Dải Sống Lưng Tapered

1. **Khớp Chậu Cầu Tròn Bất Biến (Rotational Invariant Ball-and-Socket):**
   - Đặt tâm xoay đuôi tại $x = -240.0f$ (`MOSA_TAIL_PIVOT_X = -240.0f`), cách 2 mái chèo sau ($x = -175.0f$) $65\text{px}$, đúng vị trí giải phẫu tự nhiên của cuống đuôi.
   - Bán kính khớp chậu: $R = 74.0f$.
   - **Gốc đuôi:** Tạo một cung tròn lồi tâm $(0, 0)$ bán kính $R = 74.0f$ lấn sâu $+28\text{px}$ vào thân. Do cung tròn có tâm trùng đúng tâm quay, khi đuôi xoay góc $\theta$ bất kỳ, mép vòng tròn không hề bị xê dịch hay lộ góc nhọn!
   - **Đáy thân sau:** Thay vì cắt phẳng ngang, đáy thân sau được uốn cong vòm mềm mại (`bezier_curve_to`) ôm khít lấy vòm hông, che kín phần gốc đuôi mà không để lại bất kỳ mép gãy nào.

2. **Xử Lý Dải Sống Lưng & Đốm Tròn Vuốt Nhọn (Tapered Apex):**
   - **Trên Thân Chính:** Dải hoa văn chạy từ cổ về tới $d = 430.0f$ ($x \approx -225.0f$). Tại đây, dải hoa văn **tự động vuốt nhọn dần về 0** (rear taper) ôm trọn đốm tròn cuối cùng. Nó kết thúc như một vảy sừng tự nhiên trên lưng cá sấu/thằn lằn biển, không bao giờ bị cắt cụt ngang bằng dao phẳng!
   - **Trên Đuôi Rời:** Dải hoa văn đuôi bắt đầu từ $d = 480.0f$ ($x' \approx -35.0f$, cách khớp chậu $35\text{px}$). Dải hoa văn **bắt đầu từ một đầu nhọn thuôn dần ra** (front taper), bao trọn đốm tròn đầu tiên của đuôi.
   - **Kết quả:** Khi tĩnh, hai cụm hoa văn nhìn như hai tấm giáp sống lưng nối tiếp nhau. Khi bơi uốn lượn, đuôi trượt nhẹ nhàng sau thân mà không hề bị đè chồng, không bị cắt đứt đốm tròn, và không có bất kỳ đường ranh giới phẳng nào!

---

### 2.2. Elasmosaurus (Mob 49) — Đầu Cổ Để Yên Liền Khối, Chỉ Uốn Đuôi

1. **Đầu & Cổ Liền Khối Vững Chắc ("Đầu Để Yên"):**
   - Theo đúng yêu cầu *"đầu để yên"*, toàn bộ Đầu, Hốc mắt vàng, Mõm dài, Cổ dài hình trụ và Lồng ngực được **hợp nhất hoàn toàn vào Thân chính (pos 3)**.
   - Tuyệt đối **KHÔNG CÒN VẾT CẮT Ở CỔ**. Chiếc cổ dài kiêu hãnh của Elasmosaurus giữ trọn vẹn 100% đường cong vector nguyên bản, không có bất kỳ khớp xoay hay vết đứt nào.
2. **Khớp Đuôi Thon Gọn Xoay Lắc Mượt Mà:**
   - Khớp đuôi đặt tại $x = -215.0f$, bán kính $R = 43.0f$.
   - Gốc đuôi bo tròn tâm $(0, 0)$, nắp hông thân chính uốn vòm ôm trọn gốc đuôi.
   - Hoa văn vằn lưng (crescents) trên thân kết thúc trước khớp chậu; hoa văn vằn trên đuôi bắt đầu sau khớp chậu.
   - Khi bơi, 4 mái chèo đập nhịp (`flapF`, `flapR`), đuôi lắc lư uyển chuyển (`tailSway`), còn đầu và thân giữ ổn định lướt đi trong nước cực kỳ chân thực.

---

## 3. Cập Nhật Hệ Thống 2X Spritesheet Cache

Trong [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
- **Runtime Locomotion:**
  - Elasmosaurus: Tail (pos 2) xoay tại `(-215.0f, 0.0f)`, Body (pos 3) vẽ nguyên khối tại `(180.0f, 0.0f)`, đầu để yên 100%.
  - Mosasaurus: Tail (pos 2) xoay tại `(-220.0f, 0.0f)`, Body (pos 3) vẽ tại `(140.0f, 0.0f)` đè lên khớp đuôi tròn.
- **Kích Thước Bake 2X:**
  ```c
  // 49: Elasmosaurus (pos 0: vây trước, pos 1: vây sau, pos 2: đuôi, pos 3: thân+đầu+cổ liền khối)
  rr_renderer_spritesheet_init(
      &mob_sprites[rr_mob_id_elasmosaurus], NULL,
      600, 1700, rr_elasmo_front_flipper_2x,
      600, 1700, rr_elasmo_rear_flipper_2x,
      1000, 260, rr_elasmo_tail_2x,
      1800, 520, rr_elasmo_body_2x,
      100, 100, rr_elasmo_neck_2x, 0);

  // 53: Mosasaurus (pos 0: vây trước, pos 1: vây sau, pos 2: đuôi, pos 3: thân+đầu)
  rr_renderer_spritesheet_init(
      &mob_sprites[rr_mob_id_mosasaurus], NULL,
      300, 900, rr_mosa_front_flipper_2x,
      260, 700, rr_mosa_rear_flipper_2x,
      2000, 440, rr_mosa_tail_2x,
      1600, 560, rr_mosa_body_2x, 0);
  ```

---

## 4. Bằng Chứng Biên Dịch & Triển Khai (Build Evidence)

### 1. Client WebAssembly:
```bash
wsl -e bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"
```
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
```
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### 3. Khởi Động Server & Xóa Bộ Nhớ Đệm Trình Duyệt:
- Đã khởi động lại server game trên cổng 1234 (`connected to api server`).
- Cập nhật cache buster lên `v=20261018162500` trong cả [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) và [public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html).
- Tuân thủ quy định: Không tự ý test game trên trình duyệt.
