# Báo Cáo: Ghi Tên Thuốc Ở Các Ô Thuốc & Thiết Kế Lại Panel NPC Phù Thủy Đơn Giản, Hay Hơn

**Thời gian:** 2026-10-19 18:15:00 (GMT+7)  
**Tác vụ:**
1. Ghi rõ tên thuốc tại các ô thuốc trong túi đồ (Inventory) và trong toàn bộ giao diện bảng NPC.
2. Thiết kế lại toàn bộ Panel NPC Phù Thủy (`Sky's Alchemy Workshop`) theo hướng **đơn giản, tinh tế, thông minh và tiện dụng hơn gấp nhiều lần** thay vì phải mở qua lại 2 panel đối thoại và nấu thuốc riêng biệt.

---

## 1. Chi Tiết Thực Hiện

### Hạng Mục 1: Ghi Rõ Tên Thuốc Ở Các Ô Thuốc (`Inventory.c`)
- **Tọa độ & Bố cục ô thuốc:**
  - Bình thuốc vector được vẽ căn giữa hơi dịch lên trên một chút (`y = -4.0f`, scale `0.72f`).
  - Phía dưới đáy của mỗi ô thuốc trang bị một nhãn màu tối bo góc (`badge`) nẹp viền theo màu độ hiếm (`rarity border`), ghi tên thuốc rõ ràng, độ tương phản cao, viền chữ đen nổi bật trên nền trắng:
    * `RR_POTION_SWIFTNESS`: **`Swiftness`**
    * `RR_POTION_STRENGTH`: **`Strength`**
    * `RR_POTION_QUICK_PETAL`: **`Quick`**
    * `RR_POTION_VITALITY`: **`Vitality`**
    * `RR_POTION_FORTUNE`: **`Fortune`**
  - Góc trên bên phải vẫn giữ nguyên hiển thị số lượng tích lũy (`x1000`) mà không hề bị cấn hay che mất tên thuốc.

---

### Hạng Mục 2: Thiết Kế Lại Panel NPC Phù Thủy Đơn Giản & Đẳng Cấp Hơn (`WitchDialogue.c`)
Thay vì cấu trúc cũ rườm rà (bấm [E] mở bảng nói chuyện, bấm nút lại mở bảng nấu thuốc riêng, có quá nhiều nút nhỏ rời rạc), panel mới được hợp nhất thành **Xưởng Luyện Đan Ma Thuật Của Sky (`Sky's Alchemy Workshop`)** với thiết kế 1 màn hình duy nhất, trực quan và thao tác tức thì:

1. **Thanh Tiêu Đề & Lời Thoại Linh Động:**
   - Tiêu đề: `"🔮 Sky's Alchemy Workshop ⚗️"` viền vàng ánh kim.
   - Nút `[X]` đóng modal thanh thoát góc trên bên phải.
   - Khung trích dẫn lời thoại của Sky ngay dưới tiêu đề:
     * Tự động phản hồi khi chế thuốc thành công (`"Brewed Swiftness Potion x%u! Stored in your bag!"`).
     * Phản hồi khi nhận/hoàn thành nhiệm vụ (`"Magnificent agility! You unlocked the Swiftness Potion recipe! +50 Stars!"`).
     * Mặc định: `"Bring wild petals to transmute into potent magical potions!"`.

2. **Khu Vực Luyện Bình Trung Tâm (The Crucible Station):**
   - **Ô Nguyên Liệu 1 (Droplet):** Vẽ cánh hoa Giọt Nước, nhãn tên `"Droplet"`, hiển thị số lượng sở hữu / cần dùng (xanh lá nếu đủ, đỏ nếu thiếu).
   - **Dấu cộng `+` ma thuật:** Có hoạt ảnh thở phát sáng nhịp nhàng.
   - **Ô Nguyên Liệu 2 (Feather):** Vẽ cánh hoa Lông Vũ, nhãn tên `"Feather"`, hiển thị số lượng sở hữu / cần dùng.
   - **Mũi tên biến hóa `➔`:** Hiệu ứng luồng hạt năng lượng ma thuật chạy sang ô thành phẩm.
   - **Ô Thành Phẩm (Swiftness Potion):**
     * Bình thuốc bay lơ lửng nhấp nhô (`sinf`), có hào quang và tia sáng bốc lên.
     * Nhãn tên nổi bật: **`Swiftness`**.
     * Chỉ số hiệu ứng rõ ràng bên dưới: `+10% Speed (5m)`.

3. **Chọn Nhanh Số Lượng (`[1x] [5x] [10x] [MAX]`):**
   - 4 nút bấm chọn hệ số tiện lợi, nút đang chọn phát sáng viền vàng cam nổi bật.

4. **Nút Thao Tác Trực Tiếp 1 Chạm:**
   - Khi đã mở khóa công thức:
     * Đủ nguyên liệu: Nút xanh lá phát sáng hào quang thở **`[ 🧪 Brew Swiftness x%u ]`**. Bấm vào là chế thuốc ngay lập tức, kích hoạt hiệu ứng vạc sôi trên bản đồ và cộng thuốc vào túi đồ!
     * Không đủ nguyên liệu: Hiển thị mờ màu xám `[ Not Enough Petals ]`.
   - Khi chưa mở khóa công thức:
     * Nếu đã diệt đủ 1 Dakotaraptor & 1 Ornithomimus: Nút vàng rực **`[ ⭐ Claim Recipe & 50 Stars! ]`**.
     * Nếu đang làm dở: Nút xám hiển thị tiến độ tức thì **`[ ⏳ Quest: Raptor %u/1 • Ornitho %u/1 ]`**.
     * Nếu chưa nhận: Nút tím **`[ 📜 Accept Quest (Unlock Swiftness) ]`**.

5. **Kệ Trưng Bày Thuốc Phía Dưới (Potion Collection Shelf):**
   - Dòng tiêu đề: `"Potion Collection (Select Recipe):"`.
   - 5 ô thuốc đại diện cho 5 loại thần dược:
     * Ô 1 (`Swiftness`): Khung sáng nổi bật, ghi rõ tên `"Swiftness"` và số lượng trong túi `"Bag: x%u"`.
     * Ô 2..5 (`Strength`, `Quick`, `Vitality`, `Fortune`): Ghi rõ từng tên thuốc trên từng ô kèm tag `"🔒 Soon"`.

6. **Animation & Responsive Toàn Diện:**
   - Giữ nguyên hoạt ảnh trượt từ dưới lên (`slide-up animation from bottom`) mượt mà khi mở bằng phím [E] hoặc click.
   - Tự động co giãn theo kích thước màn hình (`ui_scale`) hoàn hảo trên mọi thiết bị PC, Laptop, Tablet và Mobile.

---

## 2. Bằng Chứng Biên Dịch & Xác Nhận Hệ Thống

1. **Biên dịch Client WebAssembly:**
   - Lệnh: `wsl -d Ubuntu -e bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./build_client.sh"`
   - Output ghi nhận:
     ```text
     [  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/WitchDialogue.c.obj
     [  1%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/WitchCrafting.c.obj
     [  2%] Building C object CMakeFiles/rrolf-client.dir/Ui/TitleScreen/Inventory.c.obj
     [  3%] Linking C executable rrolf-client.js
     [100%] Built target rrolf-client
     CLIENT_BUILD_OK
     ```
   - Trạng thái: Thành công 100%, không phát sinh bất kỳ lỗi nào.

2. **Cập nhật Cache-Buster:**
   - File: [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)
   - Cập nhật phiên bản: `?v=20261019181500`.
