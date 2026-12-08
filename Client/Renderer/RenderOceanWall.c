#include <Client/Renderer/RenderOceanWall.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Assets/Render.h>
#include <Shared/Crypto.h>
#include <Shared/HellCreekWall.h>
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// -------------------------------------------------------------
// MESOZOIC SEA (Đại Dương Tiền Sử Kỷ Trung Sinh)
// Bản nâng cấp toàn diện:
// 1. Tường đa tầng địa chất phong phú, nhiều dải màu sắc
// 2. Vỏ sò xòe & Vỏ ốc tận dụng render của Sea Snail (rr_sea_snail_body_draw)
// 3. Tận dụng mob Kelp (rr_kelp_draw) làm decor đại thụ dưới nước
// 4. San hô & sinh vật to bản, cành thân mập mạp, bo tròn, không xơ xác
// 5. Decor rải nền phân bố ngẫu nhiên tự nhiên (triệt tiêu hàng thẳng)
// 6. Đồng bộ 100% biên dạng va chạm hitbox với server (HellCreek/Garden)
// -------------------------------------------------------------

#define EDGE_STEPS 16

// -------------------------------------------------------------
// HASH MIXER ĐỘ PHÂN GIẢI CAO
// -------------------------------------------------------------
static inline uint64_t ocean_cell_hash(int32_t x, int32_t y, uint64_t salt)
{
    uint64_t z = ((uint64_t)(uint32_t)x << 32) | (uint32_t)y;
    z ^= salt;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static inline bool is_wall_cell(struct rr_maze_grid *grid, uint32_t dim, int32_t x, int32_t y)
{
    if (x < 0 || y < 0 || x >= (int32_t)dim || y >= (int32_t)dim)
        return true;
    return grid[y * dim + x].difficulty == 0;
}

static inline bool is_floor_cell(struct rr_maze_grid *grid, uint32_t dim, int32_t x, int32_t y)
{
    if (x < 0 || y < 0 || x >= (int32_t)dim || y >= (int32_t)dim)
        return false;
    return grid[y * dim + x].difficulty > 0;
}

static inline float rr_fast_dist(float x1, float y1, float x2, float y2)
{
    float dx = fabsf(x1 - x2);
    float dy = fabsf(y1 - y2);
    return (dx > dy) ? (dx + 0.5f * dy) : (dy + 0.5f * dx);
}

// -------------------------------------------------------------
// BIÊN DẠNG SÓNG BÀO MÒN TỰ NHIÊN (ĐỒNG BỘ 100% HITBOX SERVER HELLCREEK/GARDEN)
// -------------------------------------------------------------
static inline float rr_ocean_reef_bump_v(int32_t edge_x, int32_t cell_y, float world_y, float grid_size)
{
    return rr_hc_wall_bump_v(edge_x, cell_y, world_y, grid_size);
}

static inline float rr_ocean_reef_bump_h(int32_t cell_x, int32_t edge_y, float world_x, float grid_size)
{
    return rr_hc_wall_bump_h(cell_x, edge_y, world_x, grid_size);
}

// -------------------------------------------------------------
// 1. TẬN DỤNG RENDER SEA SNAIL LÀM VỎ ỐC BIỂN CỔ ĐẠI (SEA SNAIL SHELL)
// -------------------------------------------------------------
static void draw_ocean_sea_snail_shell(struct rr_renderer *r, float x, float y,
                                      float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale * 0.40f);

    // Đổ bóng nhẹ phía dưới vỏ ốc
    rr_renderer_set_fill(r, 0x4006151c);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 8.0f, 10.0f, 65.0f);
    rr_renderer_fill(r);

    // Vẽ vỏ ốc chuẩn của game từ SeaSnail.c
    rr_sea_snail_body_draw(r);

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// 2. VỎ SÒ XÒE QUẠT TIỀN SỬ (PREHISTORIC FAN SCALLOP SHELL)
// Dạng vỏ sò nan quạt uốn cong với các rãnh xòe xà cừ ngọc trai
// -------------------------------------------------------------
static void draw_ocean_scallop_shell(struct rr_renderer *r, float x, float y,
                                    float radius, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, angle);

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Thân vỏ sò xòe quạt xà cừ ngà #E4EDE7, viền tone-sur-tone #869E92
    rr_renderer_set_fill(r, COLOR_OCEAN_SCALLOP_FILL);
    rr_renderer_set_stroke(r, COLOR_OCEAN_SCALLOP_BORDER);
    rr_renderer_set_line_width(r, 3.5f);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -radius * 0.25f, radius * 0.55f); // Khớp bản lề
    rr_renderer_line_to(r, -radius * 0.45f, radius * 0.50f);
    rr_renderer_bezier_curve_to(r, -radius * 0.90f, radius * 0.10f,
                                -radius * 0.85f, -radius * 0.65f,
                                0.0f, -radius * 0.85f); // Đỉnh xòe quạt
    rr_renderer_bezier_curve_to(r, radius * 0.85f, -radius * 0.65f,
                                radius * 0.90f, radius * 0.10f,
                                radius * 0.45f, radius * 0.50f);
    rr_renderer_line_to(r, radius * 0.25f, radius * 0.55f);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // 5 đường gân nan quạt tỏa từ bản lề ra viền ngoài
    rr_renderer_set_stroke(r, COLOR_OCEAN_SCALLOP_BORDER);
    rr_renderer_set_line_width(r, 2.4f);
    for (int i = -2; i <= 2; ++i)
    {
        float fa = (float)i * 0.32f - (float)M_PI * 0.5f;
        float fx = cosf(fa) * (radius * 0.78f);
        float fy = sinf(fa) * (radius * 0.78f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, (float)i * 4.0f, radius * 0.50f);
        rr_renderer_quadratic_curve_to(r, fx * 0.5f, fy * 0.5f, fx, fy);
        rr_renderer_stroke(r);
    }

    // Điểm nhấn viền bản lề
    rr_renderer_set_fill(r, 0xffc5d9ce);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, radius * 0.52f, radius * 0.18f);
    rr_renderer_fill(r);

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// 3. TẬN DỤNG MOB KELP CÓ SẴN TRONG GAME LÀM DECOR ĐỈNH VÁCH & ĐÁY BIỂN
// (Chỉ đổi màu & kích thước cho decor, TUYỆT ĐỐI KHÔNG sửa file Mob/Kelp.c)
// -------------------------------------------------------------
static void draw_ocean_mob_kelp_decor(struct rr_renderer *r, float x, float y,
                                     float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale);

    // Đổ bóng chân bụi tảo
    rr_renderer_set_fill(r, 0x4506151c);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 18.0f);
    rr_renderer_fill(r);

    // Màu kelp decor đậm hơn: Áp bộ lọc xanh sẫm đại dương sâu
    // Giữ nguyên Mob Kelp trong game không sửa, chỉ phủ màu đậm cho decor
    rr_renderer_add_color_filter(r, 0xff07200e, 0.52f);

    // Vẽ bụi Kelp gốc từ Mob/Kelp.c
    rr_kelp_draw(r);

    rr_renderer_reset_color_filter(r);

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// 4. HÓA THẠCH CÚC ĐÁ LỚN (GIANT AMMONITE FOSSIL)
// -------------------------------------------------------------
static void draw_ocean_cliff_ammonite(struct rr_renderer *r, float x, float y,
                                      float radius, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, angle);

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    rr_renderer_set_fill(r, COLOR_OCEAN_FOSSIL_FILL);
    rr_renderer_set_stroke(r, COLOR_OCEAN_FOSSIL_BORDER);
    rr_renderer_set_line_width(r, 3.8f);

    rr_renderer_begin_path(r);
    const int STEPS = 28;
    for (int i = 0; i <= STEPS; ++i)
    {
        float t = (float)i / (float)STEPS;
        float theta = t * 4.0f * (float)M_PI;
        float rad = radius * (0.18f + 0.82f * (t * t));
        float px = rad * cosf(theta);
        float py = rad * sinf(theta);
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);
    rr_renderer_fill(r);

    // Tâm rốn vỏ
    rr_renderer_set_fill(r, COLOR_OCEAN_STRATA_DARK);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, radius * 0.18f);
    rr_renderer_fill(r);

    // Vách ngăn buồng khí hình cánh hoa
    rr_renderer_set_stroke(r, COLOR_OCEAN_FOSSIL_BORDER);
    rr_renderer_set_line_width(r, 2.4f);
    for (int s = 1; s <= 9; ++s)
    {
        float t = (float)s / 10.0f;
        float theta = t * 4.0f * (float)M_PI;
        float r_inner = radius * (0.16f + 0.70f * (t * t));
        float r_outer = radius * (0.24f + 0.78f * (t * t));

        float x1 = r_inner * cosf(theta);
        float y1 = r_inner * sinf(theta);
        float x2 = r_outer * cosf(theta + 0.35f);
        float y2 = r_outer * sinf(theta + 0.35f);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, x1, y1);
        rr_renderer_quadratic_curve_to(r, (x1 + x2) * 0.5f - 2.0f, (y1 + y2) * 0.5f + 2.0f, x2, y2);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// 5. SINH VẬT ĐỈNH VÁCH: TO BẢN, THÂN CÀNH MẬP MẠP, KHÔNG XƠ XÁC
// 0: Huệ biển Crinoid (thân to, cánh hoa lông vũ dày kín)
// 1: San hô cành sừng hươu cam đào mập mạp (bản to, cành dày 10px)
// 2: Bụi đại thụ Tảo bẹ khổng lồ (Dùng mob Kelp của game)
// 3: Khối san hô não ngọc lam to bản
// 4: Vỏ ốc Sea Snail & Vỏ sò quạt cổ đại
// -------------------------------------------------------------

// 0. Huệ biển cổ sinh Crinoid (Cành thân mập mạp, tán xòe to tròn)
static void draw_ocean_clifftop_crinoid_chunky(struct rr_renderer *r, float cx, float cy,
                                             float R, float rot)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, rot);

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Cuống thân mập mạp to bản (Thân dày 8px, viền 11px - chấm dứt thân mảnh xơ xác)
    rr_renderer_set_stroke(r, COLOR_OCEAN_CRINOID_BORDER);
    rr_renderer_set_line_width(r, 11.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, R * 0.45f);
    rr_renderer_quadratic_curve_to(r, -R * 0.18f, R * 0.20f, 0, 0);
    rr_renderer_stroke(r);

    rr_renderer_set_stroke(r, COLOR_OCEAN_CRINOID_FILL);
    rr_renderer_set_line_width(r, 7.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, R * 0.45f);
    rr_renderer_quadratic_curve_to(r, -R * 0.18f, R * 0.20f, 0, 0);
    rr_renderer_stroke(r);

    // 5 cánh lông vũ xòe to bản, các lá lông tròn trịa phủ kín
    for (int i = 0; i < 5; ++i)
    {
        float a = (float)i * (2.0f * (float)M_PI / 5.0f);
        float arm_len = R * 0.95f;
        float ax = cosf(a) * arm_len;
        float ay = sinf(a) * arm_len;

        // Nhánh tay chính to bản
        rr_renderer_set_stroke(r, COLOR_OCEAN_CRINOID_BORDER);
        rr_renderer_set_line_width(r, 8.5f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0, 0);
        rr_renderer_quadratic_curve_to(r, ax * 0.5f, ay * 0.5f, ax, ay);
        rr_renderer_stroke(r);

        rr_renderer_set_stroke(r, COLOR_OCEAN_CRINOID_FILL);
        rr_renderer_set_line_width(r, 5.5f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0, 0);
        rr_renderer_quadratic_curve_to(r, ax * 0.5f, ay * 0.5f, ax, ay);
        rr_renderer_stroke(r);

        // Các thùy hoa tròn mập ôm dọc cánh tay
        for (int p = 1; p <= 3; ++p)
        {
            float pt = (float)p / 4.0f;
            float px = ax * pt;
            float py = ay * pt;

            float p1x = px + cosf(a + 1.1f) * (R * 0.26f);
            float p1y = py + sinf(a + 1.1f) * (R * 0.26f);
            float p2x = px + cosf(a - 1.1f) * (R * 0.26f);
            float p2y = py + sinf(a - 1.1f) * (R * 0.26f);

            // Búp lá bo tròn to bản
            rr_renderer_set_fill(r, 0xffa59be0);
            rr_renderer_set_stroke(r, COLOR_OCEAN_CRINOID_BORDER);
            rr_renderer_set_line_width(r, 3.2f);
            rr_renderer_begin_path(r);
            rr_renderer_arc(r, p1x, p1y, R * 0.12f);
            rr_renderer_arc(r, p2x, p2y, R * 0.12f);
            rr_renderer_fill(r);
            rr_renderer_stroke(r);
        }
    }

    // Tâm đài chén (Calyx) to tròn nổi bật
    rr_renderer_set_fill(r, 0xffb5aae8);
    rr_renderer_set_stroke(r, COLOR_OCEAN_CRINOID_BORDER);
    rr_renderer_set_line_width(r, 4.5f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, R * 0.32f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

// 1. San hô cành đào cam mập mạp (Chunky Coral Spire - Thay thế cành mảnh xơ xác)
static void draw_ocean_clifftop_coral_chunky(struct rr_renderer *r, float cx, float cy,
                                            float R, float rot)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, rot);

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Gốc san hô đá vôi to tròn vững chãi
    rr_renderer_set_fill(r, COLOR_OCEAN_SEAFAN_BORDER);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, R * 0.35f);
    rr_renderer_fill(r);

    // 5 cành san hô lớn to mập mạp (bề rộng nét 10.0px, viền 14.0px)
    static const float coral_angles[5] = { -2.1f, -1.6f, -1.1f, -0.6f, -0.1f };
    static const float coral_lengths[5] = { 0.75f, 0.95f, 1.05f, 0.90f, 0.70f };

    for (int i = 0; i < 5; ++i)
    {
        float a = coral_angles[i];
        float clen = R * coral_lengths[i];
        float bx = cosf(a) * clen;
        float by = sinf(a) * clen;

        // Cành chính dày dặn mập mạp
        rr_renderer_set_stroke(r, COLOR_OCEAN_SEAFAN_BORDER);
        rr_renderer_set_line_width(r, 14.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0, 0);
        rr_renderer_quadratic_curve_to(r, bx * 0.45f, by * 0.5f, bx, by);
        rr_renderer_stroke(r);

        rr_renderer_set_stroke(r, COLOR_OCEAN_SEAFAN_FILL);
        rr_renderer_set_line_width(r, 9.5f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0, 0);
        rr_renderer_quadratic_curve_to(r, bx * 0.45f, by * 0.5f, bx, by);
        rr_renderer_stroke(r);

        // Đầu cành san hô bo tròn tròn xoe (Bulbous Coral Tips)
        rr_renderer_set_fill(r, 0xffff9e7a); // Đầu cành cam sáng
        rr_renderer_set_stroke(r, COLOR_OCEAN_SEAFAN_BORDER);
        rr_renderer_set_line_width(r, 3.5f);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, bx, by, R * 0.16f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Nhánh phụ nhỏ ở giữa cành
        float mid_x = bx * 0.55f + cosf(a + 0.8f) * (R * 0.28f);
        float mid_y = by * 0.55f + sinf(a + 0.8f) * (R * 0.28f);
        rr_renderer_set_stroke(r, COLOR_OCEAN_SEAFAN_BORDER);
        rr_renderer_set_line_width(r, 9.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, bx * 0.5f, by * 0.5f);
        rr_renderer_line_to(r, mid_x, mid_y);
        rr_renderer_stroke(r);

        rr_renderer_set_stroke(r, COLOR_OCEAN_SEAFAN_FILL);
        rr_renderer_set_line_width(r, 6.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, bx * 0.5f, by * 0.5f);
        rr_renderer_line_to(r, mid_x, mid_y);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_arc(r, mid_x, mid_y, R * 0.13f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// 2. Khối san hô não ngọc lam to bản (Chunky Brain Coral)
static void draw_ocean_clifftop_dome_coral_chunky(struct rr_renderer *r, float cx, float cy,
                                                  float R, float rot)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, rot);

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Bán cầu tròn đầy đặn
    rr_renderer_set_fill(r, COLOR_OCEAN_DOME_CORAL_FILL);
    rr_renderer_set_stroke(r, COLOR_OCEAN_DOME_CORAL_BORDER);
    rr_renderer_set_line_width(r, 5.0f);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, R * 0.90f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Mê cung rãnh san hô não to rõ nét
    rr_renderer_set_stroke(r, COLOR_OCEAN_DOME_CORAL_BORDER);
    rr_renderer_set_line_width(r, 4.0f);

    for (int ring = 1; ring <= 3; ++ring)
    {
        float ring_r = R * (0.24f * (float)ring);
        rr_renderer_begin_path(r);
        const int STEPS = 12;
        for (int i = 0; i <= STEPS; ++i)
        {
            float th = (float)i * (2.0f * (float)M_PI / (float)STEPS);
            float meander = 1.0f + 0.18f * sinf(4.0f * th + (float)ring);
            float px = cosf(th) * (ring_r * meander);
            float py = sinf(th) * (ring_r * meander);
            if (i == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Bộ phân phối vẽ sinh vật đỉnh vách (To bản, mập mạp)
static void draw_ocean_clifftop_decor_dispatcher(struct rr_renderer *r, uint32_t type,
                                                float cx, float cy, float R, float rot)
{
    switch (type % 5)
    {
    case 0:
        // Huệ biển Crinoid cành thân mập mạp
        draw_ocean_clifftop_crinoid_chunky(r, cx, cy, R * 1.15f, rot);
        break;
    case 1:
        // San hô cành sừng hươu cam đào to mập
        draw_ocean_clifftop_coral_chunky(r, cx, cy, R * 1.10f, rot);
        break;
    case 2:
        // Tận dụng Mob Kelp có sẵn của game (thu nhỏ 2 lần theo yêu cầu)
        draw_ocean_mob_kelp_decor(r, cx, cy, 1.1f, rot);
        break;
    case 3:
        // San hô não ngọc lam to bản
        draw_ocean_clifftop_dome_coral_chunky(r, cx, cy, R * 1.05f, rot);
        break;
    case 4:
    default:
        // Cụm vỏ ốc Sea Snail & vỏ sò xòe quạt
        draw_ocean_sea_snail_shell(r, cx - 18.0f, cy, 1.1f, rot);
        draw_ocean_scallop_shell(r, cx + 18.0f, cy, 32.0f, rot + 1.2f);
        break;
    }
}

// -------------------------------------------------------------
// KHỐI ĐÁ NGỌC THẠCH TIỀN SỬ MÉO MÓ TỰ NHIÊN (#236279)
// Triệt tiêu hoàn toàn hình hộp chữ nhật nhân tạo, tạo phiến đá phong hóa méo mó
// -------------------------------------------------------------
static void draw_ocean_weathered_rock_slab(struct rr_renderer *r, float cx, float cy,
                                           float rx, float ry, uint64_t seed)
{
    float rot = (float)(seed & 127) * 0.049f;
    float cos_a = cosf(rot);
    float sin_a = sinf(rot);

    float ph1 = (float)((seed >> 8) & 255) * 0.0245f;
    float ph2 = (float)((seed >> 16) & 255) * 0.0245f;

    const int STEPS = 8;
    float step_ang = 2.0f * (float)M_PI / (float)STEPS;

    // 1. Bóng đổ chìm dưới đáy biển tăng cảm giác nổi khối
    rr_renderer_set_fill(r, 0x40071820);
    rr_renderer_begin_path(r);
    for (int i = 0; i < STEPS; ++i)
    {
        float th = (float)i * step_ang;
        float perturb = 1.0f + 0.28f * sinf(2.0f * th + ph1) + 0.18f * cosf(3.0f * th + ph2);
        float lx = cosf(th) * ((rx + 4.0f) * perturb);
        float ly = sinf(th) * ((ry + 3.0f) * perturb);
        float px = (cx + 3.0f) + lx * cos_a - ly * sin_a;
        float py = (cy + 4.0f) + lx * sin_a + ly * cos_a;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // 2. Thân phiến đá méo mó ngọc bích sẫm #236279 với viền tone-sur-tone sẫm #164657
    rr_renderer_set_fill(r, COLOR_OCEAN_WALL_PLATEAU);
    rr_renderer_set_stroke(r, COLOR_OCEAN_CORAL_CRUST_BORDER); // 0xff164657
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    for (int i = 0; i < STEPS; ++i)
    {
        float th = (float)i * step_ang;
        float perturb = 1.0f + 0.28f * sinf(2.0f * th + ph1) + 0.18f * cosf(3.0f * th + ph2);
        float lx = cosf(th) * (rx * perturb);
        float ly = sinf(th) * (ry * perturb);
        float px = cx + lx * cos_a - ly * sin_a;
        float py = cy + lx * sin_a + ly * cos_a;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // 3. Khe nứt & sống thạch anh sáng tự nhiên vắt ngang khối đá (#2E7D9B)
    rr_renderer_set_stroke(r, COLOR_OCEAN_WALL_HIGHLIGHT);
    rr_renderer_set_line_width(r, 2.2f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_begin_path(r);
    float h0x = cx - rx * 0.52f * cos_a;
    float h0y = cy - rx * 0.52f * sin_a;
    float h1x = cx + rx * 0.10f * cos_a - ry * 0.20f * sin_a;
    float h1y = cy + rx * 0.10f * sin_a + ry * 0.20f * cos_a;
    float h2x = cx + rx * 0.55f * cos_a;
    float h2y = cy + rx * 0.55f * sin_a;
    rr_renderer_move_to(r, h0x, h0y);
    rr_renderer_line_to(r, h1x, h1y);
    rr_renderer_line_to(r, h2x, h2y);
    rr_renderer_stroke(r);
}

// -------------------------------------------------------------
// 6. ĐA TẦNG ĐỊA CHẤT VÁCH ĐÁ NHIỀU MÀU (GIẢI QUYẾT TRIỆT ĐỂ LỖI "TƯỜNG 1 MÀU")
// Vẽ các dải trầm tích màu sắc tương phản rõ rệt trên CẢ Ô TRONG VÀ Ô MÉP!
// -------------------------------------------------------------
static void draw_ocean_geological_strata_rich(struct rr_renderer *r, int32_t nx, int32_t ny, float G,
                                             bool left_floor, bool right_floor, bool top_floor, bool bottom_floor,
                                             uint8_t detail_level)
{
    float bx = nx * G;
    float by = ny * G;
    float x_start = bx + (left_floor ? 28.0f : 0.0f);
    float x_end   = bx + G - (right_floor ? 28.0f : 0.0f);
    if (x_end <= x_start) return;

    uint64_t seed = ocean_cell_hash(nx, ny, 0x55cc33bbULL);

    // 1. Dải đá vôi trắng ngọc bích sáng rực rỡ (Chalk / Calcite Strata) #4FB0CC
    float y_base1 = by + G * 0.26f;
    if (!top_floor || y_base1 > by + 34.0f)
    {
        rr_renderer_set_stroke(r, COLOR_OCEAN_STRATA_CHALK);
        rr_renderer_set_line_width(r, 6.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_begin_path(r);
        const int steps = 14;
        for (int k = 0; k <= steps; ++k)
        {
            float t = (float)k / (float)steps;
            float px = x_start + t * (x_end - x_start);
            float wave = 9.0f * sinf(px * 0.014f + (float)ny * 1.8f) +
                         4.5f * cosf(px * 0.028f);
            float py = y_base1 + wave;
            if (k == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    // 2. Dải trầm tích san hô đỏ & oxit sắt cổ đại #A34932 (Màu sắc tương phản mạnh)
    float y_base2 = by + G * 0.50f;
    rr_renderer_set_stroke(r, COLOR_OCEAN_STRATA_IRON);
    rr_renderer_set_line_width(r, 5.5f);
    rr_renderer_begin_path(r);
    for (int k = 0; k <= 14; ++k)
    {
        float t = (float)k / 14.0f;
        float px = x_start + t * (x_end - x_start);
        float wave = 8.0f * sinf(px * 0.018f + 1.4f + (float)ny * 2.2f) +
                     4.0f * cosf(px * 0.035f);
        float py = y_base2 + wave;
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // 3. Vỉa đá bazan sẫm màu đáy ngầm #0C222C (Tạo chiều sâu bóng râm)
    float y_base3 = by + G * 0.74f;
    if (!bottom_floor || y_base3 < by + G - 34.0f)
    {
        rr_renderer_set_stroke(r, COLOR_OCEAN_STRATA_BASALT);
        rr_renderer_set_line_width(r, 6.5f);
        rr_renderer_begin_path(r);
        for (int k = 0; k <= 14; ++k)
        {
            float t = (float)k / 14.0f;
            float px = x_start + t * (x_end - x_start);
            float wave = 10.0f * sinf(px * 0.012f + 2.5f + (float)ny * 1.1f) +
                         5.0f * cosf(px * 0.024f);
            float py = y_base3 + wave;
            if (k == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    // 4. Khối đá ngọc thạch tiền sử méo mó tự nhiên (#236279 - Triệt tiêu hình hộp chữ nhật)
    if ((seed & 1) != 0 && (!left_floor && !right_floor))
    {
        float scx = bx + G * (0.42f + ((float)(seed & 31) / 31.0f) * 0.16f);
        float scy = by + G * (0.42f + ((float)((seed >> 5) & 31) / 31.0f) * 0.16f);
        float srx = G * 0.24f;
        float sry = G * 0.18f;
        draw_ocean_weathered_rock_slab(r, scx, scy, srx, sry, seed);
    }

    // 5. Khảm hóa thạch vỏ ốc Sea Snail hoặc Cúc đá trên vách đá (Cấp 2+)
    if (detail_level >= 2 && ((seed % 100) < 48))
    {
        float fx = bx + G * (0.32f + ((float)((seed >> 16) & 255) / 255.0f) * 0.36f);
        float fy = by + G * (0.32f + ((float)((seed >> 24) & 255) / 255.0f) * 0.36f);
        float frot = (float)(seed & 15) * 0.42f;

        if ((seed & 2) != 0)
        {
            // Vỏ ốc Sea Snail khảm trên vách đá
            draw_ocean_sea_snail_shell(r, fx, fy, 0.95f, frot);
        }
        else
        {
            // Vỏ sò xòe quạt khảm trên vách đá
            draw_ocean_scallop_shell(r, fx, fy, 26.0f, frot);
        }
    }
}

// -------------------------------------------------------------
// VẼ TOÀN BỘ VÁCH ĐÁ BIỂN TIỀN SỬ (RENDER OCEAN REEF WALL)
// -------------------------------------------------------------
void render_ocean_reef_wall(struct rr_renderer *r,
                            struct rr_maze_grid *grid,
                            uint32_t maze_dim,
                            float grid_size,
                            double leftX, double topY,
                            double rightX, double bottomY,
                            uint8_t detail_level,
                            uint8_t hide_decor)
{
    uint8_t lvl = detail_level;
    if (lvl < 1) lvl = 1;
    if (lvl > 4) lvl = 4;

    float G = grid_size;
    float pad = 2.0f;
    float cam_x = (float)(leftX + rightX) * 0.5f;
    float cam_y = (float)(topY + bottomY) * 0.5f;

    int edge_steps = (lvl >= 4) ? 10 : ((lvl == 3) ? 8 : 6);
    float load_dist_full = (lvl >= 4) ? 8500.0f : ((lvl == 3) ? 6000.0f : 4200.0f);
    float load_dist_decor = (lvl >= 4) ? 7500.0f : ((lvl == 3) ? 5200.0f : 3600.0f);
    float load_dist_companion = (lvl >= 4) ? 4800.0f : ((lvl == 3) ? 3500.0f : 2500.0f);

    int32_t nx0 = (int32_t)floorf((float)(leftX / G)) - 1;
    int32_t ny0 = (int32_t)floorf((float)(topY / G)) - 1;
    int32_t nx1 = (int32_t)ceilf((float)(rightX / G)) + 1;
    int32_t ny1 = (int32_t)ceilf((float)(bottomY / G)) + 1;

    if (nx0 < 0) nx0 = 0;
    if (ny0 < 0) ny0 = 0;
    if (nx1 > (int32_t)maze_dim) nx1 = (int32_t)maze_dim;
    if (ny1 > (int32_t)maze_dim) ny1 = (int32_t)maze_dim;

    // =========================================================
    // PASS 1: Base Wall Fills & Đa Tầng Địa Chất Đầy Màu Sắc
    // =========================================================
    for (int32_t ny = ny0; ny < ny1; ++ny)
    {
        for (int32_t nx = nx0; nx < nx1; ++nx)
        {
            if (!is_wall_cell(grid, maze_dim, nx, ny))
                continue;

            float x0 = nx * G;
            float y0 = ny * G;
            float x1 = x0 + G;
            float y1 = y0 + G;

            float cell_cx = x0 + G * 0.5f;
            float cell_cy = y0 + G * 0.5f;
            float dist = rr_fast_dist(cell_cx, cell_cy, cam_x, cam_y);

            bool left_floor   = is_floor_cell(grid, maze_dim, nx - 1, ny);
            bool right_floor  = is_floor_cell(grid, maze_dim, nx + 1, ny);
            bool top_floor    = is_floor_cell(grid, maze_dim, nx, ny - 1);
            bool bottom_floor = is_floor_cell(grid, maze_dim, nx, ny + 1);

            float x0_ext = left_floor   ? x0 : (x0 - pad);
            float x1_ext = right_floor  ? x1 : (x1 + pad);
            float y0_ext = top_floor    ? y0 : (y0 - pad);
            float y1_ext = bottom_floor ? y1 : (y1 + pad);

            // Màu tường sẫm đồng nhất theo yêu cầu (loại bỏ ô nhạt xen kẽ)
            uint32_t wall_fill = COLOR_OCEAN_WALL_FILL;

            if (!left_floor && !right_floor && !top_floor && !bottom_floor)
            {
                rr_renderer_set_fill(r, wall_fill);
                rr_renderer_fill_rect(r, x0 - pad, y0 - pad, G + 2.0f * pad, G + 2.0f * pad);
                if (lvl >= 2 && !hide_decor && dist <= load_dist_decor)
                {
                    draw_ocean_geological_strata_rich(r, nx, ny, G, false, false, false, false, lvl);
                }
                continue;
            }

            // Ô mép vách lượn sóng
            rr_renderer_set_fill(r, wall_fill);
            rr_renderer_begin_path(r);

            if (top_floor || left_floor)
                rr_renderer_move_to(r, x0, y0);
            else
                rr_renderer_move_to(r, x0_ext, y0_ext);

            // Cạnh trên
            if (top_floor)
            {
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float px = x0 + (float)k * (G / (float)edge_steps);
                    float py = y0 - rr_ocean_reef_bump_h(nx, ny, px, G);
                    rr_renderer_line_to(r, px, py);
                }
            }
            else rr_renderer_line_to(r, x1_ext, y0_ext);

            // Cạnh phải
            if (right_floor)
            {
                if (!top_floor) rr_renderer_line_to(r, x1, y0);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float py = y0 + (float)k * (G / (float)edge_steps);
                    float px = x1 + rr_ocean_reef_bump_v(nx + 1, ny, py, G);
                    rr_renderer_line_to(r, px, py);
                }
            }
            else rr_renderer_line_to(r, x1_ext, y1_ext);

            // Cạnh dưới
            if (bottom_floor)
            {
                if (!right_floor) rr_renderer_line_to(r, x1, y1);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float px = x1 - (float)k * (G / (float)edge_steps);
                    float py = y1 + rr_ocean_reef_bump_h(nx, ny + 1, px, G);
                    rr_renderer_line_to(r, px, py);
                }
            }
            else rr_renderer_line_to(r, x0_ext, y1_ext);

            // Cạnh trái
            if (left_floor)
            {
                if (!bottom_floor) rr_renderer_line_to(r, x0, y1);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float py = y1 - (float)k * (G / (float)edge_steps);
                    float px = x0 - rr_ocean_reef_bump_v(nx, ny, py, G);
                    rr_renderer_line_to(r, px, py);
                }
            }
            else rr_renderer_line_to(r, x0_ext, y0_ext);

            rr_renderer_close_path(r);
            rr_renderer_fill(r);

            // VẼ ĐA TẦNG ĐỊA CHẤT TRÊN CẢ Ô MÉP ĐỂ TƯỜNG CÓ NHIỀU MÀU SẮC!
            if (lvl >= 2 && !hide_decor && dist <= load_dist_decor)
            {
                draw_ocean_geological_strata_rich(r, nx, ny, G, left_floor, right_floor, top_floor, bottom_floor, lvl);
            }
        }
    }

    // =========================================================
    // PASS 2: Drop Shadow Đại Dương Thẳm
    // =========================================================
    if (lvl > 1)
    {
        rr_renderer_set_stroke(r, COLOR_OCEAN_SHADOW);
        rr_renderer_set_line_width(r, 20.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);

        for (int32_t ny = ny0; ny < ny1; ++ny)
        {
            for (int32_t nx = nx0; nx < nx1; ++nx)
            {
                if (!is_wall_cell(grid, maze_dim, nx, ny))
                    continue;

                float cell_cx = nx * G + G * 0.5f;
                float cell_cy = ny * G + G * 0.5f;
                float dist = rr_fast_dist(cell_cx, cell_cy, cam_x, cam_y);
                if (dist > load_dist_decor)
                    continue;

                float x0 = nx * G;
                float y0 = ny * G;
                float x1 = x0 + G;
                float y1 = y0 + G;

                bool left_floor   = is_floor_cell(grid, maze_dim, nx - 1, ny);
                bool right_floor  = is_floor_cell(grid, maze_dim, nx + 1, ny);
                bool top_floor    = is_floor_cell(grid, maze_dim, nx, ny - 1);
                bool bottom_floor = is_floor_cell(grid, maze_dim, nx, ny + 1);

                if (top_floor)
                {
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, x0, y0);
                    for (int k = 1; k <= edge_steps; ++k)
                    {
                        float px = x0 + (float)k * (G / (float)edge_steps);
                        float py = y0 - rr_ocean_reef_bump_h(nx, ny, px, G);
                        rr_renderer_line_to(r, px, py);
                    }
                    rr_renderer_stroke(r);
                }
                if (right_floor)
                {
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, x1, y0);
                    for (int k = 1; k <= edge_steps; ++k)
                    {
                        float py = y0 + (float)k * (G / (float)edge_steps);
                        float px = x1 + rr_ocean_reef_bump_v(nx + 1, ny, py, G);
                        rr_renderer_line_to(r, px, py);
                    }
                    rr_renderer_stroke(r);
                }
                if (bottom_floor)
                {
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, x1, y1);
                    for (int k = 1; k <= edge_steps; ++k)
                    {
                        float px = x1 - (float)k * (G / (float)edge_steps);
                        float py = y1 + rr_ocean_reef_bump_h(nx, ny + 1, px, G);
                        rr_renderer_line_to(r, px, py);
                    }
                    rr_renderer_stroke(r);
                }
                if (left_floor)
                {
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, x0, y1);
                    for (int k = 1; k <= edge_steps; ++k)
                    {
                        float py = y1 - (float)k * (G / (float)edge_steps);
                        float px = x0 - rr_ocean_reef_bump_v(nx, ny, py, G);
                        rr_renderer_line_to(r, px, py);
                    }
                    rr_renderer_stroke(r);
                }
            }
        }
    }

    // =========================================================
    // PASS 3: Tone-sur-tone Contour Stroke (Viền #0F2E3A chuẩn 4.8px)
    // =========================================================
    rr_renderer_set_stroke(r, COLOR_OCEAN_WALL_STROKE);
    rr_renderer_set_line_width(r, 4.8f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    for (int32_t ny = ny0; ny < ny1; ++ny)
    {
        for (int32_t nx = nx0; nx < nx1; ++nx)
        {
            if (!is_wall_cell(grid, maze_dim, nx, ny))
                continue;

            float cell_cx = nx * G + G * 0.5f;
            float cell_cy = ny * G + G * 0.5f;
            float dist = rr_fast_dist(cell_cx, cell_cy, cam_x, cam_y);
            if (dist > load_dist_full)
                continue;

            float x0 = nx * G;
            float y0 = ny * G;
            float x1 = x0 + G;
            float y1 = y0 + G;

            bool left_floor   = is_floor_cell(grid, maze_dim, nx - 1, ny);
            bool right_floor  = is_floor_cell(grid, maze_dim, nx + 1, ny);
            bool top_floor    = is_floor_cell(grid, maze_dim, nx, ny - 1);
            bool bottom_floor = is_floor_cell(grid, maze_dim, nx, ny + 1);

            if (top_floor)
            {
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x0, y0);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float px = x0 + (float)k * (G / (float)edge_steps);
                    float py = y0 - rr_ocean_reef_bump_h(nx, ny, px, G);
                    rr_renderer_line_to(r, px, py);
                }
                rr_renderer_stroke(r);
            }
            if (right_floor)
            {
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x1, y0);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float py = y0 + (float)k * (G / (float)edge_steps);
                    float px = x1 + rr_ocean_reef_bump_v(nx + 1, ny, py, G);
                    rr_renderer_line_to(r, px, py);
                }
                rr_renderer_stroke(r);
            }
            if (bottom_floor)
            {
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x1, y1);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float px = x1 - (float)k * (G / (float)edge_steps);
                    float py = y1 + rr_ocean_reef_bump_h(nx, ny + 1, px, G);
                    rr_renderer_line_to(r, px, py);
                }
                rr_renderer_stroke(r);
            }
            if (left_floor)
            {
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x0, y1);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float py = y1 - (float)k * (G / (float)edge_steps);
                    float px = x0 - rr_ocean_reef_bump_v(nx, ny, py, G);
                    rr_renderer_line_to(r, px, py);
                }
                rr_renderer_stroke(r);
            }
        }
    }

    if (lvl <= 1 || hide_decor)
        return;

    // =========================================================
    // PASS 4: Sinh Vật & San Hô Đỉnh Vách To Bản Mập Mạp (Cấp 3+ & Ultra)
    // Dùng mob Kelp, Huệ biển Crinoid to bản, San hô cành đào mập
    // =========================================================
    if (lvl >= 3)
    {
        uint32_t life_threshold = (lvl >= 4) ? 75 : 55;
        uint32_t comp_threshold = (lvl >= 4) ? 58 : 38;

        for (int32_t ny = ny0; ny < ny1; ++ny)
        {
            for (int32_t nx = nx0; nx < nx1; ++nx)
            {
                if (!is_wall_cell(grid, maze_dim, nx, ny))
                    continue;

                float cell_cx = nx * G + G * 0.5f;
                float cell_cy = ny * G + G * 0.5f;
                float dist = rr_fast_dist(cell_cx, cell_cy, cam_x, cam_y);
                if (dist > load_dist_full)
                    continue;

                uint64_t tseed = ocean_cell_hash(nx, ny, 0xee4477aaULL);
                if ((tseed % 100) >= life_threshold)
                    continue;

                float x0 = nx * G;
                float y0 = ny * G;

                float rx = (float)((tseed >> 16) & 255) / 255.0f;
                float ry = (float)((tseed >> 24) & 255) / 255.0f;
                float tx = x0 + (0.18f + rx * 0.64f) * G;
                float ty = y0 + (0.18f + ry * 0.64f) * G;
                float trot = (float)((tseed >> 8) & 0xff) * 0.0245f;
                float tscale = 1.8f + ((float)((tseed >> 12) & 255) / 255.0f) * 0.7f;

                uint32_t life_type = (uint32_t)((tseed >> 4) % 5);
                draw_ocean_clifftop_decor_dispatcher(r, life_type, tx, ty, tscale * 42.0f, trot);

                // Sinh vật mọc kèm
                if (dist <= load_dist_companion && (((tseed >> 6) % 100) < comp_threshold))
                {
                    float cx2 = x0 + (0.82f - rx * 0.64f) * G;
                    float cy2 = y0 + (0.82f - ry * 0.64f) * G;
                    float rot2 = trot + 2.1f;
                    float sc2 = tscale * 0.88f;
                    uint32_t comp_type = (life_type + 2) % 5;
                    draw_ocean_clifftop_decor_dispatcher(r, comp_type, cx2, cy2, sc2 * 42.0f, rot2);
                }
            }
        }
    }
}

// -------------------------------------------------------------
// VẼ NỀN ĐÁY BIỂN TIỀN SỬ (RENDER PREHISTORIC OCEAN BACKGROUND)
// Cải tiến:
// 1. Phân bố decor hoàn toàn ngẫu nhiên (chống hàng thẳng tắp)
// 2. Tích hợp vỏ ốc Sea Snail, vỏ sò xòe quạt, bụi Kelp của game
// -------------------------------------------------------------
void render_ocean_prehistoric_background(struct rr_renderer *r,
                                         double leftX, double topY,
                                         double rightX, double bottomY,
                                         uint8_t detail_level,
                                         uint8_t hide_decor,
                                         uint8_t hide_background)
{
    float w = (float)(rightX - leftX);
    float h = (float)(bottomY - topY);
    if (w <= 0.0f || h <= 0.0f) return;

    // 1. Nền bùn cát đáy biển sâu thẳm #0E3745
    rr_renderer_set_fill(r, COLOR_OCEAN_BG_BASE);
    rr_renderer_fill_rect(r, (float)leftX - 4.0f, (float)topY - 4.0f, w + 8.0f, h + 8.0f);

    if (hide_background)
        return;

    // 2. Dải cát phù sa & rãnh đáy biển uốn lượn tự nhiên
    const float SEDIMENT_PERIOD = 960.0f;
    const float SEDIMENT_THICKNESS = 360.0f;
    const float SLANT = 0.22f;

    float X_STEP = (w > 6000.0f) ? 360.0f : ((w > 3000.0f) ? 240.0f : 120.0f);
    if (detail_level <= 1) X_STEP *= 1.5f;

    int32_t k_start = (int32_t)floor((topY - SLANT * rightX - 250.0) / SEDIMENT_PERIOD) - 1;
    int32_t k_end   = (int32_t)ceil((bottomY - SLANT * leftX + 250.0) / SEDIMENT_PERIOD) + 1;

    float x_start = floorf(((float)leftX - 120.0f) / X_STEP) * X_STEP;
    float x_end   = ceilf(((float)rightX + 120.0f) / X_STEP) * X_STEP;
    int count = (int)ceilf((x_end - x_start) / X_STEP) + 1;
    if (count > 128) count = 128;

    for (int32_t k = k_start; k <= k_end; ++k)
    {
        float base_y = (float)k * SEDIMENT_PERIOD;

        uint32_t fill_color;
        int m = (k % 3 + 3) % 3;
        if (m == 0) fill_color = COLOR_OCEAN_BG_TRENCH;
        else if (m == 1) fill_color = COLOR_OCEAN_BG_SILT;
        else fill_color = COLOR_OCEAN_BG_TURQUOISE;

        rr_renderer_set_fill(r, fill_color);
        rr_renderer_begin_path(r);

        for (int i = 0; i < count; ++i)
        {
            float x = x_start + (float)i * X_STEP;
            float crest = base_y + SLANT * x +
                          115.0f * sinf(x * 0.0013f + (float)k * 2.1f) +
                          45.0f * cosf(x * 0.0028f + (float)k * 0.9f);
            if (i == 0) rr_renderer_move_to(r, x, crest);
            else rr_renderer_line_to(r, x, crest);
        }

        for (int i = count - 1; i >= 0; --i)
        {
            float x = x_start + (float)i * X_STEP;
            float crest = base_y + SLANT * x +
                          115.0f * sinf(x * 0.0013f + (float)k * 2.1f) +
                          45.0f * cosf(x * 0.0028f + (float)k * 0.9f);
            rr_renderer_line_to(r, x, crest + SEDIMENT_THICKNESS);
        }

        rr_renderer_close_path(r);
        rr_renderer_fill(r);
    }

    // 3. Vệt sóng nắng xuyên nước (Caustics) uốn lượn mờ ảo
    if (detail_level >= 2)
    {
        rr_renderer_set_stroke(r, COLOR_OCEAN_BG_CAUSTIC);
        rr_renderer_set_line_width(r, 28.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);

        for (int32_t k = k_start; k <= k_end; k += 2)
        {
            float base_y = (float)k * SEDIMENT_PERIOD + 200.0f;
            rr_renderer_begin_path(r);
            for (int i = 0; i < count; ++i)
            {
                float x = x_start + (float)i * X_STEP;
                float cy = base_y + SLANT * x +
                           85.0f * sinf(x * 0.0021f + (float)k * 1.5f) +
                           35.0f * cosf(x * 0.0042f);
                if (i == 0) rr_renderer_move_to(r, x, cy);
                else rr_renderer_line_to(r, x, cy);
            }
            rr_renderer_stroke(r);
        }
    }

    if (detail_level <= 1 || hide_decor)
        return;

    // 4. VẬT THỂ RẢI ĐÁY BIỂN TIỀN SỬ (PHÂN BỐ NGẪU NHIÊN TRIỆT ĐỂ, KHÔNG HÀNG THẲNG)
    const float CELL = 420.0f;
    int32_t cx0 = (int32_t)floor((leftX - 120.0) / CELL);
    int32_t cy0 = (int32_t)floor((topY - 120.0) / CELL);
    int32_t cx1 = (int32_t)ceil((rightX + 120.0) / CELL);
    int32_t cy1 = (int32_t)ceil((bottomY + 120.0) / CELL);

    float cam_x = (float)(leftX + rightX) * 0.5f;
    float cam_y = (float)(topY + bottomY) * 0.5f;
    float load_dist_bg = (detail_level >= 4) ? 7500.0f : ((detail_level == 3) ? 5000.0f : 3500.0f);

    for (int32_t cy = cy0; cy <= cy1; ++cy)
    {
        for (int32_t cx = cx0; cx <= cx1; ++cx)
        {
            uint64_t h = rr_get_hash(((uint64_t)(uint32_t)cx << 32) ^
                                     ((uint32_t)cy * 0x85ebca6bU) ^ 0xa341316c14be11dbULL);

            // Bẻ gãy hoàn toàn tính thẳng hàng bằng nhiễu lượng giác hai chiều
            float jx = ((float)(h & 0xffff) / 65535.0f - 0.5f) * CELL * 0.95f;
            float jy = ((float)((h >> 16) & 0xffff) / 65535.0f - 0.5f) * CELL * 0.95f;
            float n_offset_x = 95.0f * sinf((float)cx * 1.73f + (float)cy * 2.19f);
            float n_offset_y = 95.0f * cosf((float)cx * 2.41f + (float)cy * 1.57f);

            float bx = (float)cx * CELL + (CELL * 0.5f) + jx + n_offset_x;
            float by = (float)cy * CELL + (CELL * 0.5f) + jy + n_offset_y;

            uint32_t type = h % 6;

            float dist = rr_fast_dist(bx, by, cam_x, cam_y);
            if (dist > load_dist_bg && type != 1)
                continue;

            float rang = (float)((h >> 20) & 255) * 0.0245f;

            switch (type)
            {
            case 0:
            {
                // Vỏ ốc Sea Snail nằm trên cát
                draw_ocean_sea_snail_shell(r, bx, by, 0.90f, rang);
                break;
            }
            case 1:
            {
                // Vỏ sò xòe quạt xà cừ ngọc trai
                draw_ocean_scallop_shell(r, bx, by, 32.0f, rang);
                break;
            }
            case 2:
            {
                // Bụi Kelp có sẵn của game mọc trên đáy biển (thu nhỏ 2 lần theo yêu cầu)
                draw_ocean_mob_kelp_decor(r, bx, by, 0.9f, rang);
                break;
            }
            case 3:
            {
                // Hóa thạch cúc đá lớn vùi cát
                float rad = 28.0f + (float)((h >> 16) & 15) * 1.2f;
                draw_ocean_cliff_ammonite(r, bx, by, rad, rang);
                break;
            }
            case 4:
            {
                // Sao biển đuôi rắn tiền sử to bản
                struct rr_renderer_context_state st;
                rr_renderer_context_state_init(r, &st);
                rr_renderer_translate(r, bx, by);
                rr_renderer_rotate(r, rang);
                rr_renderer_scale(r, 1.35f);

                rr_renderer_set_stroke(r, COLOR_OCEAN_BG_STAR_BORDER);
                rr_renderer_set_line_width(r, 4.2f);
                for (int i = 0; i < 5; ++i)
                {
                    float a = (float)i * (2.0f * (float)M_PI / 5.0f);
                    float ax = cosf(a) * 26.0f;
                    float ay = sinf(a) * 26.0f;
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, 0, 0);
                    rr_renderer_quadratic_curve_to(r, ax * 0.5f + cosf(a + 0.6f) * 6.0f,
                                                   ay * 0.5f + sinf(a + 0.6f) * 6.0f,
                                                   ax, ay);
                    rr_renderer_stroke(r);
                }

                rr_renderer_set_stroke(r, COLOR_OCEAN_BG_STAR_FILL);
                rr_renderer_set_line_width(r, 2.5f);
                for (int i = 0; i < 5; ++i)
                {
                    float a = (float)i * (2.0f * (float)M_PI / 5.0f);
                    float ax = cosf(a) * 26.0f;
                    float ay = sinf(a) * 26.0f;
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, 0, 0);
                    rr_renderer_quadratic_curve_to(r, ax * 0.5f + cosf(a + 0.6f) * 6.0f,
                                                   ay * 0.5f + sinf(a + 0.6f) * 6.0f,
                                                   ax, ay);
                    rr_renderer_stroke(r);
                }

                rr_renderer_set_fill(r, COLOR_OCEAN_BG_STAR_FILL);
                rr_renderer_set_stroke(r, COLOR_OCEAN_BG_STAR_BORDER);
                rr_renderer_set_line_width(r, 3.2f);
                rr_renderer_begin_path(r);
                rr_renderer_arc(r, 0, 0, 8.5f);
                rr_renderer_fill(r);
                rr_renderer_stroke(r);

                rr_renderer_context_state_free(r, &st);
                break;
            }
            case 5:
            default:
            {
                // Tảng đá cuội bazan đáy biển ngập nước
                float rw = 22.0f + (float)((h >> 16) & 15);
                float rh = 15.0f + (float)((h >> 20) & 15);
                struct rr_renderer_context_state st;
                rr_renderer_context_state_init(r, &st);
                rr_renderer_translate(r, bx, by);
                rr_renderer_rotate(r, rang);

                rr_renderer_set_fill(r, COLOR_OCEAN_BG_PEBBLE_FILL);
                rr_renderer_set_stroke(r, COLOR_OCEAN_BG_PEBBLE_BORDER);
                rr_renderer_set_line_width(r, 3.2f);
                rr_renderer_begin_path(r);
                rr_renderer_arc(r, 0, 0, rw * 0.85f);
                rr_renderer_fill(r);
                rr_renderer_stroke(r);

                rr_renderer_context_state_free(r, &st);
                break;
            }
            }
        }
    }
}
