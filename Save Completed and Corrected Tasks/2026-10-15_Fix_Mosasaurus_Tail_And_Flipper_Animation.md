# Báo Cáo Sửa Lỗi Render Đuôi Và Animation Vây Của Mosasaurus

**Thời gian hoàn thành:** 15/10/2026 22:34 (GMT+7)  
**Tập tin chỉnh sửa chính:**
- [Client/Assets/Mob/Mosasaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Mosasaurus.c)
- [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)

---

## 1. Yêu Cầu Của Người Dùng
1. **Sửa lại phần đuôi Mosasaurus bị render lỗi:**
   - Phần chóp đuôi bị cụt thành một vệt ngang cụt lủn (blunt stump) thay vì vuốt nhọn tự nhiên.
   - Vệt hoa văn yên lưng sẫm màu chạy dọc sống lưng bị cắt ngang 90 độ ở 85% chiều dài đuôi.
   - Vây đuôi tam giác (caudal fin triangles) bị méo mó do lấy chỉ số bước rời rạc không đều theo chiều dài cung.
2. **Sửa lại animation vây bị chéo chiều:**
   - 2 mái chèo mạn trên và 2 mái chèo mạn dưới bị ngược chiều chéo nhau (1 bên chúc về trước đầu, 1 bên vuốt về sau đuôi).
   - Animation vỗ vây không đồng bộ đối xứng song phương (bilateral symmetry).

---

## 2. Phân Tích Nguyên Nhân Gốc Rễ Kỹ Thuật

### A. Lỗi Vây Bị Chéo Chiều (Flipper Diagonal Skew & Crossed Animation)
Trong [Client/Renderer/Common.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/Common.c):
- Hàm `rr_renderer_rotate(renderer, a)` nhân ma trận vào bên TRÁI (pre-multiplication).
- Hàm `rr_renderer_scale2(renderer, x, y)` nhân tỷ lệ vào cột bên PHẢI (post-multiplication).
- Khi gọi `rr_renderer_scale2(renderer, 1.0f, d)` (với $d = \pm 1$) rồi gọi `rr_renderer_rotate(renderer, fa + da)`, thứ tự không giao hoán khiến ma trận bị biến dạng chéo:
  $$X = fx \pm fs \cdot y \sin \theta$$
  Làm vây một bên hướng về phía trước mõm, còn một bên hướng về phía sau đuôi, khi vỗ thì chéo chéo đan vào nhau.

**Giải pháp triệt để:**
Thay vì dựa vào chuỗi hàm rời rạc của `Common.c`, ta chuẩn hóa trực tiếp ma trận biến đổi affine cục bộ (post-multiplication) tương đương tuyệt đối với HTML5 Canvas trong [Mosasaurus.html](file:///d:/Roff.io/biggRoff.ioV2/NewMob(Late)/Mosasaurus.html):
```c
float theta = fa + da;
float ct = cosf(theta);
float st = sinf(theta);

// Local matrix L:
// X_body = fx + fs * (x * cos(theta) - y * sin(theta))
// Y_body = d * [fy + fs * (x * sin(theta) + y * cos(theta))]
float l0 = fs * ct;
float l1 = d * fs * st;
float l3 = -fs * st;
float l4 = d * fs * ct;
float l2 = fx;
float l5 = d * fy;

renderer->state.transform_matrix[0] = m0 * l0 + m3 * l1;
renderer->state.transform_matrix[1] = m1 * l0 + m4 * l1;
renderer->state.transform_matrix[3] = m0 * l3 + m3 * l4;
renderer->state.transform_matrix[4] = m1 * l3 + m4 * l4;
renderer->state.transform_matrix[2] = m0 * l2 + m3 * l5 + m2;
renderer->state.transform_matrix[5] = m1 * l2 + m4 * l5 + m5;
rr_renderer_update_transform(renderer);
```
- Khi $d = +1$ (mạn dưới) và $d = -1$ (mạn trên):
  - Tọa độ $X$ của 2 vây hoàn toàn **BẰNG NHAU** (cùng ngả về sau đuôi theo góc tự nhiên).
  - Tọa độ $Y$ của 2 vây là **ĐỐI XỨNG GƯƠNG TUYỆT ĐỐI** qua trục giữa cơ thể.
  - Khi $\theta$ dao động theo sóng nhịp $flapF$ / $flapR$, cả 2 vây cùng mở ra và khép vào nhịp nhàng, triệt tiêu 100% hiện tượng chéo vây.

---

### B. Lỗi Render Đuôi (Blunt Tail Stump, Discontinuous Dorsal Pattern, Triangle Glitch)
1. **Chóp đuôi bị cụt:**
   - Trong code cũ, công thức bề dày đuôi tại $t = 1$ cho ra:
     $$wid = 74.0 \times (1.0 - 0.72) = 20.72$$
     Khi vẽ mạn trên ra đến $(x + nx \cdot 20.72)$ rồi vẽ mạn dưới $(x - nx \cdot 20.72)$, tạo thành một đoạn thẳng cụt lủn có bề rộng tới $41.44\text{ px}$.
   - **Đã sửa theo `Mosasaurus.html`:** Áp dụng tham số hóa theo chiều dài cung (arc-length Hermite spline):
     - Tại nửa đầu đuôi ($a \le 0.5L$): Nội suy Hermite chuyển tiếp êm từ $W_0 = 74$ về $W_N = 32$.
     - Tại nửa sau đuôi ($a > 0.5L$): Loe thùy đuôi cá voi theo hàm $\sin^2(\pi(1 - (1-u)^{1.5}))$.
     - Tại chóp đuôi ($j = TAIL\_M, a = L$): Ép $wid = 0.0f$. Hai đường mạn trên và mạn dưới quy tụ về **duy nhất một điểm nhọn khí động học tự nhiên**.
2. **Vệt hoa văn yên lưng (Dorsal Pattern):**
   - Thay vì cắt cụt ngang ở bước `TAIL_STEPS * 0.85`, ta chuyển sang công thức thon dần theo hàm căn bậc hai của `Mosasaurus.html`:
     $$half(d) = sp.w \times 0.5 \times \sqrt{head} \times \sqrt{tail} \times (1 + 0.14 \sin(2\pi d / 46))$$
     với $tail = \min(1, \max(0, (DEND - d) / 55))$.
     Tại điểm $d = DEND$, $tail = 0 \implies half(DEND) = 0$, vệt hoa văn vuốt nhọn êm ái tiệp vào sống đuôi.
3. **Vây đuôi tam giác (Caudal Fin Triangles):**
   - Sử dụng hàm nội suy `tail_at(a)` lấy mẫu chính xác tại $0.54L, 0.74L, 0.78L$ với độ dày $62\text{ px}$ theo đúng bản vẽ thiết kế `Mosasaurus.html`.

---

## 3. Bằng Chứng Biên Dịch & Vận Hành Hệ Thống

### A. Biên dịch Client WebAssembly
Lệnh thực thi:
```bash
./build_client.sh
```
Kết quả ghi nhận:
```text
[  1%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Mosasaurus.c.obj
[  2%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### B. Biên dịch Server Native C
Lệnh thực thi:
```bash
./build_server.sh
```
Kết quả ghi nhận:
```text
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

### C. Khởi động và kiểm tra dịch vụ
Lệnh thực thi:
```bash
./start-all.sh
ss -tln | grep -E ':(1234|55554|8080) '
```
Kết quả trạng thái các cổng mạng:
```text
LISTEN 0      4096          0.0.0.0:1234       0.0.0.0:*   (Game Server)
LISTEN 0      5             0.0.0.0:8080       0.0.0.0:*   (Web Client Server)
LISTEN 0      511                 *:55554            *:*   (Master Server)
```

### D. Cập nhật Cache-Buster
Trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html):
- `rrolf-client.js?v=20261015223000`
- `rrolf-client.wasm?v=20261015223000`
Đảm bảo trình duyệt luôn tự động tải bản WebAssembly mới nhất không bị kẹt cache.

---
*Ghi chú quy tắc: Đã tuân thủ nghiêm ngặt quy tắc Không kiểm tra game trên trình duyệt nếu người dùng không yêu cầu.*
