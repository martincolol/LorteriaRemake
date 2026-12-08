# Báo Cáo: Bổ Sung Luật Rớt Rarity Cho Mob (Common/Uncommon 2 Rarity, Rare+ 3 Rarity, Max Drop Ancient)

**Thời gian thực hiện:** 17/10/2026  
**Quy tắc tuân thủ nghiêm ngặt:** Không test game nếu không yêu cầu; Tạo file báo cáo rõ ràng có bằng chứng trong folder `Save Completed and Corrected Tasks/`.

---

## 1. Yêu Cầu Của Người Dùng
1. **Luật Mob Common & Mob Uncommon:**
   - Chỉ được drop đúng **2 rarity** petal: `Common` và `Uncommon`.
2. **Luật Mob Rare trở lên (Rare, Epic, Legendary, Mythic, Exotic, Ancient, Hyper, Omega):**
   - Luôn luôn drop đúng **3 rarity** petal.
3. **Luật không vượt cấp quái:**
   - Mob tuyệt đối **không drop petal có rarity cao hơn chính rarity của quái**.
4. **Luật giới hạn Max Rarity toàn server:**
   - Max rarity petal mà bất kỳ mob nào có thể drop là **Ancient** (không quái nào được drop Hyper hay Omega petal).
   - **Chỉ duy nhất mob Hyper và mob Omega mới được phép drop Ancient petal**. Mob Ancient (cấp 7) cũng không được drop Ancient petal (max là Exotic).
5. **Tỉ lệ rớt Ancient cho Hyper và Omega:**
   - **Mob Hyper:** Tỉ lệ rớt Ancient là **Tier 6: Mythic (~0.4%)**.
   - **Mob Omega:** Tỉ lệ rớt Ancient là **Tier 5: Legendary (~1.5%)**.

---

## 2. Bảng Phân Bổ Bậc Drop Chi Tiết Của Toàn Bộ 10 Cấp Mob

| Mob Rarity | Số Rarity Rơi | Dải Rarity Petal Có Thể Rớt | Trọng Số Cơ Bản (`base_weights`) | Tỉ Lệ Đỉnh (Max Tier Drop) |
| :--- | :---: | :--- | :--- | :--- |
| **0: Common** | **2** | `Common`, `Uncommon` | `{85.0, 15.0}` | Common 85%, Uncommon 15% |
| **1: Uncommon** | **2** | `Common`, `Uncommon` | `{45.0, 55.0}` | Common 45%, Uncommon 55% |
| **2: Rare** | **3** | `Common`, `Uncommon`, `Rare` | `{25.0, 60.0, 15.0}` | Rare 15% (Tier 3: Rare) |
| **3: Epic** | **3** | `Uncommon`, `Rare`, `Epic` | `{25.0, 60.0, 15.0}` | Epic 15% (Tier 3: Rare) |
| **4: Legendary** | **3** | `Rare`, `Epic`, `Legendary` | `{30.0, 55.0, 15.0}` | Legendary 15% (Tier 3: Rare) |
| **5: Mythic** | **3** | `Epic`, `Legendary`, `Mythic` | `{35.0, 55.0, 10.0}` | Mythic 10% |
| **6: Exotic** | **3** | `Legendary`, `Mythic`, `Exotic` | `{54.5, 45.0, 0.5}` | Exotic 0.5% |
| **7: Ancient** | **3** | `Legendary`, `Mythic`, `Exotic` | `{10.0, 70.0, 20.0}` | **Không rớt Ancient**, Max là Exotic 20% |
| **8: Hyper** | **3** | `Mythic`, `Exotic`, `Ancient` | `{18.0, 81.6, 0.4}` | **Ancient: 0.4% (Tier 6: Mythic rate)** |
| **9: Omega** | **3** | `Mythic`, `Exotic`, `Ancient` | `{20.0, 78.5, 1.5}` | **Ancient: 1.5% (Tier 5: Legendary rate)** |

---

## 3. Bằng Chứng Mã Nguồn (Code Evidence)

File [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):
```c
#define RR_MOB_DROP_TIER_MAX 3

struct rr_mob_drop_bracket
{
    uint8_t tier_count;
    uint8_t tiers[RR_MOB_DROP_TIER_MAX];
    double base_weights[RR_MOB_DROP_TIER_MAX];
};

static struct rr_mob_drop_bracket const RR_MOB_DROP_BRACKETS[rr_rarity_id_max] = {
    // 0: Common mob -> chỉ drop 2 rarity: Common (85%), Uncommon (15%)
    {2, {rr_rarity_id_common, rr_rarity_id_unusual, 0}, {85.0, 15.0, 0.0}},

    // 1: Uncommon mob -> chỉ drop 2 rarity: Common (45%), Uncommon (55%)
    {2, {rr_rarity_id_common, rr_rarity_id_unusual, 0}, {45.0, 55.0, 0.0}},

    // 2: Rare mob -> 3 rarity (max Rare): Common (25%), Uncommon (60%), Rare (15%)
    {3, {rr_rarity_id_common, rr_rarity_id_unusual, rr_rarity_id_rare}, {25.0, 60.0, 15.0}},

    // 3: Epic mob -> 3 rarity (max Epic): Uncommon (25%), Rare (60%), Epic (15%)
    {3, {rr_rarity_id_unusual, rr_rarity_id_rare, rr_rarity_id_epic}, {25.0, 60.0, 15.0}},

    // 4: Legendary mob -> 3 rarity (max Legendary): Rare (30%), Epic (55%), Legendary (15%)
    {3, {rr_rarity_id_rare, rr_rarity_id_epic, rr_rarity_id_legendary}, {30.0, 55.0, 15.0}},

    // 5: Mythic mob -> 3 rarity (max Mythic): Epic (35%), Legendary (55%), Mythic (10%)
    {3, {rr_rarity_id_epic, rr_rarity_id_legendary, rr_rarity_id_mythic}, {35.0, 55.0, 10.0}},

    // 6: Exotic mob -> 3 rarity (max Exotic): Legendary (54.5%), Mythic (45.0%), Exotic (0.5%)
    {3, {rr_rarity_id_legendary, rr_rarity_id_mythic, rr_rarity_id_exotic}, {54.5, 45.0, 0.5}},

    // 7: Ancient mob -> 3 rarity (max Exotic - KHÔNG drop Ancient): Legendary (10.0%), Mythic (70.0%), Exotic (20.0%)
    {3, {rr_rarity_id_legendary, rr_rarity_id_mythic, rr_rarity_id_exotic}, {10.0, 70.0, 20.0}},

    // 8: Hyper mob -> 3 rarity (max Ancient): Mythic (18.0%), Exotic (81.6%), Ancient (0.4% - Tier 6: Mythic drop rate)
    {3, {rr_rarity_id_mythic, rr_rarity_id_exotic, rr_rarity_id_ancient}, {18.0, 81.6, 0.4}},

    // 9: Omega mob -> 3 rarity (max Ancient): Mythic (20.0%), Exotic (78.5%), Ancient (1.5% - Tier 5: Legendary drop rate)
    {3, {rr_rarity_id_mythic, rr_rarity_id_exotic, rr_rarity_id_ancient}, {20.0, 78.5, 1.5}},
};
```

---

## 4. Biên Dịch & Trạng Thái Dịch Vụ
1. **Server Build:** `./build_server.sh` $\rightarrow$ `SERVER_BUILD_OK` (100%, 0 errors).
2. **Client Build:** `./build_client.sh` $\rightarrow$ `CLIENT_BUILD_OK` (100%, 0 errors).
3. **Cache-Buster:** Cập nhật `v=20261017191200` trong [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html).
4. **Dịch vụ mạng:** Khởi động `./start-all.sh`, kiểm tra endpoint `https://lorteria.tail94d283.ts.net/` trả về **`HTTP/2 200 OK`**.
5. **Tuân thủ quy tắc:** Không thực hiện test game trong browser.
