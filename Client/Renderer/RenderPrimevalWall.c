#include <Client/Renderer/RenderPrimevalWall.h>
#include <Client/Renderer/RenderHellCreekWall.h>
#include <Client/Renderer/Renderer.h>
#include <Shared/Crypto.h>
#include <Shared/HellCreekWall.h>
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// -------------------------------------------------------------
// PRIMEVAL FOREST (Rừng Nguyên Sinh Tiền Sử Thời Khủng Long)
// Thiết kế chuẩn hóa theo định hướng người dùng & 2 tài liệu quy chuẩn:
// 1. Tông màu chủ đạo: XANH LÁ (Green) & XÁM ĐẤT (Earthy Gray)
// 2. mob_style_and_assets_plan.md:
//    - Tối giản + Nhận diện tức thì chuẩn .io
//    - Viền Tone-sur-tone: Tuyệt đối KHÔNG dùng viền đen tuyền #000000
//    - Thân đá xám đất #566255, viền đá sẫm #343D33 (~35% darker)
//    - 1-2 nét nhận diện đặc trưng cốt lõi (Rễ bạnh rêu xanh & vết cào móng vuốt)
// 3. walkthrough.md:
//    - Bảng màu lá chuẩn #397B19 (viền #2C6212), sáng #43901E, tối #306815
//    - Bo góc 20 cho phần nhọn (đỉnh lá tròn trịa)
//    - 6 loại cây tiền sử đỉnh vách và decor tiền sử từ Hell Creek
// -------------------------------------------------------------

// Bảng màu vách (Wall): THIÊN VỀ XANH LÁ RỪNG CỔ SINH (Green-Dominant Prehistoric Wall)
#define COLOR_PRIMEVAL_WALL_FILL        0xff48853b // Đá rêu cổ sinh xanh lá đậm đà #48853B (RGB: 72, 133, 59)
#define COLOR_PRIMEVAL_WALL_STROKE      0xff2b5620 // Viền xanh rêu sẫm tone-sur-tone #2B5620 (KHÔNG dùng #000000!)
#define COLOR_PRIMEVAL_WALL_GRAIN       0xff62a850 // Thớ đá xanh ngọc bích sáng #62A850
#define COLOR_PRIMEVAL_SHADOW           0x2a1a3614 // Bóng đổ xanh rêu tự nhiên

// Hoa văn phiến đá & dải trầm tích vách tường
#define COLOR_PRIMEVAL_PLATE_FILL       0xff529444 // Phiến đá rêu nổi khối #529444
#define COLOR_PRIMEVAL_PLATE_BORDER     0xff336828 // Viền phiến đá tone-sur-tone #336828
#define COLOR_PRIMEVAL_STRATA_LIGHT     0xff60aa4e // Dải vân rêu xanh ngọc bích #60AA4E
#define COLOR_PRIMEVAL_STRATA_ACCENT    0xff76ce62 // Dải vân thạch anh lục sáng #76CE62
#define COLOR_PRIMEVAL_STRATA_DARK      0xff2c5820 // Dải vân mùn rêu sẫm #2C5820
#define COLOR_PRIMEVAL_CREVICE          0xff244a1a // Khe nứt phong hóa đá cổ #244A1A

#define COLOR_PRIMEVAL_ROOT_FILL        0xff6e5842 // Thân rễ gỗ cổ thụ ấm áp #6E5842
#define COLOR_PRIMEVAL_ROOT_STROKE      0xff463626 // Viền thân rễ tone-sur-tone #463626

#define COLOR_PRIMEVAL_CLAW_GROOVE      0xffa43220 // Đỏ đất sét hổ phách vết cào móng vuốt #A43220
#define COLOR_PRIMEVAL_CLAW_BORDER      0xff5e1a10 // Viền rãnh cào móng vuốt sẫm #5E1A10

// Bảng màu nền (Background): Mùn đất rừng nguyên sinh ẩm (Tách bạch với tường)
#define COLOR_PRIMEVAL_BG_BASE          0xff5e7a50 // Nền mùn rừng nguyên sinh ấm #5E7A50 (RGB: 94, 122, 80)
#define COLOR_PRIMEVAL_BG_MOSS          0xff4c6a40 // Dải trầm tích mùn rêu #4C6A40
#define COLOR_PRIMEVAL_BG_SILT          0xff749464 // Dải đất phù sa sáng #749464

#define EDGE_STEPS 16

// -------------------------------------------------------------
// HASH MIXER ĐỘ PHÂN GIẢI CAO (Tránh tương quan song song giữa các ô lân cận)
// -------------------------------------------------------------
static inline uint64_t primeval_cell_hash(int32_t x, int32_t y, uint64_t salt)
{
    uint64_t z = ((uint64_t)(uint32_t)x << 32) | (uint32_t)y;
    z ^= salt;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

// -------------------------------------------------------------
// MAZE GRID LOOKUP HELPERS (Chuẩn Hitbox Hell Creek: difficulty == 0 là wall)
// -------------------------------------------------------------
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
// 1. RỄ BẠNH VÈ CỔ THỤ PHONG HÓA (ĐẶC TRƯNG 1: XÁM ĐẤT & XANH LÁ)
// Rễ xám rêu phong hóa #4D584C, viền tone-sur-tone #2F372E, đệm rêu xanh #397B19
// -------------------------------------------------------------
static void draw_primeval_buttress_root(struct rr_renderer *r, float x, float y,
                                       float angle, float length, float width)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, angle);

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Thân rễ gỗ xám rêu phong hóa #4D584C, viền tone-sur-tone #2F372E (4.0px)
    rr_renderer_set_fill(r, COLOR_PRIMEVAL_ROOT_FILL);
    rr_renderer_set_stroke(r, COLOR_PRIMEVAL_ROOT_STROKE);
    rr_renderer_set_line_width(r, 4.0f);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -width * 0.5f, 0);
    rr_renderer_bezier_curve_to(r, -width * 0.45f, length * 0.35f,
                                -width * 0.20f, length * 0.75f,
                                0, length);
    rr_renderer_bezier_curve_to(r, width * 0.20f, length * 0.75f,
                                width * 0.45f, length * 0.35f,
                                width * 0.5f, 0);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Cổ rễ đệm thảm rêu xanh tươi phong hóa bo cong tự nhiên (ruột #397B19, viền #2C6212)
    rr_renderer_set_fill(r, COLOR_HC_LEAF_FILL);
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -width * 0.36f, length * 0.22f);
    rr_renderer_quadratic_curve_to(r, 0.0f, length * 0.38f, width * 0.36f, length * 0.22f);
    rr_renderer_quadratic_curve_to(r, 0.0f, length * 0.10f, -width * 0.36f, length * 0.22f);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// 2. VẾT CÀO MÓNG VUỐT KHỦNG LONG SĂN MỒI (THEROPOD CLAW MARKS - ĐẶC TRƯNG 2)
// 3 vệt cào dứt khoát trên đá xám đất, rãnh đỏ gỉ #7D2518, viền sẫm #40100A
// -------------------------------------------------------------
static void draw_primeval_claw_marks(struct rr_renderer *r, float x, float y,
                                    float angle, float scale)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale);

    rr_renderer_set_line_cap(r, 1);

    for (int i = -1; i <= 1; ++i)
    {
        float ox = (float)i * 12.0f;
        float len = 36.0f - fabsf((float)i) * 6.0f;

        // Viền rãnh sẫm màu tone-sur-tone #40100A
        rr_renderer_set_stroke(r, COLOR_PRIMEVAL_CLAW_BORDER);
        rr_renderer_set_line_width(r, 4.2f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, ox, -len * 0.5f);
        rr_renderer_bezier_curve_to(r, ox + 3.0f, 0, ox + 1.0f, len * 0.3f, ox - 1.0f, len * 0.5f);
        rr_renderer_stroke(r);

        // Lòng vết cào móng vuốt khủng long đỏ gỉ #7D2518
        rr_renderer_set_stroke(r, COLOR_PRIMEVAL_CLAW_GROOVE);
        rr_renderer_set_line_width(r, 2.2f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, ox, -len * 0.5f);
        rr_renderer_bezier_curve_to(r, ox + 3.0f, 0, ox + 1.0f, len * 0.3f, ox - 1.0f, len * 0.5f);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}



// -------------------------------------------------------------
// 4. 6 LOÀI CÂY TIỀN SỬ ĐỈNH VÁCH (CLIFFTOP CANOPY FLORA THEO WALKTHROUGH.MD)
// Tán lá xanh phủ rậm rạp trên vách đá xám đất, đỉnh lá bo tròn 20%
// -------------------------------------------------------------
static void draw_primeval_clifftop_plant(struct rr_renderer *r, uint32_t type,
                                        float cx, float cy, float R, float rot)
{
    switch (type % 6)
    {
    case 0:
        draw_hc_clifftop_fern_fast(r, cx, cy, R * 1.05f, rot);
        break;
    case 1:
        draw_hc_clifftop_ancient_fern_fast(r, cx, cy, R * 0.95f, rot);
        break;
    case 2:
        draw_hc_clifftop_star_cycad_fast(r, cx, cy, R * 1.05f, rot);
        break;
    case 3:
        draw_hc_clifftop_canopy_tree_fast(r, cx, cy, R * 1.10f, rot);
        break;
    case 4:
        draw_hc_clifftop_calamites_fast(r, cx, cy, R * 0.95f, rot);
        break;
    case 5:
    default:
        draw_hc_clifftop_amber_cycad_fast(r, cx, cy, R * 1.05f, rot);
        break;
    }
}

// -------------------------------------------------------------
// 5. VŨNG NƯỚC RỪNG NGUYÊN SINH (PREHISTORIC JUNGLE POOL)
// Vũng nước xanh ngọc bích méo mó tự nhiên, xoay góc tự do 360 độ (không dùng hình oval)
// -------------------------------------------------------------
static void draw_primeval_forest_pool(struct rr_renderer *r, float cx, float cy,
                                      float rx, float ry, float angle, uint64_t seed)
{
    float cos_a = cosf(angle);
    float sin_a = sinf(angle);

    float ph1 = (float)(seed & 255) * 0.0245f;
    float ph2 = (float)((seed >> 8) & 255) * 0.0245f;
    const int STEPS = 14;
    float step_ang = 2.0f * (float)M_PI / (float)STEPS;

    // 1. Bờ đất bùn ẩm viền quanh vũng nước méo mó tự nhiên
    rr_renderer_set_fill(r, 0x55303c2a);
    rr_renderer_begin_path(r);
    for (int i = 0; i < STEPS; ++i)
    {
        float th = (float)i * step_ang;
        float perturb = 1.0f + 0.24f * sinf(3.0f * th + ph1) + 0.16f * cosf(4.0f * th + ph2);
        float lx = cosf(th) * ((rx + 7.0f) * perturb);
        float ly = sinf(th) * ((ry + 6.0f) * perturb);
        float px = cx + lx * cos_a - ly * sin_a;
        float py = cy + lx * sin_a + ly * cos_a;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // 2. Lòng vũng nước rừng xanh ngọc bích #245842
    rr_renderer_set_fill(r, 0xff245842);
    rr_renderer_begin_path(r);
    for (int i = 0; i < STEPS; ++i)
    {
        float th = (float)i * step_ang;
        float perturb = 1.0f + 0.24f * sinf(3.0f * th + ph1) + 0.16f * cosf(4.0f * th + ph2);
        float lx = cosf(th) * (rx * perturb);
        float ly = sinf(th) * (ry * perturb);
        float px = cx + lx * cos_a - ly * sin_a;
        float py = cy + lx * sin_a + ly * cos_a;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // 3. Vệt sáng phản chiếu mặt nước hữu cơ xoay theo hồ #428E6C
    rr_renderer_set_fill(r, 0xaa428e6c);
    rr_renderer_begin_path(r);
    const int REF_STEPS = 10;
    float ref_step_ang = 2.0f * (float)M_PI / (float)REF_STEPS;
    float ref_ox = -rx * 0.22f;
    float ref_oy = -ry * 0.18f;
    float ref_rx = rx * 0.38f;
    float ref_ry = ry * 0.26f;
    for (int i = 0; i < REF_STEPS; ++i)
    {
        float th = (float)i * ref_step_ang;
        float perturb = 1.0f + 0.18f * sinf(3.0f * th + ph1);
        float lx = ref_ox + cosf(th) * (ref_rx * perturb);
        float ly = ref_oy + sinf(th) * (ref_ry * perturb);
        float px = cx + lx * cos_a - ly * sin_a;
        float py = cy + lx * sin_a + ly * cos_a;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
}

// -------------------------------------------------------------
// 6. PHIẾN ĐÁ RÊU PHONG HÓA MÉO MÓ TỰ NHIÊN (Weathered Rock Slabs)
// Đa giác 6 đỉnh góc cạnh sứt mẻ tự nhiên, TUYỆT ĐỐI KHÔNG dùng hình chữ nhật
// -------------------------------------------------------------
static void draw_primeval_weathered_rock_slab(struct rr_renderer *r, float cx, float cy,
                                              float rw, float rh, float angle, uint64_t seed)
{
    float c = cosf(angle);
    float s = sinf(angle);

    // 6 đỉnh của khối đá phong hóa với góc và bán kính hữu cơ
    static const float base_angles[6] = {
        0.35f, 1.45f, 2.65f, 3.60f, 4.70f, 5.75f
    };
    static const float base_rmul[6] = {
        1.05f, 0.88f, 1.12f, 0.95f, 1.08f, 0.85f
    };

    float vx[6], vy[6];
    for (int i = 0; i < 6; ++i)
    {
        float j_ang = ((float)((seed >> (i * 5)) & 31) / 31.0f - 0.5f) * 0.35f;
        float j_rad = ((float)((seed >> (i * 5 + 2)) & 31) / 31.0f - 0.5f) * 0.30f;
        float a = base_angles[i] + j_ang;
        float rad_x = rw * (base_rmul[i] + j_rad);
        float rad_y = rh * (base_rmul[i] + j_rad);
        float lx = cosf(a) * rad_x;
        float ly = sinf(a) * rad_y;
        vx[i] = cx + lx * c - ly * s;
        vy[i] = cy + lx * s + ly * c;
    }

    // Thân phiến đá rêu phong hóa nổi khối (#529444, viền tone-sur-tone #336828)
    rr_renderer_set_fill(r, COLOR_PRIMEVAL_PLATE_FILL);
    rr_renderer_set_stroke(r, COLOR_PRIMEVAL_PLATE_BORDER);
    rr_renderer_set_line_width(r, 3.5f);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_set_line_cap(r, 1);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, vx[0], vy[0]);
    for (int i = 1; i < 6; ++i)
        rr_renderer_line_to(r, vx[i], vy[i]);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Gờ thớ đá phong hóa sắc cạnh (Chiseled Rock Ridge / Highlight Cleavage) #62A850
    rr_renderer_set_stroke(r, COLOR_PRIMEVAL_WALL_GRAIN);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, vx[1], vy[1]);
    float mid_x = cx + (vx[4] - cx) * 0.25f;
    float mid_y = cy + (vy[4] - cy) * 0.25f;
    rr_renderer_line_to(r, mid_x, mid_y);
    rr_renderer_line_to(r, vx[4], vy[4]);
    rr_renderer_stroke(r);

    // Gờ nứt phụ nhỏ
    if ((seed & 1) != 0)
    {
        rr_renderer_set_stroke(r, COLOR_PRIMEVAL_PLATE_BORDER);
        rr_renderer_set_line_width(r, 2.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, mid_x, mid_y);
        rr_renderer_line_to(r, vx[3], vy[3]);
        rr_renderer_stroke(r);
    }
}

// -------------------------------------------------------------
// 7. THẢM RÊU LOANG LỔ MÉO MÓ TỰ NHIÊN (Organic Lobed Moss Patch)
// Biên dạng amoeba 16 đỉnh hữu cơ, TUYỆT ĐỐI KHÔNG dùng hình elip/tròn
// -------------------------------------------------------------
static void draw_primeval_organic_moss_patch(struct rr_renderer *r, float cx, float cy,
                                             float rx, float ry, float angle, uint64_t seed)
{
    float cos_a = cosf(angle);
    float sin_a = sinf(angle);

    float ph1 = (float)(seed & 255) * 0.0245f;
    float ph2 = (float)((seed >> 8) & 255) * 0.0245f;
    float ph3 = (float)((seed >> 16) & 255) * 0.0245f;

    const int STEPS = 16;
    float step_ang = 2.0f * (float)M_PI / (float)STEPS;

    // 1. Lớp rêu nền xanh mướt (Ruột #397B19, Viền #2C6212 3.5px) méo mó xoay tự do
    rr_renderer_set_fill(r, COLOR_HC_LEAF_FILL);
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 3.5f);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_set_line_cap(r, 1);

    rr_renderer_begin_path(r);
    for (int i = 0; i < STEPS; ++i)
    {
        float th = (float)i * step_ang;
        float perturb = 1.0f + 0.32f * sinf(3.0f * th + ph1)
                             + 0.20f * cosf(5.0f * th + ph2)
                             + 0.14f * sinf(7.0f * th + ph3);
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

    // 2. Chồi non rêu sáng bên trong (#43901E) méo mó theo hình dạng rêu ngoài
    float in_ox = -rx * 0.12f * cosf(ph1);
    float in_oy = -ry * 0.12f * sinf(ph1);
    float in_rx = rx * 0.52f;
    float in_ry = ry * 0.52f;

    rr_renderer_set_fill(r, COLOR_HC_LEAF_FILL_UPPER);
    rr_renderer_begin_path(r);
    for (int i = 0; i < STEPS; ++i)
    {
        float th = (float)i * step_ang;
        float perturb = 1.0f + 0.25f * sinf(3.0f * th + ph1 + 0.5f)
                             + 0.16f * cosf(5.0f * th + ph2 - 0.4f);
        float lx = in_ox + cosf(th) * (in_rx * perturb);
        float ly = in_oy + sinf(th) * (in_ry * perturb);
        float px = cx + lx * cos_a - ly * sin_a;
        float py = cy + lx * sin_a + ly * cos_a;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // 3. 1 đốm rêu con văng rải rác tạo độ loang lổ hữu cơ
    if ((seed & 3) != 0)
    {
        float fleck_ang = ph2 * 2.0f;
        float fleck_dist = rx * 1.15f;
        float lx = cosf(fleck_ang) * fleck_dist;
        float ly = sinf(fleck_ang) * fleck_dist;
        float fx = cx + lx * cos_a - ly * sin_a;
        float fy = cy + lx * sin_a + ly * cos_a;
        float fr = 4.5f + (float)((seed >> 24) & 7);

        rr_renderer_set_fill(r, COLOR_HC_LEAF_FILL);
        rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
        rr_renderer_set_line_width(r, 2.0f);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, fx, fy, fr);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);
    }
}

// -------------------------------------------------------------
// 8. HOA VĂN & ĐỊA TẦNG VÁCH ĐÁ RỪNG NGUYÊN SINH TIỀN SỬ
// (Polygonal Slabs, Wavy Strata, Jagged Crevices, Imprinted Fossils)
// Khắc chìm trực tiếp vào thân đá xanh rêu, tạo chiều sâu & hoa văn phong phú
// -------------------------------------------------------------
static void draw_primeval_geological_strata_and_motifs(struct rr_renderer *r, int32_t nx, int32_t ny, float G,
                                                       bool left_floor, bool right_floor, bool top_floor, bool bottom_floor,
                                                       uint8_t detail_level)
{
    float bx = nx * G;
    float by = ny * G;
    float x_start = bx + (left_floor ? 28.0f : 0.0f);
    float x_end   = bx + G - (right_floor ? 28.0f : 0.0f);
    if (x_end <= x_start) return;

    uint64_t seed = primeval_cell_hash(nx, ny, 0x73a5e821ULL);

    // 1. HOA VĂN PHIẾN ĐÁ RÊU PHONG HÓA MÉO MÓ TỰ NHIÊN (Weathered Rock Slabs)
    // Tỷ lệ ~30% ô mới có phiến đá, vị trí tự do rải khắp ô (không bị dồn xuống đáy!), xoay 360 độ ngẫu nhiên
    if ((seed % 100) < 30)
    {
        float pcx = bx + G * (0.20f + ((float)((seed >> 11) & 255) / 255.0f) * 0.60f);
        float pcy = by + G * (0.20f + ((float)((seed >> 19) & 255) / 255.0f) * 0.60f);
        float prw = 42.0f + ((float)((seed >> 7) & 31) / 31.0f) * 24.0f;
        float prh = 26.0f + ((float)((seed >> 15) & 31) / 31.0f) * 18.0f;
        float pang = ((float)((seed >> 27) & 255) / 255.0f) * 6.2831853f;

        if (pcx - prw < bx + 22.0f) pcx = bx + 22.0f + prw;
        if (pcx + prw > bx + G - 22.0f) pcx = bx + G - 22.0f - prw;
        if (pcy - prh < by + 22.0f) pcy = by + 22.0f + prh;
        if (pcy + prh > by + G - 22.0f) pcy = by + G - 22.0f - prh;

        draw_primeval_weathered_rock_slab(r, pcx, pcy, prw, prh, pang, seed ^ 0x9e3779b97f4a7c15ULL);
    }

    // 2. DẢI VÂN TRẦM TÍCH ĐỊA TẦNG RỪNG NGUYÊN SINH (Horizontal & Slanted Strata Layers)
    // KHÔNG BAO GIỜ CHẠY THẲNG HÀNG ĐỀU ĐẶN!
    // Lượn sóng macro theo tọa độ thế giới (nx, ny), có góc nghiêng và đứt đoạn tự nhiên
    float macro_y1 = 32.0f * sinf((float)nx * 0.38f + (float)ny * 0.75f) + 16.0f * cosf((float)nx * 0.82f);
    float macro_y2 = 26.0f * sinf((float)nx * 0.55f - (float)ny * 0.62f + 1.8f);
    float macro_y3 = 30.0f * cosf((float)nx * 0.32f + (float)ny * 0.95f + 2.4f);

    float tilt1 = (((float)((seed >> 5) & 31) / 31.0f) - 0.5f) * 22.0f;
    float tilt2 = (((float)((seed >> 13) & 31) / 31.0f) - 0.5f) * 20.0f;
    float tilt3 = (((float)((seed >> 21) & 31) / 31.0f) - 0.5f) * 24.0f;

    // Tầng 1: Dải vân rêu xanh ngọc bích tươi sáng (#60AA4E, 4.2px) - Đứt đoạn ~60% ô
    if (((seed >> 3) % 100) < 60)
    {
        float y_base1 = by + G * 0.28f + macro_y1;
        if (y_base1 > by + 26.0f && y_base1 < by + G - 26.0f)
        {
            rr_renderer_set_stroke(r, COLOR_PRIMEVAL_STRATA_LIGHT);
            rr_renderer_set_line_width(r, 4.2f);
            rr_renderer_set_line_cap(r, 1);
            rr_renderer_begin_path(r);
            int steps = 12;
            for (int k = 0; k <= steps; ++k)
            {
                float t = (float)k / (float)steps;
                float px = x_start + t * (x_end - x_start);
                float wave = 7.0f * sinf(px * 0.014f + (float)ny * 1.6f) +
                             3.5f * cosf(px * 0.030f) + (t - 0.5f) * tilt1;
                float py = y_base1 + wave;
                if (k == 0) rr_renderer_move_to(r, px, py);
                else rr_renderer_line_to(r, px, py);
            }
            rr_renderer_stroke(r);
        }
    }

    // Tầng 2: Mạch khoáng thạch anh lục mảnh sáng (#76CE62, 2.8px) - Hiếm xuất hiện ~35% ô
    if (((seed >> 17) % 100) < 35)
    {
        float y_base2 = by + G * 0.52f + macro_y2;
        if (y_base2 > by + 26.0f && y_base2 < by + G - 26.0f)
        {
            rr_renderer_set_stroke(r, COLOR_PRIMEVAL_STRATA_ACCENT);
            rr_renderer_set_line_width(r, 2.8f);
            rr_renderer_begin_path(r);
            int steps = 12;
            for (int k = 0; k <= steps; ++k)
            {
                float t = (float)k / (float)steps;
                float px = x_start + t * (x_end - x_start);
                float wave = 6.0f * sinf(px * 0.018f + 1.4f + (float)ny * 2.2f) +
                             3.0f * cosf(px * 0.038f) + (t - 0.5f) * tilt2;
                float py = y_base2 + wave;
                if (k == 0) rr_renderer_move_to(r, px, py);
                else rr_renderer_line_to(r, px, py);
            }
            rr_renderer_stroke(r);
        }
    }

    // Tầng 3: Dải vân than bùn mùn rêu sẫm (#2C5820, 4.2px) - Đứt đoạn tự nhiên ~55% ô
    if (((seed >> 25) % 100) < 55)
    {
        float y_base3 = by + G * 0.72f + macro_y3;
        if (y_base3 > by + 26.0f && y_base3 < by + G - 26.0f)
        {
            rr_renderer_set_stroke(r, COLOR_PRIMEVAL_STRATA_DARK);
            rr_renderer_set_line_width(r, 4.2f);
            rr_renderer_begin_path(r);
            int steps = 12;
            for (int k = 0; k <= steps; ++k)
            {
                float t = (float)k / (float)steps;
                float px = x_start + t * (x_end - x_start);
                float wave = 8.0f * sinf(px * 0.011f + 2.7f + (float)ny * 0.85f) +
                             4.0f * cosf(px * 0.024f) + (t - 0.5f) * tilt3;
                float py = y_base3 + wave;
                if (k == 0) rr_renderer_move_to(r, px, py);
                else rr_renderer_line_to(r, px, py);
            }
            rr_renderer_stroke(r);
        }
    }

    // 3. KHE NỨT PHONG HÓA ĐÁ CỔ ĐẠI (Organic Jagged Fractures & Crevices)
    // Xuất hiện thưa thớt (~32% ô), ziczac và nghiêng góc tự do
    if (((seed >> 9) % 100) < 32)
    {
        float crack_x = x_start + (x_end - x_start) * (0.20f + ((float)((seed >> 11) & 255) / 255.0f) * 0.60f);
        float cy0 = by + 24.0f + ((seed >> 7) & 15) * 4.0f;
        float crack_len = 50.0f + ((seed >> 3) & 15) * 5.0f;
        float cy1 = cy0 + crack_len;
        if (cy1 > by + G - 24.0f) cy1 = by + G - 24.0f;

        if (cy1 > cy0 + 22.0f)
        {
            rr_renderer_set_stroke(r, COLOR_PRIMEVAL_CREVICE);
            rr_renderer_set_line_width(r, 2.6f);
            rr_renderer_set_line_cap(r, 1);
            rr_renderer_set_line_join(r, 1);

            float slant_x = (((float)((seed >> 23) & 31) / 31.0f) - 0.5f) * 16.0f;
            float j1 = (((seed >> 13) & 15) - 7.0f) * 1.5f;
            float j2 = (((seed >> 17) & 15) - 7.0f) * 1.5f;
            float p1_y = cy0 + (cy1 - cy0) * 0.35f;
            float p2_y = cy0 + (cy1 - cy0) * 0.70f;

            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, crack_x, cy0);
            rr_renderer_line_to(r, crack_x + j1 + slant_x * 0.35f, p1_y);
            rr_renderer_line_to(r, crack_x + j2 + slant_x * 0.70f, p2_y);
            rr_renderer_line_to(r, crack_x + j1 * 0.5f + slant_x, cy1);
            rr_renderer_stroke(r);

            // Nhánh nứt phụ nhỏ bắn ra ở góc tự nhiên (~35% tỷ lệ)
            if ((seed & 2) != 0)
            {
                float br_dir = ((seed & 4) != 0) ? 1.0f : -1.0f;
                float br_len = 14.0f + ((seed >> 9) & 7) * 2.0f;
                rr_renderer_set_line_width(r, 1.8f);
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, crack_x + j1 + slant_x * 0.35f, p1_y);
                rr_renderer_line_to(r, crack_x + j1 + slant_x * 0.35f + br_dir * br_len, p1_y + br_len * 0.6f);
                rr_renderer_stroke(r);
            }
        }
    }

    // 4. HÓA THẠCH & DẤU TÍCH CỔ SINH KHẮC VÀO THÂN TƯỜNG (Cấp 3 High trở lên)
    // Tỷ lệ ~18% (hiếm gặp, rải rác như báu vật tiền sử ẩn trong đá)
    // Tọa độ (fx, fy) ngẫu nhiên 2D hoàn toàn trong ô, xoay 360 độ tự do
    if (detail_level >= 3)
    {
        uint32_t f_roll = (uint32_t)((seed >> 28) % 100);
        if (f_roll < 18)
        {
            float fx = bx + G * (0.22f + ((float)((seed >> 16) & 255) / 255.0f) * 0.56f);
            float fy = by + G * (0.22f + ((float)((seed >> 24) & 255) / 255.0f) * 0.56f);
            float frot = ((float)((seed >> 8) & 255) / 255.0f) * 6.2831853f;
            float fscale = 0.95f + ((float)((seed >> 4) & 15) / 15.0f) * 0.25f;

            if (left_floor && fx < bx + 55.0f) fx = bx + 55.0f;
            if (right_floor && fx > bx + G - 55.0f) fx = bx + G - 55.0f;
            if (top_floor && fy < by + 55.0f) fy = by + 55.0f;
            if (bottom_floor && fy > by + G - 55.0f) fy = by + G - 55.0f;

            uint32_t f_type = (seed >> 2) % 5;
            switch (f_type)
            {
            case 0: draw_hc_fossil_fern(r, fx, fy, fscale * 1.05f, frot); break; // Lá dương xỉ khắc đá
            case 1: draw_hc_fossil_ammonite(r, fx, fy, 24.0f * fscale); break;    // Xoắn ốc cúc đá
            case 2: draw_hc_fossil_skull(r, fx, fy, fscale, frot); break;        // Sọ khủng long
            case 3: draw_hc_fossil_ribcage(r, fx, fy, fscale, frot); break;      // Khung xương sườn
            case 4: draw_hc_fossil_bone(r, fx, fy, fscale, frot); break;         // Xương tiền sử
            }
        }
    }
}

// -------------------------------------------------------------
// MAIN FUNCTION 1: RENDER PRIMEVAL FOREST WALL MAP
// Vách đá xanh rêu cổ sinh (#48853B) viền sẫm tone-sur-tone (#2B5620)
// -------------------------------------------------------------
void render_primeval_forest_map(struct rr_renderer *r,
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
    float pad = 2.0f; // 2px overlap on internal edges to eliminate seam gaps
    float cam_x = (float)(leftX + rightX) * 0.5f;
    float cam_y = (float)(topY + bottomY) * 0.5f;

    // Khoảng cách tải động theo tầm nhìn người chơi ("đi đến đâu load đến đấy khi fov cao")
    // Ở Ultra/High: Bán kính bao trọn màn hình, đảm bảo đầy đủ cây cối, hoa văn, rễ bạnh, rêu
    int edge_steps = 8;
    float load_dist_full = 5500.0f;
    float load_dist_decor = 4800.0f;
    float load_dist_companion = 3200.0f;

    if (lvl >= 4) // Cấp 4 Ultra: Bán kính 8500px bao phủ trọn vẹn màn hình kể cả khi FOV tăng 233%
    {
        edge_steps = 10;
        load_dist_full = 8500.0f;
        load_dist_decor = 7500.0f;
        load_dist_companion = 4800.0f;
    }
    else if (lvl == 3) // Cấp 3 High
    {
        edge_steps = 8;
        load_dist_full = 6000.0f;
        load_dist_decor = 5200.0f;
        load_dist_companion = 3500.0f;
    }
    else if (lvl == 2) // Cấp 2 Med
    {
        edge_steps = 6;
        load_dist_full = 4200.0f;
        load_dist_decor = 3600.0f;
        load_dist_companion = 2500.0f;
    }
    else // Cấp 1 Low
    {
        edge_steps = 4;
        load_dist_full = 3000.0f;
        load_dist_decor = 0.0f;
        load_dist_companion = 0.0f;
    }

    int32_t nx0 = (int32_t)floorf((float)(leftX / G)) - 1;
    int32_t ny0 = (int32_t)floorf((float)(topY / G)) - 1;
    int32_t nx1 = (int32_t)ceilf((float)(rightX / G)) + 1;
    int32_t ny1 = (int32_t)ceilf((float)(bottomY / G)) + 1;

    if (nx0 < 0) nx0 = 0;
    if (ny0 < 0) ny0 = 0;
    if (nx1 > (int32_t)maze_dim) nx1 = (int32_t)maze_dim;
    if (ny1 > (int32_t)maze_dim) ny1 = (int32_t)maze_dim;

    // =========================================================
    // PASS 1: Base Wall Fills (Đá rêu xanh cổ sinh #48853B)
    // =========================================================
    rr_renderer_set_fill(r, COLOR_PRIMEVAL_WALL_FILL);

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

            if (!left_floor && !right_floor && !top_floor && !bottom_floor)
            {
                // Ô hoàn toàn ở bên trong vách
                rr_renderer_set_fill(r, COLOR_PRIMEVAL_WALL_FILL);
                rr_renderer_fill_rect(r, x0 - pad, y0 - pad, G + 2.0f * pad, G + 2.0f * pad);
                if (lvl >= 2 && !hide_decor && dist <= 3200.0f)
                {
                    draw_primeval_geological_strata_and_motifs(r, nx, ny, G, false, false, false, false, lvl);
                    uint64_t mseed = primeval_cell_hash(nx, ny, 0x33aa77ffULL);
                    if ((mseed % 100) < 24)
                    {
                        float mx = x0 + G * (0.18f + ((float)((mseed >> 8) & 255) / 255.0f) * 0.64f);
                        float my = y0 + G * (0.18f + ((float)((mseed >> 16) & 255) / 255.0f) * 0.64f);
                        float mrx = G * (0.14f + ((float)((mseed >> 3) & 63) / 63.0f) * 0.12f);
                        float mry = G * (0.10f + ((float)((mseed >> 9) & 63) / 63.0f) * 0.10f);
                        float moss_rot = ((float)((mseed >> 24) & 255) / 255.0f) * 6.2831853f;
                        draw_primeval_organic_moss_patch(r, mx, my, mrx, mry, moss_rot, mseed);
                    }
                }
                continue;
            }

            // Ô mép tiếp giáp đường đi: Lượn thớ đá vách tự nhiên
            rr_renderer_set_fill(r, COLOR_PRIMEVAL_WALL_FILL);
            rr_renderer_begin_path(r);

            if (top_floor || left_floor)
                rr_renderer_move_to(r, x0, y0);
            else
                rr_renderer_move_to(r, x0_ext, y0_ext);

            // Cạnh trên: x0 -> x1
            if (top_floor)
            {
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float px = x0 + (float)k * (G / (float)edge_steps);
                    float py = y0 - rr_hc_wall_bump_h(nx, ny, px, G);
                    rr_renderer_line_to(r, px, py);
                }
            }
            else
            {
                rr_renderer_line_to(r, x1_ext, y0_ext);
            }

            // Cạnh phải: y0 -> y1
            if (right_floor)
            {
                if (!top_floor)
                    rr_renderer_line_to(r, x1, y0);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float py = y0 + (float)k * (G / (float)edge_steps);
                    float px = x1 + rr_hc_wall_bump_v(nx + 1, ny, py, G);
                    rr_renderer_line_to(r, px, py);
                }
            }
            else
            {
                rr_renderer_line_to(r, x1_ext, y1_ext);
            }

            // Cạnh dưới: x1 -> x0
            if (bottom_floor)
            {
                if (!right_floor)
                    rr_renderer_line_to(r, x1, y1);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float px = x1 - (float)k * (G / (float)edge_steps);
                    float py = y1 + rr_hc_wall_bump_h(nx, ny + 1, px, G);
                    rr_renderer_line_to(r, px, py);
                }
            }
            else
            {
                rr_renderer_line_to(r, x0_ext, y1_ext);
            }

            // Cạnh trái: y1 -> y0
            if (left_floor)
            {
                if (!bottom_floor)
                    rr_renderer_line_to(r, x0, y1);
                for (int k = 1; k <= edge_steps; ++k)
                {
                    float py = y1 - (float)k * (G / (float)edge_steps);
                    float px = x0 - rr_hc_wall_bump_v(nx, ny, py, G);
                    rr_renderer_line_to(r, px, py);
                }
            }
            else
            {
                rr_renderer_line_to(r, x0_ext, y0_ext);
                if (top_floor)
                    rr_renderer_line_to(r, x0, y0);
            }

            rr_renderer_close_path(r);
            rr_renderer_fill(r);

            // Địa tầng, phiến đá & hoa văn vách đá cổ sinh cho ô viền
            if (lvl >= 2 && !hide_decor && dist <= load_dist_decor)
                draw_primeval_geological_strata_and_motifs(r, nx, ny, G, left_floor, right_floor, top_floor, bottom_floor, lvl);

            // Cấp 2+ : Thảm rêu rừng xanh mướt loang lổ méo mó tự nhiên (Organic Lobed Moss Cluster)
            if (lvl >= 2 && !hide_decor && dist <= load_dist_decor)
            {
                uint64_t mseed = primeval_cell_hash(nx, ny, 0x33aa77ffULL);
                if ((mseed % 100) < 24)
                {
                    float mx = x0 + G * (0.18f + ((float)((mseed >> 8) & 255) / 255.0f) * 0.64f);
                    float my = y0 + G * (0.18f + ((float)((mseed >> 16) & 255) / 255.0f) * 0.64f);
                    float mrx = G * (0.14f + ((float)((mseed >> 3) & 63) / 63.0f) * 0.12f);
                    float mry = G * (0.10f + ((float)((mseed >> 9) & 63) / 63.0f) * 0.10f);
                    float moss_rot = ((float)((mseed >> 24) & 255) / 255.0f) * 6.2831853f;

                    draw_primeval_organic_moss_patch(r, mx, my, mrx, mry, moss_rot, mseed);
                }
            }
        }
    }

    // =========================================================
    // PASS 2: Drop Shadow (Bóng đổ xám rêu nhẹ nhàng tự nhiên)
    // Tải động theo bán kính người chơi load_dist_decor
    // =========================================================
    if (lvl > 1)
    {
        rr_renderer_set_stroke(r, COLOR_PRIMEVAL_SHADOW);
        rr_renderer_set_line_width(r, 16.0f);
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
                        float py = y0 - rr_hc_wall_bump_h(nx, ny, px, G);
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
                        float px = x1 + rr_hc_wall_bump_v(nx + 1, ny, py, G);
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
                        float py = y1 + rr_hc_wall_bump_h(nx, ny + 1, px, G);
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
                        float px = x0 - rr_hc_wall_bump_v(nx, ny, py, G);
                        rr_renderer_line_to(r, px, py);
                    }
                    rr_renderer_stroke(r);
                }
            }
        }
    }

    // =========================================================
    // PASS 3: Tone-sur-tone Contour Stroke (Viền #343D33 chuẩn 4.8px)
    // TUYỆT ĐỐI KHÔNG DÙNG VIỀN ĐEN TUYỀN #000000!
    // =========================================================
    rr_renderer_set_stroke(r, COLOR_PRIMEVAL_WALL_STROKE);
    rr_renderer_set_line_width(r, 4.8f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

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
                    float py = y0 - rr_hc_wall_bump_h(nx, ny, px, G);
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
                    float px = x1 + rr_hc_wall_bump_v(nx + 1, ny, py, G);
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
                    float py = y1 + rr_hc_wall_bump_h(nx, ny + 1, px, G);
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
                    float px = x0 - rr_hc_wall_bump_v(nx, ny, py, G);
                    rr_renderer_line_to(r, px, py);
                }
                rr_renderer_stroke(r);
            }
        }
    }

    // Cấp 1 Low hoặc Hide Decor: Dừng tại đây để tối đa FPS cho máy yếu
    if (lvl <= 1 || hide_decor)
        return;

    // =========================================================
    // PASS 4: Rễ Bạnh Vè & Vết Cào Móng Vuốt Khủng Long (Cấp 2+)
    // =========================================================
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

            if (!left_floor && !right_floor && !top_floor && !bottom_floor)
                continue;

            uint64_t seed = primeval_cell_hash(nx, ny, 0x9e37b123ULL);

            // A. Rễ bạnh vè xám rêu cổ thụ xòe từ chân vách đá ra đường đi
            // Tỷ lệ ~38%, vị trí ngẫu nhiên tự do theo chiều dài mép tường, kích thước biến thiên
            if (bottom_floor && ((seed % 100) < 38))
            {
                float rx = x0 + G * (0.15f + ((float)((seed >> 8) & 255) / 255.0f) * 0.70f);
                float rlen = 26.0f + (float)((seed >> 16) & 15) * 1.2f;
                float rwid = 18.0f + (float)((seed >> 20) & 15) * 0.8f;
                draw_primeval_buttress_root(r, rx, y1, (float)M_PI, rlen, rwid);
            }
            if (top_floor && (((seed >> 4) % 100) < 38))
            {
                float rx = x0 + G * (0.15f + ((float)((seed >> 12) & 255) / 255.0f) * 0.70f);
                float rlen = 26.0f + (float)((seed >> 18) & 15) * 1.2f;
                float rwid = 18.0f + (float)((seed >> 22) & 15) * 0.8f;
                draw_primeval_buttress_root(r, rx, y0, 0.0f, rlen, rwid);
            }
            if (left_floor && (((seed >> 8) % 100) < 38))
            {
                float ry = y0 + G * (0.15f + ((float)((seed >> 14) & 255) / 255.0f) * 0.70f);
                float rlen = 26.0f + (float)((seed >> 20) & 15) * 1.2f;
                float rwid = 18.0f + (float)((seed >> 24) & 15) * 0.8f;
                draw_primeval_buttress_root(r, x0, ry, -(float)M_PI * 0.5f, rlen, rwid);
            }
            if (right_floor && (((seed >> 12) % 100) < 38))
            {
                float ry = y0 + G * (0.15f + ((float)((seed >> 16) & 255) / 255.0f) * 0.70f);
                float rlen = 26.0f + (float)((seed >> 22) & 15) * 1.2f;
                float rwid = 18.0f + (float)((seed >> 26) & 15) * 0.8f;
                draw_primeval_buttress_root(r, x1, ry, (float)M_PI * 0.5f, rlen, rwid);
            }

            // B. Vết cào móng vuốt khủng long Theropod hằn trên vách đá xám (~22% tỷ lệ)
            if (((seed >> 2) % 100) < 22)
            {
                float cx = x0 + G * (0.20f + ((float)((seed >> 15) & 255) / 255.0f) * 0.60f);
                float cy = y0 + G * (0.20f + ((float)((seed >> 23) & 255) / 255.0f) * 0.60f);
                float ang = ((float)((seed >> 28) & 63) / 63.0f) * 1.2f - 0.6f;
                draw_primeval_claw_marks(r, cx, cy, ang, 1.15f);
            }
        }
    }

    // =========================================================
    // PASS 5: Dây Leo Vách Đá Tiền Sử Của Hell Creek (Cấp 2+)
    // Dây leo chính ôm lượn mép đá, có gai nhọn, lá có gân và nhánh rủ
    // =========================================================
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

            uint64_t vseed = primeval_cell_hash(nx, ny, 0x11bb44ffULL);

            if (top_floor && ((vseed & 3) != 0))
                draw_hc_wall_vines_horizontal(r, x0, x1, y0, nx, ny, true, G);
            if (bottom_floor && (((vseed >> 2) & 3) != 0))
                draw_hc_wall_vines_horizontal(r, x0, x1, y1, nx, ny, false, G);
            if (left_floor && (((vseed >> 4) & 3) != 0))
                draw_hc_wall_vines_vertical(r, x0, y0, y1, nx, ny, true, G);
            if (right_floor && (((vseed >> 6) & 3) != 0))
                draw_hc_wall_vines_vertical(r, x1, y0, y1, nx, ny, false, G);

            // Bụi dây leo gai tiền sử bò trên mặt vách đá bên trong (Cấp 3+)
            if (lvl >= 3 && dist <= load_dist_companion)
                draw_hc_plateau_creeping_vines(r, x0, y0, G, nx, ny);
        }
    }

    // =========================================================
    // PASS 6: 6 Loài Cây Tiền Sử Đỉnh Vách Rậm Rạp (Cấp 3+ & Ultra)
    // Tán lá xanh phủ kín trên đỉnh vách đá xám đất, bo góc 20
    // =========================================================
    if (lvl >= 3)
    {
        uint32_t tree_threshold = (lvl >= 4) ? 68 : 46; // Cấp 4 Ultra tăng lên 68% ô có cây
        uint32_t comp_threshold = (lvl >= 4) ? 52 : 32;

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

                uint64_t tseed = primeval_cell_hash(nx, ny, 0x88cc33aaULL);
                if ((tseed % 100) >= tree_threshold)
                    continue;

                float x0 = nx * G;
                float y0 = ny * G;

                float rx = (float)((tseed >> 16) & 255) / 255.0f;
                float ry = (float)((tseed >> 24) & 255) / 255.0f;
                float tx = x0 + (0.12f + rx * 0.76f) * G;
                float ty = y0 + (0.12f + ry * 0.76f) * G;
                float trot = (float)((tseed >> 8) & 0xff) * 0.0245f;
                float tscale = 1.6f + ((float)((tseed >> 12) & 255) / 255.0f) * 0.6f;

                uint32_t plant_type = (uint32_t)((tseed >> 4) % 6);
                draw_primeval_clifftop_plant(r, plant_type, tx, ty, tscale * 34.0f, trot);

                // Cây/bụi mọc kèm (Companion flora) - chỉ vẽ khi ở bán kính load_dist_companion
                if (dist <= load_dist_companion && (((tseed >> 6) % 100) < comp_threshold))
                {
                    float cx2 = x0 + (0.88f - rx * 0.72f) * G;
                    float cy2 = y0 + (0.88f - ry * 0.72f) * G;
                    float rot2 = trot + 1.8f;
                    float sc2 = tscale * 0.85f;
                    uint32_t companion_type = (plant_type + 2) % 6;
                    draw_primeval_clifftop_plant(r, companion_type, cx2, cy2, sc2 * 34.0f, rot2);
                }
            }
        }
    }
}

// -------------------------------------------------------------
// MAIN FUNCTION 2: RENDER PRIMEVAL FOREST BACKGROUND
// Nền mùn rừng nguyên sinh xám đất & xanh rêu (#4A5844) kết hợp decor Hell Creek
// -------------------------------------------------------------
void render_primeval_forest_background(struct rr_renderer *r,
                                       double leftX, double topY,
                                       double rightX, double bottomY,
                                       uint8_t detail_level,
                                       uint8_t hide_decor,
                                       uint8_t hide_background)
{
    float w = (float)(rightX - leftX);
    float h = (float)(bottomY - topY);
    if (w <= 0.0f || h <= 0.0f) return;

    // 1. Base Loam Fill: Nền mùn rừng tiền sử xám đất pha rêu xanh
    rr_renderer_set_fill(r, COLOR_PRIMEVAL_BG_BASE);
    rr_renderer_fill_rect(r, (float)leftX - 4.0f, (float)topY - 4.0f, w + 8.0f, h + 8.0f);

    // Nếu người dùng bật Hide Background: Chỉ giữ nền phẳng tối giản
    if (hide_background)
        return;

    // 2. Dải trầm tích mùn rêu xanh sẫm (#4C6A40) & phù sa xám mùn (#749464)
    const float SEDIMENT_PERIOD = 880.0f;
    const float SEDIMENT_THICKNESS = 320.0f;
    const float SLANT = 0.24f;

    // Tự động thích ứng bước tính toán theo FOV (zoom xa -> tăng bước để tối ưu FPS tuyệt đối)
    float X_STEP = (w > 6000.0f) ? 360.0f : ((w > 3000.0f) ? 240.0f : 120.0f);
    if (detail_level <= 1)
        X_STEP *= 1.5f;

    int32_t k_start = (int32_t)floor((topY - SLANT * rightX - 250.0) / SEDIMENT_PERIOD) - 1;
    int32_t k_end   = (int32_t)ceil((bottomY - SLANT * leftX + 250.0) / SEDIMENT_PERIOD) + 1;

    float x_start = floorf(((float)leftX - 120.0f) / X_STEP) * X_STEP;
    float x_end   = ceilf(((float)rightX + 120.0f) / X_STEP) * X_STEP;
    int count = (int)ceilf((x_end - x_start) / X_STEP) + 1;
    if (count > 128) count = 128;

    for (int32_t k = k_start; k <= k_end; ++k)
    {
        float base_y = (float)k * SEDIMENT_PERIOD;

        // Xen kẽ dải rêu sẫm và dải đất mùn phù sa
        rr_renderer_set_fill(r, (k % 2 == 0) ? COLOR_PRIMEVAL_BG_MOSS : COLOR_PRIMEVAL_BG_SILT);
        rr_renderer_begin_path(r);

        for (int i = 0; i < count; ++i)
        {
            float x = x_start + (float)i * X_STEP;
            float crest = base_y + SLANT * x +
                          95.0f * sinf(x * 0.0014f + (float)k * 2.1f) +
                          35.0f * cosf(x * 0.0031f + (float)k * 0.9f);
            if (i == 0) rr_renderer_move_to(r, x, crest);
            else rr_renderer_line_to(r, x, crest);
        }

        for (int i = count - 1; i >= 0; --i)
        {
            float x = x_start + (float)i * X_STEP;
            float crest = base_y + SLANT * x +
                          95.0f * sinf(x * 0.0014f + (float)k * 2.1f) +
                          35.0f * cosf(x * 0.0031f + (float)k * 0.9f);
            rr_renderer_line_to(r, x, crest + SEDIMENT_THICKNESS);
        }

        rr_renderer_close_path(r);
        rr_renderer_fill(r);
    }

    // Cấp 1 Low hoặc Hide Decor: Ẩn toàn bộ scatter trên background
    if (detail_level <= 1 || hide_decor)
        return;

    // 3. Decor nền tiền sử lấy từ Hell Creek (Đá, Dấu chân, Hóa thạch, Dây leo, Dương xỉ)
    const float CELL = 460.0f;
    int32_t cx0 = (int32_t)floor((leftX - 80.0) / CELL);
    int32_t cy0 = (int32_t)floor((topY - 80.0) / CELL);
    int32_t cx1 = (int32_t)ceil((rightX + 80.0) / CELL);
    int32_t cy1 = (int32_t)ceil((bottomY + 80.0) / CELL);

    float cam_x = (float)(leftX + rightX) * 0.5f;
    float cam_y = (float)(topY + bottomY) * 0.5f;
    float load_dist_bg = (detail_level >= 4) ? 7500.0f : ((detail_level == 3) ? 5000.0f : 3500.0f);

    for (int32_t cy = cy0; cy <= cy1; ++cy)
    {
        for (int32_t cx = cx0; cx <= cx1; ++cx)
        {
            uint64_t h = rr_get_hash(((uint64_t)(uint32_t)cx << 32) ^
                                     ((uint32_t)cy * 0x85ebca6bU) ^ 0x9e3779b97f4a7c15ULL);
            float bx = (cx + (float)(h & 0xff) / 255.0f * 0.7f + 0.15f) * CELL;
            float by = (cy + (float)((h >> 8) & 0xff) / 255.0f * 0.7f + 0.15f) * CELL;

            uint32_t type = h % 6;

            float dist = rr_fast_dist(bx, by, cam_x, cam_y);
            if (dist > load_dist_bg && type != 4 && type != 1)
                continue;

            // Cấp 2 (Med): Chỉ có đá tảng xám (1)
            if (detail_level == 2 && type != 1)
                continue;
            // Cấp 3 (High): Thêm dấu chân khủng long (0) và hóa thạch xương (5)
            if (detail_level == 3 && (type == 2 || type == 3 || type == 4))
                continue;
            // Cấp 4 (Ultra): Hiển thị tất cả

            switch (type)
            {
            case 0:
            {
                // Dấu chân khủng long trên đất rừng ẩm (Hell Creek footprint)
                float fp_ang = (float)((h >> 16) & 0xff) * 0.0245f;
                float fp_sc = 1.0f + (float)((h >> 24) & 7) * 0.06f;
                draw_hc_dinosaur_footprint_fast(r, bx, by, fp_ang, fp_sc);

                if ((h & 3) == 0)
                {
                    float stride_dist = 110.0f * fp_sc;
                    float bx2 = bx + cosf(fp_ang - (float)M_PI * 0.5f) * stride_dist + cosf(fp_ang) * 22.0f;
                    float by2 = by + sinf(fp_ang - (float)M_PI * 0.5f) * stride_dist + sinf(fp_ang) * 22.0f;
                    draw_hc_dinosaur_footprint_fast(r, bx2, by2, fp_ang + 0.05f, fp_sc * 0.96f);
                }
                break;
            }
            case 1:
            {
                // Tảng đá cuội xám đất (Hell Creek boulder)
                float rw = 16.0f + (float)((h >> 16) & 0x17);
                float rh = 11.0f + (float)((h >> 21) & 0xf);
                float ra = (float)((h >> 26) & 0xff) * 0.0245f;
                uint32_t col = (h & 1) ? COLOR_HC_ROCK_BASE : COLOR_HC_ROCK_LIGHT;
                draw_hc_boulder_fast(r, bx, by, rw, rh, ra, col);

                float px2 = bx + 22.0f;
                float py2 = by + 14.0f;
                draw_hc_boulder_fast(r, px2, py2, rw * 0.55f, rh * 0.55f, ra + 0.8f, COLOR_HC_ROCK_MUDDY);
                break;
            }
            case 2:
            {
                // Dây leo bò trên mặt đất rừng (Hell Creek ground vine)
                float vx1 = bx + 95.0f + (float)((h >> 16) & 31) * 3.0f;
                float vy1 = by + 45.0f + (float)((h >> 21) & 31) * 3.0f;
                draw_hc_ground_vine_fast(r, bx, by, vx1, vy1, h);
                break;
            }
            case 3:
            {
                // Bụi dương xỉ cổ đại mặt đất (Hell Creek ground fern)
                float fr_ang = (float)((h >> 16) & 0xff) * 0.0245f;
                float fr_sz = 26.0f + (float)((h >> 24) & 7) * 2.0f;
                draw_hc_ground_fern_fast(r, bx, by, fr_ang, fr_sz);
                break;
            }
            case 4:
            {
                // Vũng nước rừng nguyên sinh ngọc bích (random vị trí tự do trong khung ô & xoay góc 360 độ)
                float pool_x = (cx + 0.15f + (float)((h >> 12) & 255) / 255.0f * 0.70f) * CELL;
                float pool_y = (cy + 0.15f + (float)((h >> 20) & 255) / 255.0f * 0.70f) * CELL;
                float pool_rot = (float)((h >> 24) & 255) / 255.0f * 2.0f * (float)M_PI;
                float prx = 35.0f + (float)((h >> 16) & 31) * 2.2f;
                float pry = 22.0f + (float)((h >> 7) & 31) * 1.6f;
                draw_primeval_forest_pool(r, pool_x, pool_y, prx, pry, pool_rot, h);
                break;
            }
            case 5:
            {
                // Xương hóa thạch rải rác trong mùn đất (Hell Creek fossil)
                float fs_ang = (float)((h >> 16) & 0xff) * 0.0245f;
                float fs_sc = 1.0f + (float)((h >> 24) & 7) * 0.08f;
                uint32_t fs_type = (h >> 28) % 3;
                draw_hc_ground_fossil_fast(r, bx, by, fs_ang, fs_sc, fs_type);
                break;
            }
            }
        }
    }
}
