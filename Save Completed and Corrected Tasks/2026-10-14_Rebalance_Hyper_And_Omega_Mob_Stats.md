# Báo Cáo: Cân Bằng Lại Máu & Sát Thương Của Mob Hyper và Omega (Hệ Số 15x & 2x/2.5x)

**Ngày giờ thực hiện:** 2026-10-14 20:44:00 (UTC+7)  
**Người thực hiện (AI):** Antigravity AI  
**Thư mục lưu trữ:** `Save Completed and Corrected Tasks/`  
**Trạng thái:** ✅ Đã hoàn thành 100%, biên dịch Server & Client thành công, khởi động lại dịch vụ game

---

## 1. Yêu cầu của người dùng

1. **Đo hệ số nhân máu từ Mob Exotic lên Mob Ancient:**
   - Dùng chính hệ số nhân máu này để áp dụng cho Mob Hyper và Mob Omega, khắc phục tình trạng máu của 2 phẩm cấp cao nhất này bị yếu so với đà tăng trưởng trước đó.
2. **Cấu hình sát thương (Damage):**
   - Sát thương Mob Hyper = **2 lần** sát thương Mob Ancient (`Hyper_damage = 2 * Ancient_damage`).
   - Sát thương Mob Omega = **2.5 lần** sát thương Mob Hyper (`Omega_damage = 2.5 * Hyper_damage`).

---

## 2. Đo đạc & Tính toán số liệu

Dữ liệu gốc trong [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c) tại bảng `RR_MOB_RARITY_SCALING`:
- **Exotic (index 6):** Máu = `2,560` | Sát thương = `61.5` | Bán kính = `5.5`
- **Ancient (index 7):** Máu = `38,400` | Sát thương = `105` | Bán kính = `7.0`

### A. Hệ số nhân Máu (Health Multiplier):
$$\text{Hệ số nhân} = \frac{\text{Máu Ancient}}{\text{Máu Exotic}} = \frac{38,400}{2,560} = \mathbf{15.0\text{x}}$$

Áp dụng lũy tiến hệ số **15x** cho các cấp tiếp theo:
- **Hyper Health:** $38,400 \times 15 = \mathbf{576,000}$ *(Trước đây chỉ là 115,200 - tức chỉ x3)*
- **Omega Health:** $576,000 \times 15 = \mathbf{8,640,000}$ *(Trước đây chỉ là 345,600 - tức chỉ x3)*

### B. Hệ số nhân Sát Thương (Damage Multiplier):
- **Ancient Damage:** `105`
- **Hyper Damage (gấp 2 lần Ancient):** $105 \times 2 = \mathbf{210}$ *(Trước đây là 125)*
- **Omega Damage (gấp 2.5 lần Hyper):** $210 \times 2.5 = \mathbf{525}$ *(Trước đây là 150)*

---

## 3. Bằng chứng mã nguồn đã chỉnh sửa

File: [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c)

```diff
struct rr_mob_rarity_scale RR_MOB_RARITY_SCALING[rr_rarity_id_max] = {
    {1,        2.5,    1   }, // Common
    {2.4,      4.25,   1.2 }, // Unusual
    {6,        7.25,   1.5 }, // Rare
    {14.4,     12.5,   2   }, // Epic
    {40,       21.25,  2.8 }, // Legendary
    {192,      36.25,  4   }, // Mythic
    {2560,     61.5,   5.5 }, // Exotic
    {38400,    105,    7   }, // Ancient
-   {115200,   125,    8   }, // Hyper
-   {345600,   150,    9   }, // Omega
+   {576000,   210,    8   }, // Hyper (Máu x15 từ Ancient: 38400 * 15 = 576000; Dame x2 từ Ancient: 105 * 2 = 210)
+   {8640000,  525,    9   }, // Omega (Máu x15 từ Hyper: 576000 * 15 = 8640000; Dame x2.5 từ Hyper: 210 * 2.5 = 525)
};
```

---

## 4. Biên dịch & Triển khai (Deploy)

- **Biên dịch Server:** Hoàn tất thành công (`SERVER_BUILD_OK`).
- **Biên dịch WebAssembly Client:** Hoàn tất thành công (`CLIENT_BUILD_OK`).
- **Cache-Buster Web:** Đã cập nhật phiên bản web mới nhất `v=20261014204250` trong `Client/public/index.html`.
- **Dịch vụ mạng:** Cả Master Server (port 55554), Game Server (port 1234) và Web Server (port 8080) đã được khởi động lại thành công.
