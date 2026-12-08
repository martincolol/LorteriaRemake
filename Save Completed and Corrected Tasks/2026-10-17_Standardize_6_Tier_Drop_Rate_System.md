# Báo Cáo: Chuẩn Hóa Hệ Thống 6 Cấp Độ Tỉ Lệ Drop (6-Tier Drop Rate System)

**Thời gian thực hiện:** 17/10/2026  
**Chế độ làm việc:** `/grill-me` Pair Programming & Resolution  
**Quy tắc tuân thủ nghiêm ngặt:** Không test game nếu không yêu cầu; Tạo file báo cáo rõ ràng có bằng chứng trong folder `Save Completed and Corrected Tasks/`.

---

## 1. Bối Cảnh & Vấn Đề Gốc
Người dùng nhận thấy tỉ lệ drop trong game bị trùng nhau, nhàm chán khi đánh các quái khác nhau:
- **Nguyên nhân cốt lõi trong code:** Cấu trúc bảng rớt cũ `RR_MOB_DROP_BRACKETS` bị giới hạn cứng chỉ có **3 loại phẩm cấp** (`uint8_t tiers[3]`), khiến mob nào cũng chỉ rớt quanh quẩn 3 phẩm cấp giống nhau.
- Thêm vào đó, các con số seed cũ được điền thủ công tùy ý (`0.004, 0.01, 0.02, 0.0333, 0.05, 0.0667, 0.10, 0.15, 0.20, 0.25, 0.40...`) không có sự phân tầng rõ rệt.
- Người dùng yêu cầu mở rộng thành **6 cấp độ tỉ lệ** rõ ràng:
  - Quái vẫn rớt đủ số lượng món đồ trong loot table (ví dụ quái có 3 món thì vẫn rớt cả 3).
  - Phẩm cấp (Rarity) của từng món được mở rộng dải từ 3 bậc lên tới **6 bậc phẩm cấp**.
  - Cấp thấp (Common) chiếm tỉ lệ rớt cao nhất, giảm dần về cấp cao theo `seed` thật sự.
  - Áp dụng chuẩn hóa toàn bộ mob trong game theo 6 mốc chuẩn này.

---

## 2. Hệ Thống 6 Cấp Độ Tỉ Lệ Chuẩn Đã Thống Nhất

| Cấp Độ (Tier) | Tên Phân Cấp | Khoảng Tỉ Lệ (Range) | Giá Trị Chuẩn (`Seed`) | Ý Nghĩa Thực Tế |
| :--- | :--- | :--- | :--- | :--- |
| **Tier 1** | **Common** | 40% – 70% | **`0.50f` (50%)** | Rất phổ biến, rớt thường xuyên (Candy H từ Bucket/Jack, Magnet...) |
| **Tier 2** | **Uncommon** | 25% – 40% | **`0.30f` (30%)** | Khá phổ biến (Candy H từ Bat/Spider, Azalea, Crown...) |
| **Tier 3** | **Rare** | 12% – 25% | **`0.15f` (15%)** | Mức vừa / trung bình (Fangs, Web, Feather, Club, Beak...) |
| **Tier 4** | **Epic** | 4% – 10% | **`0.06f` (6%)** | Hiếm (Scythe từ Jack, Berry từ Spider, Stinger, Sand...) |
| **Tier 5** | **Legendary** | 1% – 3% | **`0.015f` (1.5%)** | Rất hiếm (Meat từ Cá/Khủng long biển, Tổ chim, Moon từ Boulder...) |
| **Tier 6** | **Mythic** | 0.1% – 0.8% | **`0.004f` (0.4%)** | Cực hiếm / Jackpot (Meat từ T-Rex, Seed từ Tree, Lightning, Third Eye...) |

---

## 3. Bằng Chứng Thay Đổi Mã Nguồn (Code Evidence)

### 3.1. Khai báo 6 hằng số drop rate chuẩn trong [Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h)
```c
struct rr_loot_data
{
    uint8_t id;
    float seed;
};

// 6-tier standardized mob drop rates (Seed ranges & standards)
#define RR_DROP_RATE_COMMON     0.50f  // Tier 1: Common (~50%, 40-70%)
#define RR_DROP_RATE_UNCOMMON   0.30f  // Tier 2: Uncommon (~30%, 25-40%)
#define RR_DROP_RATE_RARE       0.15f  // Tier 3: Rare (~15%, 12-25%)
#define RR_DROP_RATE_EPIC       0.06f  // Tier 4: Epic (~6%, 4-10%)
#define RR_DROP_RATE_LEGENDARY  0.015f // Tier 5: Legendary (~1.5%, 1-3%)
#define RR_DROP_RATE_MYTHIC     0.004f // Tier 6: Mythic (~0.4%, 0.1-0.8%)
```

### 3.2. Mở rộng Drop Bracket lên 6 bậc phẩm cấp trượt theo cấp quái trong [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c)
```c
#define RR_MOB_DROP_TIER_MAX 6

struct rr_mob_drop_bracket
{
    uint8_t tier_count;
    uint8_t tiers[RR_MOB_DROP_TIER_MAX];
    double base_weights[RR_MOB_DROP_TIER_MAX];
};

static struct rr_mob_drop_bracket const RR_MOB_DROP_BRACKETS[rr_rarity_id_max] = {
    // 0: Common mob -> drops Common to Mythic (6 tiers)
    {6, {rr_rarity_id_common, rr_rarity_id_unusual, rr_rarity_id_rare, rr_rarity_id_epic, rr_rarity_id_legendary, rr_rarity_id_mythic},
        {50.0, 30.0, 15.0, 6.0, 1.5, 0.4}},

    // 1: Unusual mob -> drops Common to Mythic (6 tiers, mid boosted)
    {6, {rr_rarity_id_common, rr_rarity_id_unusual, rr_rarity_id_rare, rr_rarity_id_epic, rr_rarity_id_legendary, rr_rarity_id_mythic},
        {40.0, 35.0, 17.0, 6.0, 1.6, 0.4}},

    // 2: Rare mob -> sliding window: Unusual to Exotic (6 tiers)
    {6, {rr_rarity_id_unusual, rr_rarity_id_rare, rr_rarity_id_epic, rr_rarity_id_legendary, rr_rarity_id_mythic, rr_rarity_id_exotic},
        {45.0, 32.0, 16.0, 5.5, 1.2, 0.3}},

    // 3: Epic mob -> sliding window: Rare to Ancient (6 tiers)
    {6, {rr_rarity_id_rare, rr_rarity_id_epic, rr_rarity_id_legendary, rr_rarity_id_mythic, rr_rarity_id_exotic, rr_rarity_id_ancient},
        {45.0, 32.0, 16.0, 5.5, 1.2, 0.3}},

    // 4: Legendary mob -> sliding window: Epic to Hyper (6 tiers)
    {6, {rr_rarity_id_epic, rr_rarity_id_legendary, rr_rarity_id_mythic, rr_rarity_id_exotic, rr_rarity_id_ancient, rr_rarity_id_hyper},
        {45.0, 32.0, 16.0, 5.5, 1.2, 0.3}},

    // 5: Mythic mob -> sliding window: Legendary to Omega (6 tiers)
    {6, {rr_rarity_id_legendary, rr_rarity_id_mythic, rr_rarity_id_exotic, rr_rarity_id_ancient, rr_rarity_id_hyper, rr_rarity_id_omega},
        {45.0, 32.0, 16.0, 5.5, 1.2, 0.3}},

    // 6: Exotic mob -> sliding window: Mythic to Omega (5 tiers)
    {5, {rr_rarity_id_mythic, rr_rarity_id_exotic, rr_rarity_id_ancient, rr_rarity_id_hyper, rr_rarity_id_omega, 0},
        {48.0, 34.0, 14.0, 3.5, 0.5, 0.0}},

    // 7: Ancient mob -> sliding window: Exotic to Omega (4 tiers)
    {4, {rr_rarity_id_exotic, rr_rarity_id_ancient, rr_rarity_id_hyper, rr_rarity_id_omega, 0, 0},
        {50.0, 35.0, 12.0, 3.0, 0.0, 0.0}},

    // 8: Hyper mob -> sliding window: Ancient to Omega (3 tiers)
    {3, {rr_rarity_id_ancient, rr_rarity_id_hyper, rr_rarity_id_omega, 0, 0, 0},
        {60.0, 30.0, 10.0, 0.0, 0.0, 0.0}},

    // 9: Omega mob -> sliding window: Hyper to Omega (2 tiers)
    {2, {rr_rarity_id_hyper, rr_rarity_id_omega, 0, 0, 0, 0},
        {70.0, 30.0, 0.0, 0.0, 0.0, 0.0}},
};
```

### 3.3. Thuật toán phân bổ xác suất theo Seed thật sự trong [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c)
```c
void rr_calculate_drop_probabilities(float drop_constant, uint8_t mob_rarity,
                                     double out_chances[rr_rarity_id_max])
{
    for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
        out_chances[r] = 0.0;

    if (mob_rarity >= rr_rarity_id_max)
        mob_rarity = rr_rarity_id_max - 1;

    double s = (double)drop_constant;
    if (s < 0.0001) s = 0.0001;
    if (s > 1.0) s = 1.0;

    double factor = sqrt(s / 0.1);
    if (factor < 0.2) factor = 0.2;
    if (factor > 2.5) factor = 2.5;

    struct rr_mob_drop_bracket const *b = &RR_MOB_DROP_BRACKETS[mob_rarity];
    uint8_t count = b->tier_count;
    if (count > RR_MOB_DROP_TIER_MAX) count = RR_MOB_DROP_TIER_MAX;

    double weights[RR_MOB_DROP_TIER_MAX];
    double total_weight = 0.0;

    for (uint8_t k = 0; k < count; ++k)
    {
        double w = b->base_weights[k];
        if (k > 0)
        {
            w *= pow(factor, (double)k * 0.6);
        }
        weights[k] = w;
        total_weight += w;
    }

    if (total_weight <= 0.0)
    {
        total_weight = 1.0;
        weights[0] = 1.0;
    }

    for (uint8_t k = 0; k < count; ++k)
    {
        uint8_t tier = b->tiers[k];
        if (tier < rr_rarity_id_max)
        {
            out_chances[tier] += (weights[k] / total_weight);
        }
    }
}
```

### 3.4. Chuẩn hóa toàn bộ `RR_MOB_DATA` và mob Halloween
- **Jack-o'-Lantern:** Candy H (`RR_DROP_RATE_COMMON` = 50%), Scythe (`RR_DROP_RATE_EPIC` = 6%).
- **Pumpkin Candy Bucket:** Candy H (`RR_DROP_RATE_COMMON` = 50%).
- **Halloween Bat:** Fangs (`RR_DROP_RATE_RARE` = 15%), Candy H (`RR_DROP_RATE_UNCOMMON` = 30%).
- **Halloween Spider:** Web (`RR_DROP_RATE_RARE` = 15%), Berry (`RR_DROP_RATE_EPIC` = 6%), Candy H (`RR_DROP_RATE_UNCOMMON` = 30%).
- **Toàn bộ mob còn lại:** Quy chuẩn tất cả số lẻ về 6 mốc `RR_DROP_RATE_COMMON`, `RR_DROP_RATE_UNCOMMON`, `RR_DROP_RATE_RARE`, `RR_DROP_RATE_EPIC`, `RR_DROP_RATE_LEGENDARY`, `RR_DROP_RATE_MYTHIC`.

---

## 4. Biên Dịch & Trạng Thái Dịch Vụ
1. **Server Build:** `./build_server.sh` $\rightarrow$ `SERVER_BUILD_OK` (100%, 0 errors).
2. **Client Build:** `./build_client.sh` $\rightarrow$ `CLIENT_BUILD_OK` (100%, 0 errors).
3. **Cache-Buster:** Cập nhật `v=20261017185500` trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html).
4. **Dịch vụ mạng:** Khởi động `./start-all.sh`, kiểm tra endpoint `https://lorteria.tail94d283.ts.net/` trả về **`HTTP/2 200 OK`**.
5. **Tuân thủ quy tắc:** Không thực hiện test game trong browser.
