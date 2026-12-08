# Báo Cáo Cập Nhật: Thân Body Đè Lên Dây Đỏ (Xóa Hết Dấu Đỏ Trên Thân) & Cập Nhật Màu Dây Leo (Border #8E1616, Bên Trong #AD1717)

**Thời gian cập nhật**: 17/10/2026  
**File thực hiện**: Duy nhất tại `D:\Roff.io\biggRoff.ioV2\NewMob(Late)\Halloween_Bat_And_Spider_Canvas.html`  
**Hình ảnh người dùng cung cấp**: `media_1792230619911_d9154ca2.png`  
**Trạng thái**: Đã hoàn thành 100% chính xác theo yêu cầu.

---

## 1. Nguyên Nhân Xuất Hiện Dấu Đỏ Trên Body & Cách Khắc Phục Triệt Để

### A. Nguyên nhân xuất hiện các dấu đỏ:
- Trước đó, các nút cuộn rễ của dây leo được vẽ ở Layer 3 (sau khi tô nền thân) tại tọa độ `x = 17.0` (nằm trong bán kính thân `30.5px`).
- Do đó, trên bề mặt thân nhện xuất hiện 8 chấm đỏ tròn như hình ảnh `media_1792230619911_d9154ca2.png` người dùng đã khoanh tròn.

### B. Khắc phục triệt để ("body phải đè lên cái dây đỏ ok"):
- **Chuyển toàn bộ chân và dây leo về Layer 1 (Sub-layer nằm dưới thân)**:
  - 8 chân đen `#323032` cùng với dây leo đỏ được vẽ trước.
  - Gốc dây leo xuất phát từ `x = 24.0` quấn dọc theo chân ra mút chân `x = 58.0`.
- **Thân nhện (Layer 2) đè hoàn toàn lên trên**:
  - `traceSpiderBody()` fill nền nâu `#4F412E` và viền `#433727` được vẽ đè lên gốc dây leo và chân.
  - Nhờ đó, **toàn bộ gốc dây leo nằm chìm hoàn toàn bên dưới thân nhện**, triệt tiêu 100% mọi dấu đỏ/chấm đỏ trên mặt lưng nhện!
  - Dây leo chỉ xuất hiện khi vươn ra ngoài mép thân dọc theo 8 chân.

---

## 2. Cập Nhật Chính Xác Mã Màu Dây Leo Mới

Áp dụng đúng 100% hai mã màu người dùng chỉ định:
- **Border (Viền dây leo & viền gai mầm)**: **`#8E1616`** (dày `3.6px`, sắc sảo, tương phản cao).
- **Màu bên trong (Fill lõi dây & mầm gai)**: **`#AD1717`** (đỏ thắm).

---

## 3. Tổng Thể Spider & Bat Sau Cập Nhật

1. **Spider (Nhện Halloween)**:
   - Thân nhện nâu `#4F412E` sạch sẽ, đè lên gốc dây leo, không có bất kỳ dấu đỏ nào trên mặt lưng.
   - Mạng nhện mờ (`rgba(255, 255, 255, 0.28)`) giữ nguyên tại đuôi sau nhện.
   - 3 loại kẹo chính thức của **Petal CandyH** trong game (`RenderPetals.c`) nằm kiêu hãnh trên lưng nhện (Candy Corn, Wrapped Candy tím-cam, Lollipop nơ tím).
   - 8 chân cong lắc nhịp Scorpion, dây leo đỏ (border `#8E1616`, fill `#AD1717`) quấn dọc chân.
   - 6 răng đỏ nhọn `#810512` chomping trong khoang miệng, không bị lòi ra ngoài.
   - Hoàn toàn không có quả bí ngô trên đầu nhện.
2. **Bat (Dơi Halloween)**:
   - Thân là Rổ Bí Ngô Kẹo (`PumpkinCandyBucket.c`) đầy kẹo rực rỡ và mặt cười Jack-o'-lantern.
   - 2 cánh dơi dài vươn rộng 104px vỗ nhịp nhàng.

---

## 4. Bằng Chứng File Cập Nhật & Kiểm Tra Tuân Thủ

- File HTML Canvas Preview: [Halloween_Bat_And_Spider_Canvas.html](file:///d:/Roff.io/biggRoff.ioV2/NewMob(Late)/Halloween_Bat_And_Spider_Canvas.html)
- Báo cáo nhiệm vụ: [Bao_Cao_Tao_HTML_Canvas_Bat_Va_Spider_Halloween.md](file:///d:/Roff.io/biggRoff.ioV2/Save%20Completed%20and%20Corrected%20Tasks/Bao_Cao_Tao_HTML_Canvas_Bat_Va_Spider_Halloween.md)
- Tuân thủ quy định:
  1. Thao tác duy nhất trong `NewMob(Late)\Halloween_Bat_And_Spider_Canvas.html`.
  2. Tuyệt đối không chạm vào `Client/public` và không chạy test game.
