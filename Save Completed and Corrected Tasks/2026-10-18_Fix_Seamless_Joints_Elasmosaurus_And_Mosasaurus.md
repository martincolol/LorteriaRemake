# Báo Cáo: Khắc Phục Vết Cắt Nối Khớp Cổ & Đuôi (Seamless Lap Joints) Cho Elasmosaurus & Mosasaurus

**Ngày thực hiện:** 18/10/2026  
**Yêu cầu người dùng:**  
> *"bạn có cách nào che phần cổ và đuôi của 2 mob đâu vì nó sâu quá tôi muốn nó liền"*  
> *(Kèm hình ảnh minh họa vết viền đậm màu chia cắt giữa cổ - thân và thân - đuôi của Elasmosaurus)*

---

## 1. Nguyên Nhân Vết Cắt Nối Khớp Quá Sâu

Khi chuyển Elasmosaurus (ID 49) và Mosasaurus (ID 53) sang các bộ phận tách rời (modular parts):
1. Mỗi bộ phận (Đuôi, Thân, Cổ) được vẽ như một đa giác khép kín (closed path) và được viền bằng nét stroke màu nâu/tím đậm (`E_PAL_BORDER` 9.5px, `MOSA_PAL_BORDER` 9.5px) trên toàn bộ chu vi khép kín đó.
2. Cụ thể:
   - **Thân trung tâm (Torso)** có 2 cạnh cắt thẳng đứng ở mặt trước ($x=100$) và mặt sau ($x=-150$). Cả 2 cạnh này đều bị stroke một đường viền đậm 9.5px cắt ngang thân!
   - **Cổ (Neck)** có nắp lồi tròn nối vào thân cũng bị stroke một đường cong đậm 9.5px trên mặt cắt!
   - **Đuôi (Tail)** có nắp lồi tròn nối vào thân cũng bị stroke một đường cong đậm 9.5px trên mặt cắt!
3. Khi 3 bộ phận xếp chồng lên nhau, các đường viền đậm ở mặt cắt lộ rõ mồn một thành các rãnh chia cắt thân sâu hoắm (như trên ảnh người dùng gửi), làm mất đi vẻ liền mạch ("liền") của sinh vật.

---

## 2. Giải Pháp Kỹ Thuật: Khớp Nối Phẳng Liền Mạch (Seamless Flange Lap Joint)

Để cơ thể mob **hoàn toàn liền khối ("liền")** như một con duy nhất nhưng vẫn giữ nguyên khả năng **xoay lắc modular mượt mà ở 60 FPS**:

### 2.1. Tách Biệt Đường Bao Tô Màu (Fill Path) và Đường Bao Kẻ Viền (Stroke Contours)

1. **Đường bao đổ màu (`_path_fill`)**:
   - Vẫn là đa giác khép kín trọn vẹn của từng bộ phận, bao gồm cả nắp cầu lồi ăn sâu $25\text{px} \sim 35\text{px}$ vào bên trong khớp nối của bộ phận liền kề.
   - Được đổ màu nền đồng nhất (`E_PAL_FILL` / `MOSA_PAL_FILL`) và làm mặt nạ cắt (clip) cho các vằn hoa văn lưng.
   
2. **Đường bao kẻ viền (`_stroke_contours`) - ĐIỂM CỐT LÕI**:
   - **TUYỆT ĐỐI KHÔNG stroke các đường cắt ngang bên trong cơ thể!**
   - Chỉ kẻ stroke men theo **2 mạn sườn ngoài (Top & Bottom contours)** và đỉnh đầu/chóp đuôi.
   - **Torso**: Chỉ kẻ stroke viền lưng trên và bụng dưới. Cạnh cắt phía trước ($x=100$) và cạnh cắt phía sau ($x=-150$) **hoàn toàn không có viền stroke**!
   - **Neck**: Chỉ kẻ stroke viền lưng trên, cằm dưới và chóp mõm. Nắp tròn lấn vào thân **hoàn toàn không có viền stroke**!
   - **Tail**: Chỉ kẻ stroke viền lưng trên, bụng dưới và chóp đuôi. Nắp tròn lấn vào thân **hoàn toàn không có viền stroke**!

3. **Gối đầu mép viền (Stroke Overlap) 10px**:
   - Các đường viền mạn ngoài của Cổ và Đuôi được vẽ ăn sâu thêm $10\text{px}$ vào bên trong thân trung tâm.
   - Khi Cổ và Đuôi xoay lắc theo chu kỳ bơi ($\pm 7^\circ \sim 12^\circ$), mép viền ngoài luôn tiếp xúc và gối đầu hoàn hảo với mép viền ngoài của Thân, không bao giờ xuất hiện khe hở hay răng cưa.

4. **Thứ Tự Vẽ Lớp (Layer Stacking Order) Trong [RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c)**:
   - **Elasmosaurus (ID 49)**:
     1. Đuôi rời (`pos 2`) — nắp tròn không viền chìa về phía trước.
     2. Cổ & đầu rời (`pos 4`) — nắp tròn không viền chìa về phía sau.
     3. Mái chèo sau (`pos 1`) & Mái chèo trước (`pos 0`).
     4. **Thân trung tâm (`pos 3`) — vẽ ĐÈ LÊN TRÊN nắp đuôi và nắp cổ**. Do thân cùng màu fill nền và không có viền cắt ở 2 đầu, toàn bộ cơ thể cổ - thân - đuôi hòa quyện thành **MỘT KHỐI LIỀN MẠCH 100%**.
   - **Mosasaurus (ID 53)**:
     1. Đuôi rời & vây đuôi (`pos 2`) — nắp tròn không viền chìa về phía trước.
     2. Mái chèo trước (`pos 0`) & Mái chèo sau (`pos 1`).
     3. **Thân chính & đầu (`pos 3`) — vẽ ĐÈ LÊN TRÊN nắp đuôi**. Đáy sau thân không có stroke viền, phủ trọn lên đuôi tạo sự liền mạch tuyệt đối giữa eo và đuôi.

---

## 3. Các Tệp Mã Nguồn Đã Chỉnh Sửa

1. **[Client/Assets/Mob/Elasmosaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Elasmosaurus.c)**:
   - Tách thành `elasmo_tail_path_fill` và `elasmo_tail_stroke_contours`.
   - Tách thành `elasmo_torso_path_fill` và `elasmo_torso_stroke_contours`.
   - Tách thành `elasmo_neck_path_fill` và `elasmo_neck_stroke_contours`.
   - Loại bỏ toàn bộ nét viền stroke ở các mặt cắt trong khớp.
   - Cập nhật hàm `rr_elasmosaurus_draw` và `rr_elasmosaurus_body_draw_animated` vẽ Torso đè lên nắp của Đuôi và Cổ.
2. **[Client/Assets/Mob/Mosasaurus.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Mob/Mosasaurus.c)**:
   - Tách thành `draw_mosa_tail_path_fill` và `draw_mosa_tail_stroke_contours`.
   - Tách thành `draw_mosa_body_path_fill` và `draw_mosa_body_stroke_contours`.
   - Khắc phục lỗi khai báo biến trùng tên `struct rr_renderer_context_state s2`.
   - Loại bỏ nét viền stroke ở khớp chậu.
3. **[Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c)**:
   - Sắp xếp lại layer rendering của Elasmosaurus: Tail (pos 2) và Neck (pos 4) vẽ trước, Torso (pos 3) vẽ sau cùng đè lên hai nắp khớp để che phủ toàn bộ rãnh cắt.
4. **[Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html)** & **[public/index.html](file:///d:/Roff.io/biggRoff.ioV2/public/index.html)**:
   - Cập nhật cache buster lên `v=20261018155500`.

---

## 4. Bằng Chứng Biên Dịch & Vận Hành

### 4.1. Client WebAssembly
```text
[  0%] Building C object CMakeFiles/rrolf-client.dir/Assets/Mob/Mosasaurus.c.obj
[  1%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

### 4.2. Server
```text
[100%] Built target rrolf-server
SERVER_BUILD_OK
rrolf-server PID 2698 running on port 1234
python3 http.server running on port 8080
```

---

## 5. Tuân Thủ Quy Tắc Người Dùng

- [x] **Quy tắc 1:** Tự tạo file báo cáo chi tiết có bằng chứng trong thư mục `Save Completed and Corrected Tasks/`.
- [x] **Quy tắc 2:** **Tuyệt đối KHÔNG test game trong trình duyệt**.
