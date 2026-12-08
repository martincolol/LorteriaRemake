# Báo Cáo: Loại Bỏ Bóng Decor, Phủ Kín Dây Leo Quanh Wall, Thêm Cỏ Cho Background Và Cây Khô Kèm Mạng Nhện Cho Wall

**Ngày thực hiện:** 18/10/2026  
**Người thực hiện:** Antigravity  
**Tập tin chỉnh sửa:**
- `Client/Renderer/RenderHalloweenWall.c`
- `Client/Assets/Mob/Pumpkin.c` (đã loại bỏ vòng tròn màu cam dư thừa trước đó)

---

## 1. Yêu cầu của người dùng

1. **"đừng làm bóng cho decor"**: Loại bỏ toàn bộ drop shadow (bóng đổ sẫm màu) bên dưới tất cả các vật phẩm trang trí (decor): bí ngô thường, xô bí ngô candy bucket, kẹo tam giác candy corn, kẹo bọc giấy wrapped candy, kẹo mút swirl lollipop, mảnh xương cổ buried bone.
2. **"dây leo phải phủ quanh wall ok tôi thấy ít dây leo quá"**: Dây leo Halloween (gồm dây neon candy vine phát sáng và dây gai briar vine) trước đây bị giới hạn theo xác suất 25% - 50% và chỉ có 1 dây mỗi ô nên rất thưa thớt. Người dùng yêu cầu phủ kín dày đặc xung quanh vách đá (wall).
3. **"mob pumkin nó có vong tron màu cau dư đấy kiểm tra mà xóa nó đi"**: Kiểm tra và loại bỏ vòng tròn bóng cam dư thừa trong file render `Pumpkin.c`.
4. **"backgroud của map hallween nên có cỏ và xóa mộ đi"**:
   - Thêm thảm cỏ ma quái (spooky grass tufts) mọc tự nhiên trên nền đất/đầm lầy của background Halloween.
   - Xóa bỏ hoàn toàn bia mộ (crypt tombstone) khỏi background và clifftop.
5. **"và thêm cây khô có mạng nhện của render game đặt trên wall ý"**:
   - Bổ sung cây khô ma quái (spooky dead tree) cành khẳng khiu, rễ bám vách đá, không có lá.
   - Tích hợp mạng nhện chính thức của game (`rr_renderer_draw_web`) giăng ngang giữa các nhánh cây khô trên vách đá.

---

## 2. Chi tiết thực hiện và bằng chứng kỹ thuật

### 2.1. Loại bỏ toàn bộ bóng đổ (Drop Shadow) dưới Decor
Trong `Client/Renderer/RenderHalloweenWall.c`:
- **Quả bí Mob 51 (`draw_hw_mob_pumpkin`)**: Đã xóa đoạn vẽ ellipse bóng màu `0x5508040d` ở chân bí.
- **Xô bí ngô Mob 59 (`draw_hw_mob_pumpkin_bucket`)**: Đã xóa đoạn vẽ ellipse bóng màu `0x5508040d`.
- **Kẹo Candy Corn (`draw_hw_candy_corn`)**: Đã xóa đoạn vẽ ellipse bóng `0x4508040d`.
- **Kẹo bọc giấy (`draw_hw_wrapped_candy`)**: Đã xóa đoạn vẽ ellipse bóng `0x4508040d`.
- **Kẹo mút xoắn (`draw_hw_swirl_lollipop`)**: Đã xóa đoạn vẽ ellipse bóng `0x4508040d`.
- **Hài cốt xương cổ (`draw_hw_buried_bone`)**: Đã xóa hố đất bóng đen `COLOR_HW_BONE_POCKET`.
- **Cây khô và bụi cỏ**: Được thiết kế thuần vector phẳng, không có bóng đổ bên dưới.

### 2.2. Xóa bia mộ và thêm cỏ ma quái cho Background
- **Xóa bia mộ (`draw_hw_crypt_tombstone`)**: Toàn bộ hàm vẽ bia mộ cũ và các điểm gọi trong background và clifftop đã được gỡ bỏ hoàn toàn.
- **Tạo hàm `draw_hw_spooky_grass_tuft`**:
  - Vẽ cụm 5 lá cỏ thon nhọn uốn lượn cong tự nhiên fanning out từ gốc (`quadratic_curve_to`).
  - Màu sắc tone-sur-tone Halloween: lá xanh rêu đầm lầy `#2f481c` xen kẽ tím thẫm `#3b2944`, viền sắc nét `#1b2d0d` / `#1f1526`, sống gân ngọn cỏ sáng nổi bật.
  - Phân bổ ở ô scatter `type == 3` (thay thế bia mộ) và mọc đồng hành ngẫu nhiên trên toàn bộ nền đầm lầy background mire (`(h % 3) == 0`).

### 2.3. Cây khô có mạng nhện của Render Game đặt trên Wall
- **Tạo hàm `draw_hw_spooky_dead_tree`**:
  - Thân cây gỗ cổ thụ vặn xoắn, 3 chùm rễ to bám sâu vào bề mặt vách đá obsidian.
  - 4 nhánh lớn (Upper-Left, Upper-Right, Side-Left, Side-Right) vươn dài, mỗi nhánh chẽ ra 2 cành khô gãy khúc khẳng khiu theo phối cảnh top-down 2.5D.
  - 2 pass hoàn thiện: Pass 1 viền tối `COLOR_HW_WALL_BORDER` (18px trunk, 12px branches), Pass 2 thân gỗ thẫm `COLOR_HW_VINE_WOOD`.
  - **Tích hợp mạng nhện của game**: Nhúng hàm `#include <Client/Assets/RenderFunctions.h>` và gọi `rr_renderer_draw_web(r)` giăng tơ mờ ảo (`global_alpha = 0.70f`) giữa 2 nhánh cây trên đỉnh.
  - Bonus chi tiết Halloween: Chú nhện neon nhỏ treo lơ lửng trên sợi tơ buông từ đầu cành cây khô.
  - **Vị trí xuất hiện**:
    - Thay thế bia mộ trên gờ vách phía Bắc (`top_floor`).
    - Xuất hiện trên cao nguyên các khối tường (`(h % 6) == 0`) khắp mê cung.

### 2.4. Phủ kín dây leo quanh tường ("dây leo phải phủ quanh wall")
- Trước đây:
  - Chỉ có 50% cạnh trái/phải và 25% cạnh trên/dưới có dây leo, mỗi cạnh tối đa 1 dây đơn lẻ.
- Cải tiến:
  - Xóa bỏ điều kiện giới hạn ngẫu nhiên `% 2` và `% 4`.
  - Mỗi cạnh vách đá tiếp giáp đường đi (`left_floor`, `right_floor`, `bottom_floor`, `top_floor`) đều sinh **2 đến 3 cụm dây leo** so le dọc theo chiều dài ô vách (tại các tọa độ fraction ~0.20, ~0.52, ~0.80 của $G$).
  - Tỉ lệ: ~80% là dây neon candy vine rực rỡ kèm kẹo ngọt đung đưa, ~20% là dây rễ gai briar vine.
  - Nâng cấp `draw_hw_neon_candy_vine`: Bổ sung thêm nhánh phụ uốn lượn (secondary curling tendril) có đính hạt quả neon berry, giúp chùm dây leo dày dặn và sum suê hơn.

### 2.5. Kiểm tra loại bỏ vòng tròn cam dư ở `Pumpkin.c`
- File `Client/Assets/Mob/Pumpkin.c`:
  - Trước đây có `rr_renderer_arc(renderer, 0.0f, -6.0f, 66.0f)` tô màu `PAL_BODY_SHADE`.
  - Đã được xóa bỏ hoàn toàn, thân bí ngô chỉ còn lại 3 múi vẽ bằng bezier cong mượt mà và đường viền chính xác.

---

## 3. Bằng chứng biên dịch và khởi động hệ thống

### 3.1. Biên dịch Client WebAssembly
Lệnh chạy qua WSL:
```bash
wsl bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && bash build_client.sh"
```
Kết quả biên dịch:
```
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Pumpkin.c.obj
[  2%] Building C object CMakeFiles/rrolf-client.dir/Renderer/RenderHalloweenWall.c.obj
[  3%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
Exit code: 0
```

### 3.2. Khởi động lại dịch vụ game
Lệnh chạy:
```bash
wsl bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && bash start-all.sh"
```
Trạng thái cổng mạng hoạt động:
```
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   
LISTEN 0      4096             [::]:1234          [::]:*   
LISTEN 0      511                 *:55554            *:*   
```
Cả 3 tiến trình (Master Server, Game Server, HTTP Web Server 8080) đều đang hoạt động bình thường.

---

## 4. Tuân thủ quy tắc người dùng
- **Quy tắc 1**: Tự động tạo file báo cáo chi tiết kèm bằng chứng trong `Save Completed and Corrected Tasks/`.
- **Quy tắc 2**: Tuyệt đối không mở trình duyệt test game khi người dùng chưa yêu cầu.
