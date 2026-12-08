#include <Client/Renderer/RenderHellCreekWall.h>
#include <Client/Renderer/Renderer.h>
#include <Shared/Crypto.h>
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// -------------------------------------------------------------
// PREHISTORIC HELL CREEK COLOR PALETTE (Cretaceous Formation)
// Màu nâu sáng ấm áp tiền sử thay vì đen quá, dây leo xanh tươi nổi bật
// -------------------------------------------------------------

// 1. Bedrock & Cliff Wall Base (Vách đá vách núi thời tiền sử màu nâu sáng ấm)
#define COLOR_HC_WALL_FILL         0xff7a4a2c // Rich warm Cretaceous canyon rock #7a4a2c (nâu sáng ấm)
#define COLOR_HC_WALL_DARK         0xff542e18 // Deep rock fissure crevice #542e18
#define COLOR_HC_WALL_STRATA_IRON  0xffa85230 // Ferruginous ironstone red strata band #a85230
#define COLOR_HC_WALL_STRATA_ASH   0xffc8a880 // Volcanic bentonite ash layer #c8a880
#define COLOR_HC_WALL_STRATA_COAL  0xff442616 // Carbonized prehistoric coal seam #442616
#define COLOR_HC_WALL_STRATA_SILT  0xff8a5d3e // Ancient siltstone band #8a5d3e
#define COLOR_HC_WALL_STRATA_SAND  0xffd4a66a // Warm Cretaceous golden sandstone #d4a66a

// 2. Prehistoric Flora: Vines & Ferns ("có dây leo trên tường & nền")
#define COLOR_HC_VINE_STEM         0xff2c6212 // Dây leo chính viền xanh đậm #2C6212
#define COLOR_HC_VINE_TENDRIL      0xff397b19 // Lõi dây tươi sáng #397B19
#define COLOR_HC_LEAF_DARK         0xff306815 // Lá tầng dưới tối #306815
#define COLOR_HC_LEAF_MID          0xff397b19 // Lá chuẩn #397B19
#define COLOR_HC_LEAF_BRIGHT       0xff43901e // Lá tầng trên sáng #43901E

#define COLOR_HC_THORN_FILL         0xff2d1806 // Gai nhọn sẫm #2D1806
#define COLOR_HC_THORN_BORDER       0xff150a02

// 3. Ancient Rocks & Boulders ("có đá")
#define COLOR_HC_ROCK_BASE         0xff8e8072 // Weathered river slate / basalt #8e8072
#define COLOR_HC_ROCK_LIGHT        0xffa69686 // Sunlit rock facet #a69686
#define COLOR_HC_ROCK_HIGHLIGHT    0xffc0b2a2 // Ridge highlight #c0b2a2
#define COLOR_HC_ROCK_SHADOW       0x25000000 // Soft ground shadow
#define COLOR_HC_ROCK_MUDDY        0xff7e5a40 // Muddy river boulder #7e5a40

// 4. Prehistoric Fossil Details ("có chi tiết hóa thạch cho tường")
#define COLOR_HC_FOSSIL_BONE       0xffefe3ca // Petrified fossil bone ivory #efe3ca
#define COLOR_HC_FOSSIL_BONE_SHAD  0xffb29f7e // Shaded bone cavity #b29f7e
#define COLOR_HC_FOSSIL_DEEP       0xff4e301d // Rock pocket embedding fossil #4e301d
#define COLOR_HC_FOSSIL_AMBER      0xffdca64e // Mineralized golden amber #dca64e
#define COLOR_HC_FOSSIL_FERN       0xff33482a // Carbonized fossil fern silhouette #33482a

// 5. Prehistoric Ground / Background (Màu nâu sáng ấm áp - không còn bị đen!)
#define COLOR_HC_GROUND_BASE       0xff8c5836 // Warm Cretaceous alluvial soil base #8c5836 (nâu sáng)
#define COLOR_HC_GROUND_MUD        0xff764627 // Silt hollows #764627
#define COLOR_HC_GROUND_EARTH      0xff9e6a42 // Raised dry soil crust #9e6a42
#define COLOR_HC_GROUND_CLAY       0xffab764b // Sunlit clay patch #ab764b

// Dim / translucent black for "Disable Custom Wall"
#define COLOR_DIM_FILL             0x80000000
#define COLOR_DIM_STROKE           0xa0000000

#define EDGE_STEPS 16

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
// ROCK BUMP PROFILES FOR NATURAL PREHISTORIC CLIFF WALL EDGES
// -------------------------------------------------------------
static inline float evaluate_hc_rock_profile(float t, uint32_t seed)
{
    if (t <= 0.0f || t >= 1.0f)
        return 0.0f;

    float env = sinf((float)M_PI * t);
    uint32_t variant = (seed ^ (seed >> 16)) & 3;
    float v;

    switch (variant)
    {
    case 0:
        // Stepped prehistoric cliff formation with angular rock shelves
        v = 24.0f + 14.0f * sinf(2.0f * (float)M_PI * t - 0.3f) +
            8.0f * sinf(4.0f * (float)M_PI * t + 0.6f) +
            5.0f * sinf(8.0f * (float)M_PI * t);
        break;
    case 1:
        // Broad basalt protrusion
        v = 22.0f + 16.0f * sinf((float)M_PI * t) +
            7.0f * sinf(3.0f * (float)M_PI * t) +
            4.0f * cosf(5.0f * (float)M_PI * t);
        break;
    case 2:
        // Rugged serrated slate crags
        v = 25.0f + 12.0f * sinf(3.0f * (float)M_PI * t) +
            9.0f * cosf(5.0f * (float)M_PI * t) +
            4.0f * sinf(7.0f * (float)M_PI * t);
        break;
    default:
        // Ancient eroded canyon bluff
        v = 21.0f + 11.0f * sinf(2.0f * (float)M_PI * t + 0.4f) +
            10.0f * cosf(4.0f * (float)M_PI * t - 0.5f) +
            3.0f * sinf(6.0f * (float)M_PI * t);
        break;
    }

    if (v < 0.0f) v = 0.0f;
    return env * v;
}

static inline float rr_hc_wall_bump_v(int32_t edge_x, int32_t cell_y, float world_y, float grid_size)
{
    float u = world_y - (float)cell_y * grid_size;
    float t = u / grid_size;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    uint32_t seed = (uint32_t)(edge_x * 73856093 ^ cell_y * 19349663);
    return evaluate_hc_rock_profile(t, seed);
}

static inline float rr_hc_wall_bump_h(int32_t cell_x, int32_t edge_y, float world_x, float grid_size)
{
    float u = world_x - (float)cell_x * grid_size;
    float t = u / grid_size;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    uint32_t seed = (uint32_t)(cell_x * 83492791 ^ edge_y * 29496729);
    return evaluate_hc_rock_profile(t, seed);
}

// -------------------------------------------------------------
// FAST PRIMITIVES (ZERO CONTEXT STATE OVERHEAD FOR 60FPS)
// -------------------------------------------------------------

// Fast 3-leaf fan cluster with sharp pointed tips, dark green border & veins (KHÔNG hình tròn!)
void draw_hc_fast_leaf_cluster(struct rr_renderer *r, float x, float y, float ang, float sz)
{
    float c = cosf(ang), s = sinf(ang);

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Left leaf
    float cL = cosf(ang - 0.55f), sL = sinf(ang - 0.55f);
    rr_renderer_set_fill(r, COLOR_HC_LEAF_FILL_UPPER);
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER_UPPER);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, x, y);
    rr_renderer_line_to(r, x + cL * (sz * 0.95f), y + sL * (sz * 0.95f));
    rr_renderer_line_to(r, x + c * (sz * 0.4f), y + s * (sz * 0.4f));
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Right leaf
    float cR = cosf(ang + 0.55f), sR = sinf(ang + 0.55f);
    rr_renderer_set_fill(r, COLOR_HC_LEAF_FILL_LOWER);
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER_LOWER);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, x, y);
    rr_renderer_line_to(r, x + cR * (sz * 0.95f), y + sR * (sz * 0.95f));
    rr_renderer_line_to(r, x + c * (sz * 0.4f), y + s * (sz * 0.4f));
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Center prominent leaf
    rr_renderer_set_fill(r, COLOR_HC_LEAF_FILL);
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 4.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, x, y);
    rr_renderer_line_to(r, x + c * (sz * 0.6f) - s * (sz * 0.35f), y + s * (sz * 0.6f) + c * (sz * 0.35f));
    rr_renderer_line_to(r, x + c * (sz * 1.3f), y + s * (sz * 1.3f));
    rr_renderer_line_to(r, x + c * (sz * 0.6f) + s * (sz * 0.35f), y + s * (sz * 0.6f) - c * (sz * 0.35f));
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Midrib vein on center leaf
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 2.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, x, y);
    rr_renderer_line_to(r, x + c * (sz * 1.0f), y + s * (sz * 1.0f));
    rr_renderer_stroke(r);
}

// Fast chiseled prehistoric river boulder (Zero context_state overhead)
void draw_hc_boulder_fast(struct rr_renderer *r, float cx, float cy, float rx, float ry, float angle, uint32_t col)
{
    float c = cosf(angle), s = sinf(angle);

    // Soft shadow
    rr_renderer_set_fill(r, COLOR_HC_ROCK_SHADOW);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, cx + 3.0f, cy + 3.5f, rx + 1.5f, ry + 1.5f);
    rr_renderer_fill(r);

    // Chiseled rock polygon (5 vertices)
    float v0x = -0.5f * rx, v0y = -0.1f * ry;
    float v1x =  0.1f * rx, v1y = -0.55f * ry;
    float v2x =  0.55f * rx, v2y = -0.2f * ry;
    float v3x =  0.4f * rx, v3y =  0.55f * ry;
    float v4x = -0.35f * rx, v4y =  0.45f * ry;

    rr_renderer_set_fill(r, col);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, cx + v0x * c - v0y * s, cy + v0x * s + v0y * c);
    rr_renderer_line_to(r, cx + v1x * c - v1y * s, cy + v1x * s + v1y * c);
    rr_renderer_line_to(r, cx + v2x * c - v2y * s, cy + v2x * s + v2y * c);
    rr_renderer_line_to(r, cx + v3x * c - v3y * s, cy + v3x * s + v3y * c);
    rr_renderer_line_to(r, cx + v4x * c - v4y * s, cy + v4x * s + v4y * c);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // Highlight ridge
    rr_renderer_set_stroke(r, COLOR_HC_ROCK_HIGHLIGHT);
    rr_renderer_set_line_width(r, 1.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, cx + v0x * c - v0y * s, cy + v0x * s + v0y * c);
    rr_renderer_line_to(r, cx + v1x * c - v1y * s, cy + v1x * s + v1y * c);
    rr_renderer_stroke(r);
}

// Fast dinosaur footprint in mud (Direct world arithmetic, Zero context_state overhead)
void draw_hc_dinosaur_footprint_fast(struct rr_renderer *r, float fx, float fy, float ang, float sc)
{
    float c = cosf(ang), s = sinf(ang);

    // 1. Mud pressure rim (gờ bùn bị đùn lên)
    rr_renderer_set_fill(r, 0x489e6a42);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, fx + s * (15.0f * sc), fy - c * (15.0f * sc), 22.0f * sc, 17.0f * sc);
    rr_renderer_fill(r);

    // 2. Sunken compacted mud (vết lún sâu màu nâu sẫm rõ nét)
    rr_renderer_set_fill(r, 0xff542f18);

    // Heel pad
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, fx + s * (14.0f * sc), fy - c * (14.0f * sc), 16.0f * sc, 12.0f * sc);
    rr_renderer_fill(r);

    // Coordinate transformation helper
    #define HC_FP_PT(lx, ly, ox, oy) \
        float ox = fx + (c * (lx) - s * (ly)) * sc; \
        float oy = fy + (s * (lx) + c * (ly)) * sc;

    // Middle toe (ngón giữa to dài nhọn vuốt)
    HC_FP_PT(-6.0f, 8.0f, m0x, m0y)
    HC_FP_PT(-7.0f, -12.0f, mc1x, mc1y)
    HC_FP_PT(0.0f, -34.0f, mtipx, mtipy)
    HC_FP_PT(7.0f, -12.0f, mc2x, mc2y)
    HC_FP_PT(6.0f, 8.0f, m1x, m1y)

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, m0x, m0y);
    rr_renderer_quadratic_curve_to(r, mc1x, mc1y, mtipx, mtipy);
    rr_renderer_quadratic_curve_to(r, mc2x, mc2y, m1x, m1y);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // Left toe
    HC_FP_PT(-10.0f, 11.0f, l0x, l0y)
    HC_FP_PT(-21.0f, -5.0f, lc1x, lc1y)
    HC_FP_PT(-22.0f, -21.0f, ltipx, ltipy)
    HC_FP_PT(-13.0f, 1.0f, lc2x, lc2y)
    HC_FP_PT(-3.0f, 7.0f, l1x, l1y)

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, l0x, l0y);
    rr_renderer_quadratic_curve_to(r, lc1x, lc1y, ltipx, ltipy);
    rr_renderer_quadratic_curve_to(r, lc2x, lc2y, l1x, l1y);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // Right toe
    HC_FP_PT(10.0f, 11.0f, r0x, r0y)
    HC_FP_PT(21.0f, -5.0f, rc1x, rc1y)
    HC_FP_PT(22.0f, -21.0f, rtipx, rtipy)
    HC_FP_PT(13.0f, 1.0f, rc2x, rc2y)
    HC_FP_PT(3.0f, 7.0f, r1x, r1y)

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, r0x, r0y);
    rr_renderer_quadratic_curve_to(r, rc1x, rc1y, rtipx, rtipy);
    rr_renderer_quadratic_curve_to(r, rc2x, rc2y, r1x, r1y);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // 3. Deepest claw impression pits
    rr_renderer_set_fill(r, 0xff381c0c);
    HC_FP_PT(0.0f, -30.0f, cp0x, cp0y)
    HC_FP_PT(-19.0f, -18.0f, cp1x, cp1y)
    HC_FP_PT(19.0f, -18.0f, cp2x, cp2y)
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cp0x, cp0y, 2.5f * sc);
    rr_renderer_fill(r);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cp1x, cp1y, 2.3f * sc);
    rr_renderer_fill(r);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cp2x, cp2y, 2.3f * sc);
    rr_renderer_fill(r);

    #undef HC_FP_PT
}

// Fast creeping ground vine
void draw_hc_ground_vine_fast(struct rr_renderer *r, float vx0, float vy0, float vx1, float vy1, uint64_t seed)
{
    float ctrl_x = (vx0 + vx1) * 0.5f + (((seed >> 4) & 15) - 7.5f) * 6.0f;
    float ctrl_y = (vy0 + vy1) * 0.5f + (((seed >> 8) & 15) - 7.5f) * 6.0f;

    // Stem
    rr_renderer_set_stroke(r, COLOR_HC_VINE_STEM);
    rr_renderer_set_line_width(r, 3.5f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, vx0, vy0);
    rr_renderer_quadratic_curve_to(r, ctrl_x, ctrl_y, vx1, vy1);
    rr_renderer_stroke(r);

    // Inner lighter tendril
    rr_renderer_set_stroke(r, COLOR_HC_VINE_TENDRIL);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, vx0, vy0);
    rr_renderer_quadratic_curve_to(r, ctrl_x, ctrl_y, vx1, vy1);
    rr_renderer_stroke(r);

    // Leaf nodes
    for (int n = 1; n <= 2; ++n)
    {
        float t = (float)n / 3.0f;
        float one_t = 1.0f - t;
        float lx = one_t * one_t * vx0 + 2.0f * one_t * t * ctrl_x + t * t * vx1;
        float ly = one_t * one_t * vy0 + 2.0f * one_t * t * ctrl_y + t * t * vy1;
        float lang = atan2f(vy1 - vy0, vx1 - vx0) + (n % 2 == 0 ? 0.7f : -0.7f);
        draw_hc_fast_leaf_cluster(r, lx, ly, lang, 15.0f);
    }
}

// Fast prehistoric ground fern / cycad bush (bụi dương xỉ cổ đại)
void draw_hc_ground_fern_fast(struct rr_renderer *r, float cx, float cy, float base_ang, float sz)
{
    for (int f = 0; f < 5; ++f)
    {
        float ang = base_ang + (float)f * 1.2566f; // 2 * PI / 5
        float c = cosf(ang), s = sinf(ang);

        rr_renderer_set_stroke(r, COLOR_HC_LEAF_DARK);
        rr_renderer_set_line_width(r, 2.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_line_to(r, cx + c * sz, cy + s * sz);
        rr_renderer_stroke(r);

        draw_hc_fast_leaf_cluster(r, cx + c * (sz * 0.55f), cy + s * (sz * 0.55f), ang, sz * 0.40f);
        draw_hc_fast_leaf_cluster(r, cx + c * sz, cy + s * sz, ang, sz * 0.32f);
    }
}

// Fast prehistoric mud crack patch (khe nứt bùn nung trầm tích)
void draw_hc_mud_patch_fast(struct rr_renderer *r, float cx, float cy, float rx, float ry, uint64_t seed)
{
    rr_renderer_set_fill(r, COLOR_HC_GROUND_CLAY);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, cx, cy, rx, ry);
    rr_renderer_fill(r);

    rr_renderer_set_stroke(r, COLOR_HC_GROUND_MUD);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, cx - rx * 0.6f, cy - ry * 0.3f);
    rr_renderer_line_to(r, cx, cy);
    rr_renderer_line_to(r, cx + rx * 0.7f, cy + ry * 0.2f);
    rr_renderer_move_to(r, cx, cy);
    rr_renderer_line_to(r, cx + rx * 0.1f, cy - ry * 0.65f);
    rr_renderer_stroke(r);
}

// Fast prehistoric fossil bones scattered on muddy background ("hóa thạch rải rác trên nền đất")
void draw_hc_ground_fossil_fast(struct rr_renderer *r, float cx, float cy, float ang, float sc, uint32_t type)
{
    float c = cosf(ang), s = sinf(ang);

    #define HC_GF_ROT(lx, ly, ox, oy) \
        float ox = cx + (c * (lx) - s * (ly)) * sc; \
        float oy = cy + (s * (lx) + c * (ly)) * sc;

    if (type == 0)
    {
        // 1. Excavated fossil femur / long bone in sediment
        rr_renderer_set_fill(r, 0x484e301d);
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, cx, cy, 26.0f * sc, 12.0f * sc);
        rr_renderer_fill(r);

        // Bone shaft
        rr_renderer_set_fill(r, COLOR_HC_FOSSIL_BONE);
        HC_GF_ROT(-14.0f, -2.5f, p0x, p0y)
        HC_GF_ROT(14.0f, -2.5f, p1x, p1y)
        HC_GF_ROT(14.0f, 2.5f, p2x, p2y)
        HC_GF_ROT(-14.0f, 2.5f, p3x, p3y)

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, p0x, p0y);
        rr_renderer_line_to(r, p1x, p1y);
        rr_renderer_line_to(r, p2x, p2y);
        rr_renderer_line_to(r, p3x, p3y);
        rr_renderer_close_path(r);
        rr_renderer_fill(r);

        // Left condyles
        HC_GF_ROT(-14.0f, -3.0f, c0x, c0y)
        HC_GF_ROT(-14.0f, 3.0f, c1x, c1y)
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, c0x, c0y, 4.0f * sc);
        rr_renderer_fill(r);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, c1x, c1y, 4.0f * sc);
        rr_renderer_fill(r);

        // Right condyles
        HC_GF_ROT(14.0f, -3.0f, c2x, c2y)
        HC_GF_ROT(14.0f, 3.0f, c3x, c3y)
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, c2x, c2y, 4.0f * sc);
        rr_renderer_fill(r);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, c3x, c3y, 4.0f * sc);
        rr_renderer_fill(r);

        // Inner bone marrow crevice
        rr_renderer_set_stroke(r, COLOR_HC_FOSSIL_BONE_SHAD);
        rr_renderer_set_line_width(r, 1.2f * sc);
        HC_GF_ROT(-8.0f, 0.0f, m0x, m0y)
        HC_GF_ROT(8.0f, 0.0f, m1x, m1y)
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, m0x, m0y);
        rr_renderer_line_to(r, m1x, m1y);
        rr_renderer_stroke(r);
    }
    else if (type == 1)
    {
        // 2. Pair of prehistoric curved dinosaur ribs
        rr_renderer_set_fill(r, 0x484e301d);
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, cx, cy, 22.0f * sc, 16.0f * sc);
        rr_renderer_fill(r);

        rr_renderer_set_stroke(r, COLOR_HC_FOSSIL_BONE);
        rr_renderer_set_line_width(r, 2.5f * sc);
        rr_renderer_set_line_cap(r, 1);

        // Rib 1
        HC_GF_ROT(-12.0f, -8.0f, r0x, r0y)
        HC_GF_ROT(0.0f, -14.0f, rctrl0x, rctrl0y)
        HC_GF_ROT(14.0f, -4.0f, r1x, r1y)
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, r0x, r0y);
        rr_renderer_quadratic_curve_to(r, rctrl0x, rctrl0y, r1x, r1y);
        rr_renderer_stroke(r);

        // Rib 2
        HC_GF_ROT(-10.0f, 4.0f, r2x, r2y)
        HC_GF_ROT(2.0f, -2.0f, rctrl1x, rctrl1y)
        HC_GF_ROT(16.0f, 8.0f, r3x, r3y)
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, r2x, r2y);
        rr_renderer_quadratic_curve_to(r, rctrl1x, rctrl1y, r3x, r3y);
        rr_renderer_stroke(r);
    }
    else
    {
        // 3. Ancient Theropod Fossil Tooth
        rr_renderer_set_fill(r, 0x484e301d);
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, cx, cy, 16.0f * sc, 12.0f * sc);
        rr_renderer_fill(r);

        // Curved tooth blade
        rr_renderer_set_fill(r, COLOR_HC_FOSSIL_BONE);
        HC_GF_ROT(-10.0f, 8.0f, t0x, t0y)
        HC_GF_ROT(-10.0f, -2.0f, t1x, t1y)
        HC_GF_ROT(12.0f, -8.0f, tipx, tipy)
        HC_GF_ROT(2.0f, 6.0f, t2x, t2y)

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, t0x, t0y);
        rr_renderer_quadratic_curve_to(r, t1x, t1y, tipx, tipy);
        rr_renderer_quadratic_curve_to(r, t2x, t2y, t0x, t0y);
        rr_renderer_close_path(r);
        rr_renderer_fill(r);

        // Serrated edge / enamel shine
        rr_renderer_set_stroke(r, 0xffffffff);
        rr_renderer_set_line_width(r, 1.0f * sc);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, t0x, t0y);
        rr_renderer_quadratic_curve_to(r, t1x, t1y, tipx, tipy);
        rr_renderer_stroke(r);
    }

    #undef HC_GF_ROT
}

// -------------------------------------------------------------
// PREHISTORIC FOSSILS EMBEDDED IN WALL STRATA ("chi tiết hóa thạch cho tường")
// -------------------------------------------------------------

// Fossil 1: Dinosaur Rib Cage & Spine (Xương sườn & đốt sống khủng long)
void draw_hc_fossil_ribcage(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale);

    // Excavated pocket in warm rock
    rr_renderer_set_fill(r, 0x484e301d);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 6.0f, 44.0f, 24.0f);
    rr_renderer_fill(r);

    // Spine backbone cord
    rr_renderer_set_stroke(r, COLOR_HC_FOSSIL_BONE);
    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -34.0f, -4.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, -8.0f, 34.0f, -2.0f);
    rr_renderer_stroke(r);

    // Vertebrae segments
    rr_renderer_set_fill(r, COLOR_HC_FOSSIL_BONE);
    for (int i = -3; i <= 3; ++i)
    {
        float vx = (float)i * 9.5f;
        float vy = -5.0f - (3 - abs(i)) * 0.8f;
        rr_renderer_begin_path(r);
        rr_renderer_rect(r, vx - 2.5f, vy - 3.0f, 5.0f, 6.0f);
        rr_renderer_fill(r);
    }

    // 5 Curved dinosaur ribs
    rr_renderer_set_stroke(r, COLOR_HC_FOSSIL_BONE);
    rr_renderer_set_line_width(r, 2.8f);
    float rib_offsets[5] = { -22.0f, -11.0f, 0.0f, 11.0f, 22.0f };
    float rib_lengths[5] = { 18.0f, 24.0f, 26.0f, 23.0f, 17.0f };

    for (int i = 0; i < 5; ++i)
    {
        float rx = rib_offsets[i];
        float ry = -4.0f;
        float rlen = rib_lengths[i];

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, rx, ry);
        rr_renderer_bezier_curve_to(r, rx + 4.0f, ry + rlen * 0.4f, rx + 8.0f, ry + rlen * 0.8f, rx + 2.0f, ry + rlen);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Fossil 2: Dinosaur Skull / Jaw imprint (Hóa thạch sọ & hàm răng khủng long)
void draw_hc_fossil_skull(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale);

    // Rock hollow
    rr_renderer_set_fill(r, 0x504e301d);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 0, 36.0f, 22.0f);
    rr_renderer_fill(r);

    // Main skull casing
    rr_renderer_set_fill(r, COLOR_HC_FOSSIL_BONE);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -26.0f, 6.0f);
    rr_renderer_line_to(r, -28.0f, -8.0f);
    rr_renderer_quadratic_curve_to(r, -10.0f, -14.0f, 14.0f, -6.0f);
    rr_renderer_line_to(r, 26.0f, 1.0f);
    rr_renderer_line_to(r, 18.0f, 5.0f);
    rr_renderer_line_to(r, -12.0f, 4.0f);
    rr_renderer_line_to(r, -20.0f, 10.0f);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // Eye socket
    rr_renderer_set_fill(r, 0xdd4d2c18);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -14.0f, -5.0f, 5.5f, 4.0f);
    rr_renderer_fill(r);

    // Antorbital fenestra
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 2.0f, -4.0f, 7.0f, 3.5f);
    rr_renderer_fill(r);

    // Nostril
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 19.0f, -1.5f, 3.0f, 2.0f);
    rr_renderer_fill(r);

    // Lower jaw
    rr_renderer_set_fill(r, COLOR_HC_FOSSIL_BONE);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -22.0f, 9.0f);
    rr_renderer_line_to(r, 24.0f, 7.0f);
    rr_renderer_line_to(r, 22.0f, 11.0f);
    rr_renderer_line_to(r, -20.0f, 14.0f);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // Serrated dinosaur teeth
    rr_renderer_set_fill(r, 0xffffffff);
    for (int t = 0; t < 6; ++t)
    {
        float tx = -4.0f + (float)t * 4.5f;
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, tx - 1.2f, 4.0f);
        rr_renderer_line_to(r, tx + 1.2f, 4.0f);
        rr_renderer_line_to(r, tx, 8.5f);
        rr_renderer_close_path(r);
        rr_renderer_fill(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Helper: Sharp conical fossil tooth
static void draw_hc_fossil_tooth_helper(struct rr_renderer *r, float rootX, float rootY, float angle, float width, float length, float tipRoundness)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, rootX, rootY);
    rr_renderer_rotate(r, angle);

    float halfW = width * 0.5f;
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -halfW, 0.0f);
    rr_renderer_quadratic_curve_to(r, -halfW * 0.6f, length * 0.6f, -tipRoundness * 0.4f, length);
    rr_renderer_quadratic_curve_to(r, 0.0f, length + tipRoundness * 0.5f, tipRoundness * 0.4f, length);
    rr_renderer_quadratic_curve_to(r, halfW * 0.6f, length * 0.6f, halfW, 0.0f);
    rr_renderer_close_path(r);

    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, 0xffaaaaaa);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

// Fossil 3: Ammonite spiral shell (Mẫu 3 HTML - Hóa thạch ốc xoắn Ammonite màu đá vôi ấm)
void draw_hc_fossil_ammonite(struct rr_renderer *r, float cx, float cy, float radius)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);

    float sc = radius / 38.0f;
    rr_renderer_scale(r, sc);

    // Excavated rock cavity
    rr_renderer_set_fill(r, 0x504e301d);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 2.0f, 0.0f, 44.0f, 42.0f);
    rr_renderer_fill(r);

    rr_renderer_translate(r, 4.0f, -2.0f);
    rr_renderer_scale(r, 0.72f);
    rr_renderer_rotate(r, -0.45f);

    const int steps = 48;
    float totalTheta = (float)M_PI * 3.55f;
    float outerX[49], outerY[49], outerTh[49], outerRout[49], outerRin[49];
    float innerX[49], innerY[49];

    for (int i = 0; i <= steps; i++)
    {
        float u = (float)i / (float)steps;
        float th = u * totalTheta;
        float rOut = 6.2f * expf(0.195f * th);
        float rIn  = rOut * 0.45f;
        outerX[i] = cosf(th) * rOut;
        outerY[i] = sinf(th) * rOut;
        outerTh[i] = th;
        outerRout[i] = rOut;
        outerRin[i] = rIn;
        innerX[i] = cosf(th) * rIn;
        innerY[i] = sinf(th) * rIn;
    }

    float lastOutX = outerX[steps];
    float lastOutY = outerY[steps];
    float lastOutTh = outerTh[steps];
    float lastInX  = innerX[steps];
    float lastInY  = innerY[steps];
    float midX = (lastOutX + lastInX) * 0.5f - sinf(lastOutTh) * 7.5f;
    float midY = (lastOutY + lastInY) * 0.5f + cosf(lastOutTh) * 7.5f;

    // 1. Nền vỏ xoắn màu đá vôi ấm (#D7CEC0)
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, outerX[0], outerY[0]);
    for (int i = 1; i <= steps; i++) {
        rr_renderer_line_to(r, outerX[i], outerY[i]);
    }
    rr_renderer_quadratic_curve_to(r, midX, midY, lastInX, lastInY);
    for (int i = steps - 1; i >= 0; i--) {
        rr_renderer_line_to(r, innerX[i], innerY[i]);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xffd7cec0);
    rr_renderer_fill(r);

    // 2. Hõm rốn ốc trung tâm (#A09686)
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 1.0f, 1.0f, 14.5f);
    rr_renderer_set_fill(r, 0xffa09686);
    rr_renderer_fill(r);

    // 3. Các vách ngăn buồng khí & hốc lõm bên trong vỏ
    rr_renderer_save(r);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, outerX[0], outerY[0]);
    for (int i = 1; i <= steps; i++) {
        rr_renderer_line_to(r, outerX[i], outerY[i]);
    }
    rr_renderer_quadratic_curve_to(r, midX, midY, lastInX, lastInY);
    for (int i = steps - 1; i >= 0; i--) {
        rr_renderer_line_to(r, innerX[i], innerY[i]);
    }
    rr_renderer_close_path(r);
    rr_renderer_clip(r);

    const int numChambers = 12;
    for (int k = 2; k < numChambers; k++)
    {
        float u = (float)k / (float)numChambers;
        float th = u * totalTheta;
        float rOut = 6.2f * expf(0.195f * th);
        float rMid = rOut * 0.72f;
        float ocx = cosf(th) * rMid;
        float ocy = sinf(th) * rMid;

        rr_renderer_save(r);
        rr_renderer_translate(r, ocx, ocy);
        rr_renderer_rotate(r, th);
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 0, 0, rOut * 0.14f, rOut * 0.08f);
        rr_renderer_set_fill(r, 0xffa09686);
        rr_renderer_fill(r);
        rr_renderer_restore(r);
    }

    for (int k = 1; k <= numChambers; k++)
    {
        float u = ((float)k - 0.5f) / (float)numChambers;
        float th = u * totalTheta;
        float rOut = 6.2f * expf(0.195f * th);
        float rIn  = rOut * 0.43f;

        float x1 = cosf(th) * rIn;
        float y1 = sinf(th) * rIn;
        float x2 = cosf(th) * (rOut + 2.0f);
        float y2 = sinf(th) * (rOut + 2.0f);
        float ctrlTh = th - 0.15f;
        float ctrlR  = (rIn + rOut) * 0.52f;

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, x1, y1);
        rr_renderer_quadratic_curve_to(r, cosf(ctrlTh) * ctrlR, sinf(ctrlTh) * ctrlR, x2, y2);
        rr_renderer_set_stroke(r, 0xffb2a898);
        float lw = rOut * 0.095f;
        if (lw < 3.6f) lw = 3.6f;
        rr_renderer_set_line_width(r, lw);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_stroke(r);
    }

    rr_renderer_restore(r);

    // 4. Viền ngoài vỏ xoắn (#B2A898)
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, outerX[0], outerY[0]);
    for (int i = 1; i <= steps; i++) {
        rr_renderer_line_to(r, outerX[i], outerY[i]);
    }
    rr_renderer_quadratic_curve_to(r, midX, midY, lastInX, lastInY);
    for (int i = steps - 1; i >= 0; i--) {
        rr_renderer_line_to(r, innerX[i], innerY[i]);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_stroke(r, 0xffb2a898);
    rr_renderer_set_line_width(r, 5.2f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    // Nút xoắn tâm
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 5.0f);
    rr_renderer_set_fill(r, 0xffd7cec0);
    rr_renderer_fill(r);
    rr_renderer_set_stroke(r, 0xffb2a898);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

// Fossil 4: Articulated Dinosaur Skeleton (Mẫu 4 HTML - Bộ xương hoàn chỉnh: Sọ + 5 Đốt sống + 4 Đôi xương sườn)
void draw_hc_fossil_skeleton(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale);

    // Excavated rock hollow
    rr_renderer_set_fill(r, 0x484e301d);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 68.0f, 40.0f);
    rr_renderer_fill(r);

    rr_renderer_translate(r, -2.0f, 0.0f);
    rr_renderer_rotate(r, -0.60f);
    rr_renderer_scale(r, 1.12f);

    struct { float x, y, scale; } spineNodes[5] = {
        { -55.0f, 11.0f, 0.74f },
        { -40.0f,  5.0f, 0.88f },
        { -25.0f,  1.0f, 1.00f },
        {  -9.0f, -2.0f, 1.04f },
        {   6.0f, -3.0f, 0.96f }
    };

    // 4 Curved Rib pairs
    for (int i = 1; i <= 4; i++)
    {
        float nx = spineNodes[i].x;
        float ny = spineNodes[i].y;
        float nscale = spineNodes[i].scale;
        float ribLen = 29.0f * nscale;
        float ribCurve = -10.0f * nscale;

        for (int dir = -1; dir <= 1; dir += 2)
        {
            rr_renderer_save(r);
            rr_renderer_translate(r, nx, ny);
            rr_renderer_rotate(r, (float)dir * 0.12f);

            // Dark bone border
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, 0.0f, (float)dir * 5.0f);
            rr_renderer_quadratic_curve_to(r, ribCurve, (float)dir * (ribLen * 0.68f), ribCurve - 4.0f, (float)dir * ribLen);
            rr_renderer_set_line_cap(r, 1);
            rr_renderer_set_line_width(r, 11.2f * nscale);
            rr_renderer_set_stroke(r, 0xffaaaaaa);
            rr_renderer_stroke(r);

            // Light bone core fill
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, 0.0f, (float)dir * 5.0f);
            rr_renderer_quadratic_curve_to(r, ribCurve, (float)dir * (ribLen * 0.68f), ribCurve - 4.0f, (float)dir * ribLen);
            rr_renderer_set_line_width(r, 5.2f * nscale);
            rr_renderer_set_stroke(r, 0xffd0d0d0);
            rr_renderer_stroke(r);

            rr_renderer_restore(r);
        }
    }

    // 5 Vertebrae blocks
    for (int i = 0; i < 5; i++)
    {
        float nx = spineNodes[i].x;
        float ny = spineNodes[i].y;
        float nscale = spineNodes[i].scale;
        float rx = 8.0f * nscale;
        float ry = 9.5f * nscale;

        rr_renderer_save(r);
        rr_renderer_translate(r, nx, ny);

        // Vertebra body
        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, -rx, -ry, rx * 2.0f, ry * 2.0f, 4.5f * nscale);
        rr_renderer_set_fill(r, 0xffd0d0d0);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 5.2f);
        rr_renderer_set_stroke(r, 0xffaaaaaa);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);
        rr_renderer_stroke(r);

        // Spinal socket
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 0.0f, 0.0f, 2.9f * nscale);
        rr_renderer_set_fill(r, 0xffa3a3a3);
        rr_renderer_fill(r);

        rr_renderer_restore(r);
    }

    // Predator Skull
    rr_renderer_save(r);
    rr_renderer_translate(r, 14.0f, -3.0f);

    // Teeth
    draw_hc_fossil_tooth_helper(r, 35.0f, -11.0f, -0.35f, 8.5f, -13.0f, 3.8f);
    draw_hc_fossil_tooth_helper(r, 22.0f, -15.0f, -0.25f, 9.0f, -14.0f, 3.8f);
    draw_hc_fossil_tooth_helper(r, 35.0f,  11.0f,  0.35f, 8.5f,  13.0f, 3.8f);
    draw_hc_fossil_tooth_helper(r, 22.0f,  15.0f,  0.25f, 9.0f,  14.0f, 3.8f);

    // Skull bone
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -2.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, -2.0f, -16.0f, 10.0f, -22.0f, 22.0f, -17.0f);
    rr_renderer_bezier_curve_to(r, 34.0f, -12.0f, 48.0f, -8.0f, 50.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, 48.0f, 8.0f, 34.0f, 12.0f, 22.0f, 17.0f);
    rr_renderer_bezier_curve_to(r, 10.0f, 22.0f, -2.0f, 16.0f, -2.0f, 0.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xffd0d0d0);
    rr_renderer_fill(r);

    // Sockets inside skull
    rr_renderer_save(r);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -2.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, -2.0f, -16.0f, 10.0f, -22.0f, 22.0f, -17.0f);
    rr_renderer_bezier_curve_to(r, 34.0f, -12.0f, 48.0f, -8.0f, 50.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, 48.0f, 8.0f, 34.0f, 12.0f, 22.0f, 17.0f);
    rr_renderer_bezier_curve_to(r, 10.0f, 22.0f, -2.0f, 16.0f, -2.0f, 0.0f);
    rr_renderer_close_path(r);
    rr_renderer_clip(r);

    for (int dir = -1; dir <= 1; dir += 2)
    {
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 15.0f, (float)dir * 8.2f, 6.2f, 4.4f);
        rr_renderer_set_fill(r, 0xffa3a3a3);
        rr_renderer_fill(r);
    }
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 35.0f, 0.0f, 5.5f, 3.2f);
    rr_renderer_set_fill(r, 0xffa3a3a3);
    rr_renderer_fill(r);
    rr_renderer_restore(r);

    // Skull outline
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -2.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, -2.0f, -16.0f, 10.0f, -22.0f, 22.0f, -17.0f);
    rr_renderer_bezier_curve_to(r, 34.0f, -12.0f, 48.0f, -8.0f, 50.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, 48.0f, 8.0f, 34.0f, 12.0f, 22.0f, 17.0f);
    rr_renderer_bezier_curve_to(r, 10.0f, 22.0f, -2.0f, 16.0f, -2.0f, 0.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_line_width(r, 6.0f);
    rr_renderer_set_stroke(r, 0xffaaaaaa);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    rr_renderer_restore(r);

    rr_renderer_context_state_free(r, &st);
}

// Fossil 5: Mosasaurus Marine Fossil (Mẫu 5 HTML - Hóa thạch Mosasaurus: vây chèo, sống lưng, đuôi rẽ, sọ cá sấu biển)
void draw_hc_fossil_mosasaurus(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale);

    // Excavated rock hollow
    rr_renderer_set_fill(r, 0x484e301d);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 74.0f, 38.0f);
    rr_renderer_fill(r);

    rr_renderer_translate(r, -2.0f, 2.0f);
    rr_renderer_rotate(r, -0.62f);

    // 1. Đôi vây chèo trước lớn
    for (int dir = -1; dir <= 1; dir += 2)
    {
        rr_renderer_save(r);
        rr_renderer_translate(r, 2.0f, (float)dir * 13.0f);
        rr_renderer_rotate(r, (float)dir * 0.58f);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -7.0f, 0.0f);
        rr_renderer_bezier_curve_to(r, -11.0f, (float)dir * 16.0f, -6.0f, (float)dir * 34.0f, 4.0f, (float)dir * 40.0f);
        rr_renderer_bezier_curve_to(r, 11.0f, (float)dir * 36.0f, 12.0f, (float)dir * 18.0f, 7.0f, 0.0f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, 0xffd0d0d0);
        rr_renderer_fill(r);

        rr_renderer_save(r);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -7.0f, 0.0f);
        rr_renderer_bezier_curve_to(r, -11.0f, (float)dir * 16.0f, -6.0f, (float)dir * 34.0f, 4.0f, (float)dir * 40.0f);
        rr_renderer_bezier_curve_to(r, 11.0f, (float)dir * 36.0f, 12.0f, (float)dir * 18.0f, 7.0f, 0.0f);
        rr_renderer_close_path(r);
        rr_renderer_clip(r);

        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 0.0f, (float)dir * 18.0f, 3.2f, 11.0f);
        rr_renderer_set_fill(r, 0xffa3a3a3);
        rr_renderer_fill(r);
        rr_renderer_restore(r);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -7.0f, 0.0f);
        rr_renderer_bezier_curve_to(r, -11.0f, (float)dir * 16.0f, -6.0f, (float)dir * 34.0f, 4.0f, (float)dir * 40.0f);
        rr_renderer_bezier_curve_to(r, 11.0f, (float)dir * 36.0f, 12.0f, (float)dir * 18.0f, 7.0f, 0.0f);
        rr_renderer_close_path(r);
        rr_renderer_set_line_width(r, 6.0f);
        rr_renderer_set_stroke(r, 0xffaaaaaa);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);
        rr_renderer_stroke(r);

        rr_renderer_restore(r);
    }

    // 2. Đôi vây chèo sau nhỏ hơn
    for (int dir = -1; dir <= 1; dir += 2)
    {
        rr_renderer_save(r);
        rr_renderer_translate(r, -30.0f, (float)dir * 9.0f);
        rr_renderer_rotate(r, (float)dir * 0.68f);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -5.0f, 0.0f);
        rr_renderer_bezier_curve_to(r, -8.0f, (float)dir * 10.0f, -4.0f, (float)dir * 22.0f, 3.0f, (float)dir * 25.0f);
        rr_renderer_bezier_curve_to(r, 8.0f, (float)dir * 22.0f, 8.0f, (float)dir * 11.0f, 5.0f, 0.0f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, 0xffd0d0d0);
        rr_renderer_fill(r);

        rr_renderer_set_line_width(r, 5.6f);
        rr_renderer_set_stroke(r, 0xffaaaaaa);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);
        rr_renderer_stroke(r);

        rr_renderer_restore(r);
    }

    // 3. Thân xương sống & đuôi lưỡi liềm
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 14.0f, -11.0f);
    rr_renderer_bezier_curve_to(r, -6.0f, -13.0f, -28.0f, -9.0f, -46.0f, -5.0f);
    rr_renderer_bezier_curve_to(r, -56.0f, -12.0f, -66.0f, -14.0f, -68.0f, -6.0f);
    rr_renderer_bezier_curve_to(r, -66.0f, 0.0f, -58.0f, 4.0f, -46.0f, 5.0f);
    rr_renderer_bezier_curve_to(r, -28.0f, 9.0f, -6.0f, 13.0f, 14.0f, 11.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xffd0d0d0);
    rr_renderer_fill(r);

    rr_renderer_save(r);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 14.0f, -11.0f);
    rr_renderer_bezier_curve_to(r, -6.0f, -13.0f, -28.0f, -9.0f, -46.0f, -5.0f);
    rr_renderer_bezier_curve_to(r, -56.0f, -12.0f, -66.0f, -14.0f, -68.0f, -6.0f);
    rr_renderer_bezier_curve_to(r, -66.0f, 0.0f, -58.0f, 4.0f, -46.0f, 5.0f);
    rr_renderer_bezier_curve_to(r, -28.0f, 9.0f, -6.0f, 13.0f, 14.0f, 11.0f);
    rr_renderer_close_path(r);
    rr_renderer_clip(r);

    float vx_list[5] = { 2.0f, -11.0f, -24.0f, -37.0f, -49.0f };
    rr_renderer_set_stroke(r, 0xffaaaaaa);
    rr_renderer_set_line_width(r, 4.8f);
    for (int i = 0; i < 5; i++)
    {
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, vx_list[i], -15.0f);
        rr_renderer_line_to(r, vx_list[i],  15.0f);
        rr_renderer_stroke(r);
    }

    float sx_list[4] = { 8.0f, -4.5f, -17.5f, -30.5f };
    rr_renderer_set_fill(r, 0xffa3a3a3);
    for (int i = 0; i < 4; i++)
    {
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, sx_list[i], 0.0f, 2.8f);
        rr_renderer_fill(r);
    }
    rr_renderer_restore(r);

    // Spine outline
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 14.0f, -11.0f);
    rr_renderer_bezier_curve_to(r, -6.0f, -13.0f, -28.0f, -9.0f, -46.0f, -5.0f);
    rr_renderer_bezier_curve_to(r, -56.0f, -12.0f, -66.0f, -14.0f, -68.0f, -6.0f);
    rr_renderer_bezier_curve_to(r, -66.0f, 0.0f, -58.0f, 4.0f, -46.0f, 5.0f);
    rr_renderer_bezier_curve_to(r, -28.0f, 9.0f, -6.0f, 13.0f, 14.0f, 11.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_line_width(r, 6.2f);
    rr_renderer_set_stroke(r, 0xffaaaaaa);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    // 4. Hộp sọ Mosasaurus thuôn dài răng nhọn
    rr_renderer_save(r);
    rr_renderer_translate(r, 10.0f, 0.0f);

    // Serrated teeth
    draw_hc_fossil_tooth_helper(r, 44.0f, -6.5f, -0.25f, 6.8f, -9.5f, 3.6f);
    draw_hc_fossil_tooth_helper(r, 31.0f, -9.5f, -0.22f, 7.5f, -10.5f, 3.6f);
    draw_hc_fossil_tooth_helper(r, 44.0f,  6.5f,  0.25f, 6.8f,  9.5f, 3.6f);
    draw_hc_fossil_tooth_helper(r, 31.0f,  9.5f,  0.22f, 7.5f,  10.5f, 3.6f);

    // Skull bone
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -2.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, -2.0f, -16.0f, 10.0f, -18.0f, 24.0f, -13.0f);
    rr_renderer_bezier_curve_to(r, 38.0f,  -9.0f, 56.0f,  -5.0f, 58.0f,   0.0f);
    rr_renderer_bezier_curve_to(r, 56.0f,   5.0f, 38.0f,   9.0f, 24.0f,  13.0f);
    rr_renderer_bezier_curve_to(r, 10.0f,  18.0f, -2.0f,  16.0f, -2.0f,   0.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xffd0d0d0);
    rr_renderer_fill(r);

    rr_renderer_save(r);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -2.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, -2.0f, -16.0f, 10.0f, -18.0f, 24.0f, -13.0f);
    rr_renderer_bezier_curve_to(r, 38.0f,  -9.0f, 56.0f,  -5.0f, 58.0f,   0.0f);
    rr_renderer_bezier_curve_to(r, 56.0f,   5.0f, 38.0f,   9.0f, 24.0f,  13.0f);
    rr_renderer_bezier_curve_to(r, 10.0f,  18.0f, -2.0f,  16.0f, -2.0f,   0.0f);
    rr_renderer_close_path(r);
    rr_renderer_clip(r);

    for (int dir = -1; dir <= 1; dir += 2)
    {
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 13.0f, (float)dir * 7.8f, 6.2f, 4.0f);
        rr_renderer_set_fill(r, 0xffa3a3a3);
        rr_renderer_fill(r);
    }
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 34.0f, 0.0f, 7.5f, 2.8f);
    rr_renderer_set_fill(r, 0xffa3a3a3);
    rr_renderer_fill(r);
    rr_renderer_restore(r);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -2.0f, 0.0f);
    rr_renderer_bezier_curve_to(r, -2.0f, -16.0f, 10.0f, -18.0f, 24.0f, -13.0f);
    rr_renderer_bezier_curve_to(r, 38.0f,  -9.0f, 56.0f,  -5.0f, 58.0f,   0.0f);
    rr_renderer_bezier_curve_to(r, 56.0f,   5.0f, 38.0f,   9.0f, 24.0f,  13.0f);
    rr_renderer_bezier_curve_to(r, 10.0f,  18.0f, -2.0f,  16.0f, -2.0f,   0.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_line_width(r, 6.4f);
    rr_renderer_set_stroke(r, 0xffaaaaaa);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    rr_renderer_restore(r);

    rr_renderer_restore(r);

    rr_renderer_context_state_free(r, &st);
}

// Fossil 4: Prehistoric Fern Frond Fossil (Hóa thạch lá dương xỉ carbon hóa)
void draw_hc_fossil_fern(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale);

    // Shale imprint pocket
    rr_renderer_set_fill(r, 0x383a2214);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 0, 32.0f, 16.0f);
    rr_renderer_fill(r);

    // Central rachis stem
    rr_renderer_set_stroke(r, COLOR_HC_FOSSIL_FERN);
    rr_renderer_set_line_width(r, 2.2f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -24.0f, 4.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, -2.0f, 24.0f, -6.0f);
    rr_renderer_stroke(r);

    // Carbonized fossil leaflets
    rr_renderer_set_fill(r, 0xcc263b1e);
    for (int p = 0; p < 7; ++p)
    {
        float t = (float)p / 6.0f;
        float lx = -20.0f + t * 40.0f;
        float ly = 3.0f - t * 8.0f;
        float sz = 4.5f + (3.0f - fabsf(t - 0.5f) * 6.0f);

        // Top leaflet
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, lx + 2.0f, ly - sz * 0.9f, sz * 0.65f, sz * 1.1f);
        rr_renderer_fill(r);

        // Bottom leaflet
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, lx - 1.0f, ly + sz * 0.9f, sz * 0.65f, sz * 1.1f);
        rr_renderer_fill(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Fossil 5: Dinosaur Femur Bone (Hóa thạch xương đùi khủng long)
void draw_hc_fossil_bone(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);
    rr_renderer_scale(r, scale);

    // Pocket
    rr_renderer_set_fill(r, 0x484e301d);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 0, 30.0f, 14.0f);
    rr_renderer_fill(r);

    // Left double condyle
    rr_renderer_set_fill(r, COLOR_HC_FOSSIL_BONE);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -18.0f, -3.5f, 5.0f);
    rr_renderer_fill(r);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -18.0f, 3.5f, 5.0f);
    rr_renderer_fill(r);

    // Right double condyle
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 18.0f, -3.5f, 5.0f);
    rr_renderer_fill(r);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 18.0f, 3.5f, 5.0f);
    rr_renderer_fill(r);

    // Bone shaft
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -18.0f, -3.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, -1.8f, 18.0f, -3.0f);
    rr_renderer_line_to(r, 18.0f, 3.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, 1.8f, -18.0f, 3.0f);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// PREHISTORIC GEOLOGICAL STRATA & ROCK CLEAVAGES ("có đá & dây leo trên tường")
// -------------------------------------------------------------
static void draw_hc_geological_strata(struct rr_renderer *r, int32_t nx, int32_t ny, float G,
                                      bool left_floor, bool right_floor, bool top_floor, bool bottom_floor,
                                      uint8_t detail_level)
{
    float bx = nx * G;
    float by = ny * G;
    float x_start = bx + (left_floor ? 24.0f : 0.0f);
    float x_end   = bx + G - (right_floor ? 24.0f : 0.0f);
    if (x_end <= x_start) return;

    uint64_t seed = rr_get_hash(((uint64_t)(uint32_t)nx << 32) | (uint32_t)ny);

    // 1. Ferruginous Red Siltstone Strata Layer (dải đá sắt đỏ trầm tích)
    float y_base1 = by + G * 0.25f;
    if (!top_floor || y_base1 > by + 32.0f)
    {
        rr_renderer_set_stroke(r, COLOR_HC_WALL_STRATA_IRON);
        rr_renderer_set_line_width(r, 4.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_begin_path(r);
        int steps = 12;
        for (int k = 0; k <= steps; ++k)
        {
            float t = (float)k / (float)steps;
            float px = x_start + t * (x_end - x_start);
            float wave = 7.0f * sinf(px * 0.015f + (float)ny * 1.7f) +
                         3.5f * cosf(px * 0.032f);
            float py = y_base1 + wave;
            if (k == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    // 2. Volcanic Bentonite Ash Layer (lớp tro núi lửa sáng màu)
    float y_base2 = by + G * 0.48f;
    rr_renderer_set_stroke(r, COLOR_HC_WALL_STRATA_ASH);
    rr_renderer_set_line_width(r, 3.5f);
    rr_renderer_begin_path(r);
    for (int k = 0; k <= 12; ++k)
    {
        float t = (float)k / 12.0f;
        float px = x_start + t * (x_end - x_start);
        float wave = 6.0f * sinf(px * 0.020f + 1.2f + (float)ny * 2.3f) +
                     2.5f * cosf(px * 0.040f);
        float py = y_base2 + wave;
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // 3. Carbonaceous Prehistoric Coal/Peat Seam (vỉa than đá cổ sinh sẫm)
    float y_base3 = by + G * 0.72f;
    if (!bottom_floor || y_base3 < by + G - 32.0f)
    {
        rr_renderer_set_stroke(r, COLOR_HC_WALL_STRATA_COAL);
        rr_renderer_set_line_width(r, 4.0f);
        rr_renderer_begin_path(r);
        for (int k = 0; k <= 12; ++k)
        {
            float t = (float)k / 12.0f;
            float px = x_start + t * (x_end - x_start);
            float wave = 8.0f * sinf(px * 0.012f + 2.8f + (float)ny * 0.9f) +
                         4.0f * cosf(px * 0.026f);
            float py = y_base3 + wave;
            if (k == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    // 4. Vertical Cliff Joints & Rock Fractures (khe nứt vách đá cổ đại)
    rr_renderer_set_stroke(r, 0x554d2c18);
    rr_renderer_set_line_width(r, 2.0f);
    int num_cracks = 3;
    for (int i = 0; i < num_cracks; ++i)
    {
        float cx = x_start + (x_end - x_start) * ((float)(i + 1) / (float)(num_cracks + 1));
        float cy0 = by + 20.0f + ((seed >> (i * 8)) & 15) * 4.0f;
        float cy1 = cy0 + 60.0f + ((seed >> (i * 8 + 4)) & 15) * 4.0f;
        if (cy1 > by + G - 20.0f) cy1 = by + G - 20.0f;

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy0);
        rr_renderer_line_to(r, cx + 4.0f, cy0 + (cy1 - cy0) * 0.5f);
        rr_renderer_line_to(r, cx - 2.0f, cy1);
        rr_renderer_stroke(r);
    }

    // 5. EMBEDDED FOSSIL FOR THIS CELL ("có chi tiết hóa thạch cho tường - Cấp 3 High trở lên")
    if (detail_level >= 3)
    {
        uint32_t fossil_roll = (uint32_t)(seed % 100);
        if (fossil_roll < 45)
        {
        float fx = bx + G * 0.30f + ((seed >> 24) & 31) * (G * 0.012f);
        float fy = by + G * 0.30f + ((seed >> 29) & 31) * (G * 0.012f);
        float frot = ((float)((seed >> 16) & 255) / 255.0f) * (float)M_PI * 0.6f - 0.3f;
        float fscale = 1.0f + ((seed >> 12) & 7) * 0.06f;

        if (left_floor && fx < bx + 50.0f) fx = bx + 50.0f;
        if (right_floor && fx > bx + G - 50.0f) fx = bx + G - 50.0f;
        if (top_floor && fy < by + 50.0f) fy = by + 50.0f;
        if (bottom_floor && fy > by + G - 50.0f) fy = by + G - 50.0f;

        uint32_t fossil_type = (seed >> 8) % 7;
        switch (fossil_type)
        {
        case 0: draw_hc_fossil_skeleton(r, fx, fy, fscale * 0.58f, frot); break; // Mẫu 4: Articulated Skeleton (Sọ + Cột sống + Xương sườn)
        case 1: draw_hc_fossil_mosasaurus(r, fx, fy, fscale * 0.58f, frot); break; // Mẫu 5: Mosasaurus Marine Fossil (Vây chèo + Sống lưng + Sọ nhọn)
        case 2: draw_hc_fossil_ammonite(r, fx, fy, 26.0f * fscale); break; // Mẫu 3: Ốc xoắn cúc đá Ammonite đá vôi ấm
        case 3: draw_hc_fossil_skull(r, fx, fy, fscale, frot); break;
        case 4: draw_hc_fossil_ribcage(r, fx, fy, fscale, frot); break;
        case 5: draw_hc_fossil_fern(r, fx, fy, fscale, frot); break;
        case 6: draw_hc_fossil_bone(r, fx, fy, fscale, frot); break;
        }
    }
}
}

// -------------------------------------------------------------
// THORNS & THORNY BRIAR VINES ("dây leo có lá và có gai, không phải hình tròn")
// -------------------------------------------------------------
void draw_hc_iconic_leaf(struct rr_renderer *r,
                        float bx, float by,
                        float tx, float ty,
                        float width,
                        float curl_factor,
                        uint32_t fill_color,
                        uint32_t stroke_color,
                        float stroke_w);

void draw_hc_thorn(struct rr_renderer *r, float px, float py,
                   float nx, float ny, float tx, float ty,
                   float t_len, float t_base)
{
    float tip_x = px + nx * t_len - tx * (t_len * 0.25f);
    float tip_y = py + ny * t_len - ty * (t_len * 0.25f);
    float b1_x = px - tx * t_base;
    float b1_y = py - ty * t_base;
    float b2_x = px + tx * t_base;
    float b2_y = py + ty * t_base;

    rr_renderer_set_fill(r, COLOR_HC_THORN_FILL); // #2D1806 gai nhọn sẫm màu
    rr_renderer_set_stroke(r, COLOR_HC_THORN_BORDER);
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, b1_x, b1_y);
    rr_renderer_line_to(r, tip_x, tip_y);
    rr_renderer_line_to(r, b2_x, b2_y);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
}

// -------------------------------------------------------------
// WALL VINES ALONG EDGES ("Viền dây leo cũ của wall ôm theo mép đá + có gai & lá nhọn - To gấp 5 lần")
// -------------------------------------------------------------
void draw_hc_wall_vines_horizontal(struct rr_renderer *r, float x0, float x1, float y,
                                   int32_t nx, int32_t ny, bool is_top, float G)
{
    uint64_t seed = rr_get_hash(((uint64_t)(uint32_t)nx << 32) | (uint32_t)ny ^ (is_top ? 0xbeef : 0xcafe));

    // 1. Dây leo chính ôm lượn theo mép vách đá (To gấp 5 lần: stroke 18px)
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 18.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    int steps = 14;
    rr_renderer_begin_path(r);
    for (int k = 0; k <= steps; ++k)
    {
        float t = (float)k / (float)steps;
        float px = x0 + t * (x1 - x0);
        float bump = is_top ? -rr_hc_wall_bump_h(nx, ny, px, G) : rr_hc_wall_bump_h(nx, ny + 1, px, G);
        float py = y + bump + 8.0f * sinf(px * 0.02f + (float)seed * 0.01f);
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // Lõi dây sáng tươi hơn
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_FILL);
    rr_renderer_set_line_width(r, 8.5f);
    rr_renderer_begin_path(r);
    for (int k = 0; k <= steps; ++k)
    {
        float t = (float)k / (float)steps;
        float px = x0 + t * (x1 - x0);
        float bump = is_top ? -rr_hc_wall_bump_h(nx, ny, px, G) : rr_hc_wall_bump_h(nx, ny + 1, px, G);
        float py = y + bump + 8.0f * sinf(px * 0.02f + (float)seed * 0.01f);
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // Gai nhọn mọc dọc theo viền dây leo (Gấp 5 lần: t_len = 38px, t_base = 15px)
    for (int th = 1; th <= 4; ++th)
    {
        float t = (float)th / 5.0f;
        float px = x0 + t * (x1 - x0);
        float bump = is_top ? -rr_hc_wall_bump_h(nx, ny, px, G) : rr_hc_wall_bump_h(nx, ny + 1, px, G);
        float py = y + bump + 8.0f * sinf(px * 0.02f + (float)seed * 0.01f);
        float side = (th % 2 == 0) ? 1.0f : -1.0f;
        draw_hc_thorn(r, px, py, 0.0f, (is_top ? -side : side), 1.0f, 0.0f, 38.0f, 15.0f);
    }

    // 2. Chùm lá nhọn có gân và viền dọc theo dây leo (To gấp 5 lần: sz = 78px, KHÔNG hình tròn!)
    int leaf_count = 4;
    for (int i = 0; i < leaf_count; ++i)
    {
        float t = (float)(i + 1) / (float)(leaf_count + 1);
        float px = x0 + t * (x1 - x0);
        float bump = is_top ? -rr_hc_wall_bump_h(nx, ny, px, G) : rr_hc_wall_bump_h(nx, ny + 1, px, G);
        float py = y + bump;
        float base_ang = is_top ? -(float)M_PI * 0.5f : (float)M_PI * 0.5f;
        if (i % 2 == 1) base_ang += 0.4f;
        else base_ang -= 0.4f;
        draw_hc_fast_leaf_cluster(r, px, py, base_ang, 78.0f + ((seed >> (i * 3)) & 3) * 6.0f);
    }

    // 3. Nhánh dây leo gai rủ xuống vách đá (To gấp 5 lần!)
    for (int d = 0; d < 2; ++d)
    {
        float t_pos = (d == 0) ? 0.30f : 0.70f;
        float hx = x0 + (x1 - x0) * t_pos + ((seed >> (d * 8)) & 15) * 8.0f;
        float bump = is_top ? -rr_hc_wall_bump_h(nx, ny, hx, G) : rr_hc_wall_bump_h(nx, ny + 1, hx, G);
        float hy = y + bump;
        float drop_len = 110.0f + ((seed >> (d * 8 + 4)) & 15) * 6.0f;
        float end_y = hy + drop_len;
        float mx = hx + (d == 0 ? -28.0f : 28.0f);
        float my = hy + drop_len * 0.5f;
        float ex = hx + (d == 0 ? -12.0f : 12.0f);

        rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
        rr_renderer_set_line_width(r, 12.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, hx, hy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, end_y);
        rr_renderer_stroke(r);

        rr_renderer_set_stroke(r, COLOR_HC_LEAF_FILL);
        rr_renderer_set_line_width(r, 5.5f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, hx, hy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, end_y);
        rr_renderer_stroke(r);

        // Gai nhọn trên nhánh rủ
        draw_hc_thorn(r, mx, my, (d == 0 ? -1.0f : 1.0f), 0.2f, 0.0f, 1.0f, 32.0f, 13.0f);

        draw_hc_fast_leaf_cluster(r, ex, end_y, (float)M_PI * 0.5f, 72.0f);
    }
}

void draw_hc_wall_vines_vertical(struct rr_renderer *r, float x, float y0, float y1,
                                        int32_t nx, int32_t ny, bool is_left, float G)
{
    uint64_t seed = rr_get_hash(((uint64_t)(uint32_t)nx << 32) | (uint32_t)ny ^ (is_left ? 0xfeed : 0xdead));

    // 1. Dây leo chính dọc mép vách đá (To gấp 5 lần: stroke 18px)
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 18.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    int steps = 14;
    rr_renderer_begin_path(r);
    for (int k = 0; k <= steps; ++k)
    {
        float t = (float)k / (float)steps;
        float py = y0 + t * (y1 - y0);
        float bump = is_left ? -rr_hc_wall_bump_v(nx, ny, py, G) : rr_hc_wall_bump_v(nx + 1, ny, py, G);
        float px = x + bump + 8.0f * sinf(py * 0.02f + (float)seed * 0.01f);
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // Lõi dây sáng tươi
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_FILL);
    rr_renderer_set_line_width(r, 8.5f);
    rr_renderer_begin_path(r);
    for (int k = 0; k <= steps; ++k)
    {
        float t = (float)k / (float)steps;
        float py = y0 + t * (y1 - y0);
        float bump = is_left ? -rr_hc_wall_bump_v(nx, ny, py, G) : rr_hc_wall_bump_v(nx + 1, ny, py, G);
        float px = x + bump + 8.0f * sinf(py * 0.02f + (float)seed * 0.01f);
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // Gai nhọn dọc mép đứng (Gấp 5 lần: t_len = 38px, t_base = 15px)
    for (int th = 1; th <= 4; ++th)
    {
        float t = (float)th / 5.0f;
        float py = y0 + t * (y1 - y0);
        float bump = is_left ? -rr_hc_wall_bump_v(nx, ny, py, G) : rr_hc_wall_bump_v(nx + 1, ny, py, G);
        float px = x + bump + 8.0f * sinf(py * 0.02f + (float)seed * 0.01f);
        float side = (th % 2 == 0) ? 1.0f : -1.0f;
        draw_hc_thorn(r, px, py, (is_left ? -side : side), 0.0f, 0.0f, 1.0f, 38.0f, 15.0f);
    }

    // 2. Chùm lá nhọn có gân và viền dọc theo dây leo (To gấp 5 lần: sz = 78px, KHÔNG hình tròn!)
    int leaf_count = 4;
    for (int i = 0; i < leaf_count; ++i)
    {
        float t = (float)(i + 1) / (float)(leaf_count + 1);
        float py = y0 + t * (y1 - y0);
        float bump = is_left ? -rr_hc_wall_bump_v(nx, ny, py, G) : rr_hc_wall_bump_v(nx + 1, ny, py, G);
        float px = x + bump;
        float base_ang = is_left ? (float)M_PI : 0.0f;
        if (i % 2 == 1) base_ang += 0.4f;
        else base_ang -= 0.4f;
        draw_hc_fast_leaf_cluster(r, px, py, base_ang, 78.0f + ((seed >> (i * 3)) & 3) * 6.0f);
    }

    // 3. Nhánh dây leo gai rủ xuống vách đá (To gấp 5 lần!)
    for (int d = 0; d < 2; ++d)
    {
        float t_pos = (d == 0) ? 0.30f : 0.70f;
        float py = y0 + (y1 - y0) * t_pos + ((seed >> (d * 8)) & 15) * 8.0f;
        float bump = is_left ? -rr_hc_wall_bump_v(nx, ny, py, G) : rr_hc_wall_bump_v(nx + 1, ny, py, G);
        float px = x + bump;
        float drape_len = 110.0f + ((seed >> (d * 8 + 4)) & 15) * 6.0f;
        float end_y = py + drape_len;
        float end_x = px + (is_left ? 24.0f : -24.0f);
        float mx = px + (is_left ? 36.0f : -36.0f);
        float my = py + drape_len * 0.5f;

        rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
        rr_renderer_set_line_width(r, 12.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, px, py);
        rr_renderer_quadratic_curve_to(r, mx, my, end_x, end_y);
        rr_renderer_stroke(r);

        rr_renderer_set_stroke(r, COLOR_HC_LEAF_FILL);
        rr_renderer_set_line_width(r, 5.5f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, px, py);
        rr_renderer_quadratic_curve_to(r, mx, my, end_x, end_y);
        rr_renderer_stroke(r);

        // Gai nhọn trên nhánh rủ
        draw_hc_thorn(r, mx, my, (is_left ? 1.0f : -1.0f), 0.2f, 0.0f, 1.0f, 32.0f, 13.0f);

        draw_hc_fast_leaf_cluster(r, end_x, end_y, (float)M_PI * 0.5f, 72.0f);
    }
}

// -------------------------------------------------------------
// PREHISTORIC CLIFFTOP TREES & SHRUBS ("Cây cối tiền sử mọc trên tường")
// Phong cách vector 2D tối giản có viền tone-sur-tone theo đúng ảnh mẫu
// Màu sắc theo gợi ý người dùng: Lá #397B19 (viền #2C6212), Gỗ #4C270B (viền #2D1806)
// Biến thể sáng / tối cho các tầng lá và cành trên / dưới
// -------------------------------------------------------------

// Discrete iconic spade leaf with 20% bo góc ở đỉnh lá, curved flair & curved central vein
void draw_hc_iconic_leaf(struct rr_renderer *r,
                        float bx, float by,
                        float tx, float ty,
                        float width,
                        float curve_fac,
                        uint32_t fill_color,
                        uint32_t stroke_color,
                        float stroke_w)
{
    float dx = tx - bx;
    float dy = ty - by;
    float L = sqrtf(dx * dx + dy * dy);
    if (L < 1.0f)
        return;

    float ux = dx / L, uy = dy / L;
    float px = -uy, py = ux;

    float c_shift = width * curve_fac;
    float r_bo = width * 0.20f; // 20% bo góc đỉnh lá theo yêu cầu

    // Điểm chuyển tiếp bên trái trước khi bo tròn đỉnh
    float t_left_x = tx + px * (c_shift * 0.20f + r_bo * 0.70f) - ux * (r_bo * 0.40f);
    float t_left_y = ty + py * (c_shift * 0.20f + r_bo * 0.70f) - uy * (r_bo * 0.40f);

    // Đỉnh chóp bo tròn
    float t_apex_x = tx + px * (c_shift * 0.20f) + ux * (r_bo * 0.50f);
    float t_apex_y = ty + py * (c_shift * 0.20f) + uy * (r_bo * 0.50f);

    // Điểm chuyển tiếp bên phải sau khi bo tròn đỉnh
    float t_right_x = tx + px * (c_shift * 0.20f - r_bo * 0.70f) - ux * (r_bo * 0.40f);
    float t_right_y = ty + py * (c_shift * 0.20f - r_bo * 0.70f) - uy * (r_bo * 0.40f);

    float cp1x = bx + ux * (L * 0.15f) + px * (width * 0.72f + c_shift * 0.5f);
    float cp1y = by + uy * (L * 0.15f) + py * (width * 0.72f + c_shift * 0.5f);
    float cp2x = bx + ux * (L * 0.62f) + px * (width * 0.52f + c_shift);
    float cp2y = by + uy * (L * 0.62f) + py * (width * 0.52f + c_shift);

    float cp3x = bx + ux * (L * 0.62f) - px * (width * 0.52f - c_shift);
    float cp3y = by + uy * (L * 0.62f) - py * (width * 0.52f - c_shift);
    float cp4x = bx + ux * (L * 0.15f) - px * (width * 0.72f - c_shift * 0.5f);
    float cp4y = by + uy * (L * 0.15f) - py * (width * 0.72f - c_shift * 0.5f);

    rr_renderer_set_fill(r, fill_color);
    rr_renderer_set_stroke(r, stroke_color);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // TỐI ƯU HÓA KHI FOV CAO / THU NHỎ XA (HIGH FOV LOD):
    // Khi kích thước hiển thị trên màn hình của lá nhỏ hơn 14px:
    // Vẽ đa giác lá bo tròn 4 đỉnh siêu tốc, giảm 80% tải tính toán mà hình thái, màu sắc và vị trí hoàn toàn đồng nhất!
    float screen_len = L * r->scale;
    if (screen_len < 14.0f)
    {
        rr_renderer_set_line_width(r, stroke_w < 3.2f ? stroke_w : 3.2f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, bx, by);
        rr_renderer_line_to(r, t_left_x, t_left_y);
        rr_renderer_line_to(r, t_apex_x, t_apex_y);
        rr_renderer_line_to(r, t_right_x, t_right_y);
        rr_renderer_close_path(r);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);
        return;
    }

    rr_renderer_set_line_width(r, stroke_w);

    // Leaf body với đỉnh bo tròn mềm mại
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, bx, by);
    rr_renderer_bezier_curve_to(r, cp1x, cp1y, cp2x, cp2y, t_left_x, t_left_y);
    rr_renderer_quadratic_curve_to(r, t_apex_x, t_apex_y, t_right_x, t_right_y);
    rr_renderer_bezier_curve_to(r, cp3x, cp3y, cp4x, cp4y, bx, by);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Nét gân lá cong vừa phải tạo điểm nhấn sống động, dừng trước đỉnh bo tròn
    float vx1 = bx + ux * (L * 0.05f);
    float vy1 = by + uy * (L * 0.05f);
    float vx2 = bx + ux * (L * 0.58f) + px * (c_shift * 0.85f);
    float vy2 = by + uy * (L * 0.58f) + py * (c_shift * 0.85f);
    float vmx = bx + ux * (L * 0.30f) + px * (c_shift * 0.65f);
    float vmy = by + uy * (L * 0.30f) + py * (c_shift * 0.65f);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, vx1, vy1);
    rr_renderer_quadratic_curve_to(r, vmx, vmy, vx2, vy2);
    rr_renderer_stroke(r);
}

// 1. Prehistoric Fern (Cây Dương Xỉ 3 nhánh - Lá dày đặc phủ kín cuống, đỉnh lá bo tròn)
void draw_hc_clifftop_fern_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    const int fronds = 3;
    const float step = 2.0f * (float)M_PI / 3.0f;
    const float curl_dir = 1.0f;

    // A. Vẽ 3 cuống gân chính (stems) từ tâm trước - uốn cong mềm mại
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 6.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    for (int f = 0; f < fronds; ++f)
    {
        float ang = rot + (float)f * step - (float)M_PI * 0.5f;
        float cp = -sinf(ang), sp = cosf(ang);
        float mid_d = R * 0.50f;
        float mid_c = R * 0.10f * curl_dir;
        float mx = cx + cosf(ang) * mid_d + cp * mid_c;
        float my = cy + sinf(ang) * mid_d + sp * mid_c;
        float end_a = ang + 0.14f * curl_dir;
        float ex = cx + cosf(end_a) * (R * 0.92f);
        float ey = cy + sinf(end_a) * (R * 0.92f);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);
    }

    // Tâm điểm kết nối
    rr_renderer_set_fill(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, 6.0f);
    rr_renderer_fill(r);

    // B. 6 cặp lá chét ôm dày đặc từ sát gốc đến ngọn (không để thân dài trống lá)
    static const struct {
        float t;
        float len_mul;
        float wid_mul;
        float spread;
    } pairs[6] = {
        { 0.14f, 0.28f, 0.22f, 0.82f },
        { 0.28f, 0.33f, 0.25f, 0.88f },
        { 0.42f, 0.36f, 0.27f, 0.92f },
        { 0.57f, 0.36f, 0.27f, 0.95f },
        { 0.72f, 0.32f, 0.24f, 0.98f },
        { 0.85f, 0.25f, 0.19f, 1.02f }
    };

    for (int f = 0; f < fronds; ++f)
    {
        float ang = rot + (float)f * step - (float)M_PI * 0.5f;
        float cp = -sinf(ang), sp = cosf(ang);
        float mid_d = R * 0.50f;
        float mid_c = R * 0.10f * curl_dir;
        float mx = cx + cosf(ang) * mid_d + cp * mid_c;
        float my = cy + sinf(ang) * mid_d + sp * mid_c;
        float end_a = ang + 0.14f * curl_dir;
        float ex = cx + cosf(end_a) * (R * 0.92f);
        float ey = cy + sinf(end_a) * (R * 0.92f);

        for (int p = 0; p < 6; ++p)
        {
            float t = pairs[p].t;
            float px = (1.0f - t) * (1.0f - t) * cx + 2.0f * (1.0f - t) * t * mx + t * t * ex;
            float py = (1.0f - t) * (1.0f - t) * cy + 2.0f * (1.0f - t) * t * my + t * t * ey;

            float tang_x = 2.0f * (1.0f - t) * (mx - cx) + 2.0f * t * (ex - mx);
            float tang_y = 2.0f * (1.0f - t) * (my - cy) + 2.0f * t * (ey - my);
            float t_ang = atan2f(tang_y, tang_x);

            float leaf_len = R * pairs[p].len_mul;
            float leaf_w = R * pairs[p].wid_mul;

            // Lá chét bên trái cong mềm về phía trước
            float al = t_ang - 0.90f * pairs[p].spread;
            draw_hc_iconic_leaf(r, px, py,
                                px + cosf(al) * leaf_len,
                                py + sinf(al) * leaf_len,
                                leaf_w, 0.18f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);

            // Lá chét bên phải cong đối xứng
            float ar = t_ang + 0.90f * pairs[p].spread;
            draw_hc_iconic_leaf(r, px, py,
                                px + cosf(ar) * leaf_len,
                                py + sinf(ar) * leaf_len,
                                leaf_w, -0.18f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
        }

        // Lá đỉnh ngọn (tầng trên sáng #43901E)
        float tang_x = 2.0f * (ex - mx);
        float tang_y = 2.0f * (ey - my);
        float t_ang = atan2f(tang_y, tang_x);
        float t_len = R * 0.25f;
        draw_hc_iconic_leaf(r, ex, ey,
                            ex + cosf(t_ang) * t_len,
                            ey + sinf(t_ang) * t_len,
                            R * 0.20f, 0.08f * curl_dir, COLOR_HC_LEAF_FILL_UPPER, COLOR_HC_LEAF_BORDER_UPPER, 5.0f);
    }
}

// 2. Prehistoric Fern Ancient (Cây Đại Thụ Dương Xỉ Cổ Đại / Bụi Rậm - Tán lá nhiều tầng dày đặc, cành gỗ có viền)
void draw_hc_clifftop_ancient_fern_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    // A. Cành gỗ có viền bo tròn (#4C270B thân cành, #2D1806 viền)
    static const struct {
        float ang_offset;
        float len_mul;
        float width;
        float curl;
    } branches[6] = {
        { 0.35f, 0.65f, 12.0f,  0.10f },
        { 1.25f, 0.60f, 10.0f, -0.12f },
        { 2.20f, 0.68f, 11.0f,  0.08f },
        { 3.40f, 0.62f, 10.0f, -0.10f },
        { 4.50f, 0.70f, 13.0f,  0.12f },
        { 5.60f, 0.62f, 10.0f, -0.08f }
    };

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Pass viền cành gỗ
    rr_renderer_set_stroke(r, COLOR_HC_WOOD_BORDER);
    for (int b = 0; b < 6; ++b)
    {
        float ang = rot + branches[b].ang_offset;
        float blen = R * branches[b].len_mul;
        float bcurl = branches[b].curl;
        float cp = -sinf(ang), sp = cosf(ang);
        float mx = cx + cosf(ang) * (blen * 0.5f) + cp * (blen * bcurl);
        float my = cy + sinf(ang) * (blen * 0.5f) + sp * (blen * bcurl);
        float ex = cx + cosf(ang + bcurl * 0.5f) * blen;
        float ey = cy + sinf(ang + bcurl * 0.5f) * blen;

        rr_renderer_set_line_width(r, branches[b].width + 6.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);
    }
    // Pass ruột cành gỗ
    rr_renderer_set_stroke(r, COLOR_HC_WOOD_FILL);
    for (int b = 0; b < 6; ++b)
    {
        float ang = rot + branches[b].ang_offset;
        float blen = R * branches[b].len_mul;
        float bcurl = branches[b].curl;
        float cp = -sinf(ang), sp = cosf(ang);
        float mx = cx + cosf(ang) * (blen * 0.5f) + cp * (blen * bcurl);
        float my = cy + sinf(ang) * (blen * 0.5f) + sp * (blen * bcurl);
        float ex = cx + cosf(ang + bcurl * 0.5f) * blen;
        float ey = cy + sinf(ang + bcurl * 0.5f) * blen;

        rr_renderer_set_line_width(r, branches[b].width);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);
    }

    // B. Tầng lá 1: 12 lá tầng dưới (màu tối hơn #306815, viền #244E0F)
    for (int i = 0; i < 12; ++i)
    {
        float ang = rot + (float)i * (2.0f * (float)M_PI / 12.0f) + 0.12f;
        float r_base = R * 0.22f;
        float r_tip = R * (0.88f + 0.10f * sinf((float)i * 2.3f));
        float bx = cx + cosf(ang) * r_base;
        float by = cy + sinf(ang) * r_base;
        float t_ang = ang + 0.10f * sinf((float)i * 1.7f);
        float tx = cx + cosf(t_ang) * r_tip;
        float ty = cy + sinf(t_ang) * r_tip;
        float cf = (i % 2 == 0 ? 0.20f : -0.20f);
        draw_hc_iconic_leaf(r, bx, by, tx, ty, R * 0.40f, cf, COLOR_HC_LEAF_FILL_LOWER, COLOR_HC_LEAF_BORDER_LOWER, 5.0f);
    }

    // C. Tầng lá 2: 9 lá tầng giữa (màu chuẩn #397B19, viền #2C6212)
    for (int i = 0; i < 9; ++i)
    {
        float ang = rot + ((float)i + 0.5f) * (2.0f * (float)M_PI / 9.0f);
        float r_base = R * 0.12f;
        float r_tip = R * 0.72f;
        float bx = cx + cosf(ang) * r_base;
        float by = cy + sinf(ang) * r_base;
        float t_ang = ang + 0.12f * cosf((float)i * 2.1f);
        float tx = cx + cosf(t_ang) * r_tip;
        float ty = cy + sinf(t_ang) * r_tip;
        float cf = (i % 2 == 0 ? -0.22f : 0.22f);
        draw_hc_iconic_leaf(r, bx, by, tx, ty, R * 0.42f, cf, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
    }

    // D. Tầng lá 3: 5 lá tầng đỉnh tâm (màu sáng #43901E, viền #326C16) che kín chồi
    for (int i = 0; i < 5; ++i)
    {
        float ang = rot + (float)i * (2.0f * (float)M_PI / 5.0f) + 0.25f;
        float r_tip = R * 0.46f;
        float t_ang = ang + 0.12f;
        float tx = cx + cosf(t_ang) * r_tip;
        float ty = cy + sinf(t_ang) * r_tip;
        draw_hc_iconic_leaf(r, cx, cy, tx, ty, R * 0.42f, 0.16f, COLOR_HC_LEAF_FILL_UPPER, COLOR_HC_LEAF_BORDER_UPPER, 5.0f);
    }
}

// 3. Prehistoric Star Cycad (Cây Tuế Tiền Sử 5 Nhánh Sao - 6 cặp lá mỗi tàu phủ kín từ tâm, bo góc tròn)
void draw_hc_clifftop_star_cycad_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    const int fronds = 5;
    const float step = 2.0f * (float)M_PI / 5.0f;
    const float curl_dir = 1.0f;

    // Cuống uốn cong nhẹ
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 6.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    for (int f = 0; f < fronds; ++f)
    {
        float ang = rot + (float)f * step - (float)M_PI * 0.5f;
        float cp = -sinf(ang), sp = cosf(ang);
        float mid_d = R * 0.50f;
        float mid_c = R * 0.08f * curl_dir;
        float mx = cx + cosf(ang) * mid_d + cp * mid_c;
        float my = cy + sinf(ang) * mid_d + sp * mid_c;
        float end_a = ang + 0.12f * curl_dir;
        float ex = cx + cosf(end_a) * (R * 0.92f);
        float ey = cy + sinf(end_a) * (R * 0.92f);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);
    }

    // Center hub
    rr_renderer_set_fill(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, 6.5f);
    rr_renderer_fill(r);

    // 6 cặp lá chét ôm sát cuống từ sát tâm đến ngọn
    static const struct {
        float t;
        float len_mul;
        float wid_mul;
        float spread;
    } pairs[6] = {
        { 0.16f, 0.28f, 0.22f, 0.82f },
        { 0.30f, 0.33f, 0.25f, 0.88f },
        { 0.45f, 0.35f, 0.26f, 0.92f },
        { 0.60f, 0.35f, 0.26f, 0.95f },
        { 0.74f, 0.32f, 0.24f, 0.98f },
        { 0.86f, 0.26f, 0.20f, 1.02f }
    };

    for (int f = 0; f < fronds; ++f)
    {
        float ang = rot + (float)f * step - (float)M_PI * 0.5f;
        float cp = -sinf(ang), sp = cosf(ang);
        float mid_d = R * 0.50f;
        float mid_c = R * 0.08f * curl_dir;
        float mx = cx + cosf(ang) * mid_d + cp * mid_c;
        float my = cy + sinf(ang) * mid_d + sp * mid_c;
        float end_a = ang + 0.12f * curl_dir;
        float ex = cx + cosf(end_a) * (R * 0.92f);
        float ey = cy + sinf(end_a) * (R * 0.92f);

        for (int p = 0; p < 6; ++p)
        {
            float t = pairs[p].t;
            float px = (1.0f - t) * (1.0f - t) * cx + 2.0f * (1.0f - t) * t * mx + t * t * ex;
            float py = (1.0f - t) * (1.0f - t) * cy + 2.0f * (1.0f - t) * t * my + t * t * ey;

            float tang_x = 2.0f * (1.0f - t) * (mx - cx) + 2.0f * t * (ex - mx);
            float tang_y = 2.0f * (1.0f - t) * (my - cy) + 2.0f * t * (ey - my);
            float t_ang = atan2f(tang_y, tang_x);

            float leaf_len = R * pairs[p].len_mul;
            float leaf_w = R * pairs[p].wid_mul;

            // Left
            float al = t_ang - 0.90f * pairs[p].spread;
            draw_hc_iconic_leaf(r, px, py,
                                px + cosf(al) * leaf_len,
                                py + sinf(al) * leaf_len,
                                leaf_w, 0.18f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);

            // Right
            float ar = t_ang + 0.90f * pairs[p].spread;
            draw_hc_iconic_leaf(r, px, py,
                                px + cosf(ar) * leaf_len,
                                py + sinf(ar) * leaf_len,
                                leaf_w, -0.18f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
        }

        // Terminal leaf at tip
        float tang_x = 2.0f * (ex - mx);
        float tang_y = 2.0f * (ey - my);
        float t_ang = atan2f(tang_y, tang_x);
        float t_len = R * 0.25f;
        draw_hc_iconic_leaf(r, ex, ey,
                            ex + cosf(t_ang) * t_len,
                            ey + sinf(t_ang) * t_len,
                            R * 0.20f, 0.08f * curl_dir, COLOR_HC_LEAF_FILL_UPPER, COLOR_HC_LEAF_BORDER_UPPER, 5.0f);
    }
}

// 4. Prehistoric Sprawling Canopy Tree (Cây Đại Thụ Thân Gỗ Phân Nhánh Tán Rộng - Cành bạnh có viền, 4 cặp lá mỗi cành + tán rậm)
void draw_hc_clifftop_canopy_tree_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    // 5 cành bạnh gỗ có viền (#4C270B thân cành, #2D1806 viền)
    static const struct {
        float ang_offset;
        float len_mul;
        float width;
        float curl;
    } boughs[5] = {
        { 0.20f, 0.88f, 14.0f,  0.12f },
        { 1.40f, 0.82f, 12.0f, -0.14f },
        { 2.70f, 0.92f, 15.0f,  0.14f },
        { 4.10f, 0.85f, 12.0f, -0.10f },
        { 5.20f, 0.90f, 13.0f,  0.14f }
    };

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Pass viền cành gỗ
    rr_renderer_set_stroke(r, COLOR_HC_WOOD_BORDER);
    for (int b = 0; b < 5; ++b)
    {
        float ang = rot + boughs[b].ang_offset;
        float blen = R * boughs[b].len_mul;
        float bcurl = boughs[b].curl;
        float cp = -sinf(ang), sp = cosf(ang);
        float mx = cx + cosf(ang) * (blen * 0.5f) + cp * (blen * bcurl);
        float my = cy + sinf(ang) * (blen * 0.5f) + sp * (blen * bcurl);
        float ex = cx + cosf(ang + bcurl * 0.5f) * blen;
        float ey = cy + sinf(ang + bcurl * 0.5f) * blen;

        rr_renderer_set_line_width(r, boughs[b].width + 6.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);
    }
    // Pass ruột cành gỗ
    rr_renderer_set_stroke(r, COLOR_HC_WOOD_FILL);
    for (int b = 0; b < 5; ++b)
    {
        float ang = rot + boughs[b].ang_offset;
        float blen = R * boughs[b].len_mul;
        float bcurl = boughs[b].curl;
        float cp = -sinf(ang), sp = cosf(ang);
        float mx = cx + cosf(ang) * (blen * 0.5f) + cp * (blen * bcurl);
        float my = cy + sinf(ang) * (blen * 0.5f) + sp * (blen * bcurl);
        float ex = cx + cosf(ang + bcurl * 0.5f) * blen;
        float ey = cy + sinf(ang + bcurl * 0.5f) * blen;

        rr_renderer_set_line_width(r, boughs[b].width);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);
    }

    // 4 cặp lá dày ôm dọc theo mỗi cành gỗ + chùm 3 lá đầu cành
    for (int b = 0; b < 5; ++b)
    {
        float ang = rot + boughs[b].ang_offset;
        float blen = R * boughs[b].len_mul;
        float cos_a = cosf(ang), sin_a = sinf(ang);

        static const float t_pos[4] = { 0.35f, 0.52f, 0.70f, 0.84f };
        for (int k = 0; k < 4; ++k)
        {
            float px = cx + cos_a * (blen * t_pos[k]);
            float py = cy + sin_a * (blen * t_pos[k]);
            float l_len = R * 0.36f;
            float l_w = R * 0.28f;

            float al = ang - 0.65f;
            draw_hc_iconic_leaf(r, px, py,
                                px + cosf(al) * l_len,
                                py + sinf(al) * l_len,
                                l_w, 0.18f, COLOR_HC_LEAF_FILL_LOWER, COLOR_HC_LEAF_BORDER_LOWER, 5.0f);

            float ar = ang + 0.65f;
            draw_hc_iconic_leaf(r, px, py,
                                px + cosf(ar) * l_len,
                                py + sinf(ar) * l_len,
                                l_w, -0.18f, COLOR_HC_LEAF_FILL_LOWER, COLOR_HC_LEAF_BORDER_LOWER, 5.0f);
        }

        // Chùm 3 lá đầu cành gỗ
        float tx = cx + cos_a * (blen * 0.90f);
        float ty = cy + sin_a * (blen * 0.90f);
        draw_hc_iconic_leaf(r, tx, ty,
                            tx + cos_a * (R * 0.36f),
                            ty + sin_a * (R * 0.36f),
                            R * 0.28f, 0.10f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
        draw_hc_iconic_leaf(r, tx, ty,
                            tx + cosf(ang - 0.45f) * (R * 0.30f),
                            ty + sinf(ang - 0.45f) * (R * 0.30f),
                            R * 0.24f, 0.15f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
        draw_hc_iconic_leaf(r, tx, ty,
                            tx + cosf(ang + 0.45f) * (R * 0.30f),
                            ty + sinf(ang + 0.45f) * (R * 0.30f),
                            R * 0.24f, -0.15f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
    }

    // Tầng tán lá giữa (9 lá xanh tươi xòe đều, bo tròn)
    for (int i = 0; i < 9; ++i)
    {
        float ang = rot + (float)i * (2.0f * (float)M_PI / 9.0f) + 0.18f;
        float r_base = R * 0.15f;
        float r_tip = R * 0.68f;
        float bx = cx + cosf(ang) * r_base;
        float by = cy + sinf(ang) * r_base;
        float t_ang = ang + 0.12f * sinf((float)i * 1.5f);
        float tx = cx + cosf(t_ang) * r_tip;
        float ty = cy + sinf(t_ang) * r_tip;
        float cf = (i % 2 == 0 ? 0.20f : -0.20f);
        draw_hc_iconic_leaf(r, bx, by, tx, ty, R * 0.40f, cf, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
    }

    // Tầng đỉnh tâm (chùm 5 lá lớn màu sáng #43901E)
    for (int i = 0; i < 5; ++i)
    {
        float ang = rot + (float)i * (2.0f * (float)M_PI / 5.0f) + 0.32f;
        float r_tip = R * 0.45f;
        float t_ang = ang + 0.12f;
        float tx = cx + cosf(t_ang) * r_tip;
        float ty = cy + sinf(t_ang) * r_tip;
        draw_hc_iconic_leaf(r, cx, cy, tx, ty, R * 0.40f, 0.16f, COLOR_HC_LEAF_FILL_UPPER, COLOR_HC_LEAF_BORDER_UPPER, 5.0f);
    }
}

// 5. Prehistoric Giant Horsetail / Calamites (Cây Mộc Tặc Cổ Đại - 2 vòng lá tỏa tia dày dặn, bo tròn đầu lá)
void draw_hc_clifftop_calamites_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    // Vòng ngoài: 12 lá xanh đậm vươn dài bo tròn đầu lá (#306815, viền #244E0F)
    for (int i = 0; i < 12; ++i)
    {
        float ang = rot + (float)i * (2.0f * (float)M_PI / 12.0f);
        float bx = cx + cosf(ang) * (R * 0.18f);
        float by = cy + sinf(ang) * (R * 0.18f);
        float t_ang = ang + 0.10f;
        float tx = cx + cosf(t_ang) * (R * 0.92f);
        float ty = cy + sinf(t_ang) * (R * 0.92f);
        float cf = (i % 2 == 0 ? 0.18f : -0.18f);
        draw_hc_iconic_leaf(r, bx, by, tx, ty, R * 0.36f, cf, COLOR_HC_LEAF_FILL_LOWER, COLOR_HC_LEAF_BORDER_LOWER, 5.0f);
    }

    // Vòng trong: 9 lá xanh tươi xếp so le cong ngược chiều (#397B19, viền #2C6212)
    for (int i = 0; i < 9; ++i)
    {
        float ang = rot + ((float)i + 0.5f) * (2.0f * (float)M_PI / 9.0f);
        float bx = cx + cosf(ang) * (R * 0.08f);
        float by = cy + sinf(ang) * (R * 0.08f);
        float t_ang = ang - 0.12f;
        float tx = cx + cosf(t_ang) * (R * 0.68f);
        float ty = cy + sinf(t_ang) * (R * 0.68f);
        float cf = (i % 2 == 0 ? -0.20f : 0.20f);
        draw_hc_iconic_leaf(r, bx, by, tx, ty, R * 0.38f, cf, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
    }

    // Tâm thân gỗ mộc tặc phân đốt đặc trưng (#4C270B ruột, #2D1806 viền)
    float r_core = R * 0.22f;
    rr_renderer_set_fill(r, COLOR_HC_WOOD_FILL);
    rr_renderer_set_stroke(r, COLOR_HC_WOOD_BORDER);
    rr_renderer_set_line_width(r, 5.0f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, r_core);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    rr_renderer_set_fill(r, COLOR_HC_LEAF_FILL_UPPER);
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER_UPPER);
    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, r_core * 0.50f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
}

// 6. Prehistoric Amber Cone Cycad (Cây Tuế Nón Hổ Phách 4 Nhánh Thập Tự - 6 cặp lá mỗi tàu ôm trọn nón hạt)
void draw_hc_clifftop_amber_cycad_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    const int fronds = 4;
    const float step = 0.5f * (float)M_PI;
    const float curl_dir = 1.0f;

    // 4 cuống lá uốn cong nhẹ
    rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
    rr_renderer_set_line_width(r, 6.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    for (int f = 0; f < fronds; ++f)
    {
        float ang = rot + (float)f * step;
        float cp = -sinf(ang), sp = cosf(ang);
        float mid_d = R * 0.50f;
        float mid_c = R * 0.08f * curl_dir;
        float mx = cx + cosf(ang) * mid_d + cp * mid_c;
        float my = cy + sinf(ang) * mid_d + sp * mid_c;
        float end_a = ang + 0.12f * curl_dir;
        float ex = cx + cosf(end_a) * (R * 0.92f);
        float ey = cy + sinf(end_a) * (R * 0.92f);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);
    }

    // 6 cặp lá chét ôm dày đặc từ sát gốc đến ngọn
    static const struct {
        float t;
        float len_mul;
        float wid_mul;
        float spread;
    } pairs[6] = {
        { 0.18f, 0.28f, 0.22f, 0.82f },
        { 0.32f, 0.34f, 0.26f, 0.88f },
        { 0.46f, 0.36f, 0.27f, 0.92f },
        { 0.60f, 0.36f, 0.27f, 0.95f },
        { 0.74f, 0.32f, 0.24f, 0.98f },
        { 0.86f, 0.26f, 0.20f, 1.02f }
    };

    for (int f = 0; f < fronds; ++f)
    {
        float ang = rot + (float)f * step;
        float cp = -sinf(ang), sp = cosf(ang);
        float mid_d = R * 0.50f;
        float mid_c = R * 0.08f * curl_dir;
        float mx = cx + cosf(ang) * mid_d + cp * mid_c;
        float my = cy + sinf(ang) * mid_d + sp * mid_c;
        float end_a = ang + 0.12f * curl_dir;
        float ex = cx + cosf(end_a) * (R * 0.92f);
        float ey = cy + sinf(end_a) * (R * 0.92f);

        for (int p = 0; p < 6; ++p)
        {
            float t = pairs[p].t;
            float px = (1.0f - t) * (1.0f - t) * cx + 2.0f * (1.0f - t) * t * mx + t * t * ex;
            float py = (1.0f - t) * (1.0f - t) * cy + 2.0f * (1.0f - t) * t * my + t * t * ey;

            float tang_x = 2.0f * (1.0f - t) * (mx - cx) + 2.0f * t * (ex - mx);
            float tang_y = 2.0f * (1.0f - t) * (my - cy) + 2.0f * t * (ey - my);
            float t_ang = atan2f(tang_y, tang_x);

            float leaf_len = R * pairs[p].len_mul;
            float leaf_w = R * pairs[p].wid_mul;

            // Left
            float al = t_ang - 0.90f * pairs[p].spread;
            draw_hc_iconic_leaf(r, px, py,
                                px + cosf(al) * leaf_len,
                                py + sinf(al) * leaf_len,
                                leaf_w, 0.18f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);

            // Right
            float ar = t_ang + 0.90f * pairs[p].spread;
            draw_hc_iconic_leaf(r, px, py,
                                px + cosf(ar) * leaf_len,
                                py + sinf(ar) * leaf_len,
                                leaf_w, -0.18f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 5.0f);
        }

        // Lá đỉnh
        float tang_x = 2.0f * (ex - mx);
        float tang_y = 2.0f * (ey - my);
        float t_ang = atan2f(tang_y, tang_x);
        float t_len = R * 0.25f;
        draw_hc_iconic_leaf(r, ex, ey,
                            ex + cosf(t_ang) * t_len,
                            ey + sinf(t_ang) * t_len,
                            R * 0.20f, 0.08f * curl_dir, COLOR_HC_LEAF_FILL_UPPER, COLOR_HC_LEAF_BORDER_UPPER, 5.0f);
    }

    // 4 nón hạt hổ phách cổ đại (#DCA64E, viền #2D1806) ôm trọn quanh tâm
    for (int c_i = 0; c_i < 4; ++c_i)
    {
        float c_ang = rot + ((float)c_i + 0.5f) * (0.5f * (float)M_PI);
        float cone_dist = R * 0.24f;
        float cone_r = R * 0.13f;
        float cx_c = cx + cosf(c_ang) * cone_dist;
        float cy_c = cy + sinf(c_ang) * cone_dist;

        rr_renderer_set_fill(r, COLOR_HC_AMBER_FILL);
        rr_renderer_set_stroke(r, COLOR_HC_AMBER_BORDER);
        rr_renderer_set_line_width(r, 4.0f);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, cx_c, cy_c, cone_r);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Điểm sáng óng ánh hổ phách
        rr_renderer_set_fill(r, COLOR_HC_AMBER_LIGHT);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, cx_c, cy_c, cone_r * 0.40f);
        rr_renderer_fill(r);
    }

    // Khối tâm gỗ (#4C270B ruột, #2D1806 viền)
    float r_hub = R * 0.13f;
    rr_renderer_set_fill(r, COLOR_HC_WOOD_FILL);
    rr_renderer_set_stroke(r, COLOR_HC_WOOD_BORDER);
    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, r_hub);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
}

// Bụi dây leo gai tiền sử bò trên mặt vách đá bên trong ("dây leo có lá và có gai, không phải hình tròn - To gấp 5 lần")
void draw_hc_plateau_creeping_vines(struct rr_renderer *r, float x0, float y0, float G, int32_t nx, int32_t ny)
{
    uint64_t wseed = rr_get_hash(((uint64_t)(uint32_t)nx << 32) | (uint32_t)ny ^ 0x48a1);
    if ((wseed % 100) >= 55)
        return; // ~55% số ô vách đá có cụm dây leo gai

    // Tâm bụi dây leo nằm độc lập sâu bên trong ô tường (0.30*G đến 0.70*G)
    float rx = (float)((wseed >> 16) & 255) / 255.0f;
    float ry = (float)((wseed >> 24) & 255) / 255.0f;
    float cx = x0 + (0.30f + rx * 0.40f) * G;
    float cy = y0 + (0.30f + ry * 0.40f) * G;
    float base_rot = (float)(wseed & 255) * 0.0245f;

    // 3 nhánh cuống dây leo uốn cong tỏa đều quanh tâm (To gấp 5 lần!)
    int branches = 3;
    float step = 2.0f * (float)M_PI / (float)branches;

    for (int b = 0; b < branches; ++b)
    {
        float ang = base_rot + (float)b * step + (float)(((wseed >> (b * 4)) & 7) - 3) * 0.08f;
        float blen = 175.0f + (float)((wseed >> (b * 5)) & 15) * 5.0f; // Bán kính 175px đến 250px (gấp 5 lần)
        float curl = (b % 2 == 0) ? 0.35f : -0.35f;

        float cp_x = -sinf(ang);
        float cp_y = cosf(ang);
        float mx = cx + cosf(ang) * (blen * 0.5f) + cp_x * (blen * curl);
        float my = cy + sinf(ang) * (blen * 0.5f) + cp_y * (blen * curl);
        float ex = cx + cosf(ang + curl * 0.45f) * blen;
        float ey = cy + sinf(ang + curl * 0.45f) * blen;

        // 1. Thân cuống dây leo xanh đậm uốn lượn (To gấp 5 lần: stroke 18px)
        rr_renderer_set_stroke(r, COLOR_HC_LEAF_BORDER);
        rr_renderer_set_line_width(r, 18.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);

        // Lõi sáng
        rr_renderer_set_stroke(r, COLOR_HC_LEAF_FILL);
        rr_renderer_set_line_width(r, 8.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_quadratic_curve_to(r, mx, my, ex, ey);
        rr_renderer_stroke(r);

        // 2. Gai nhọn (thorns) dọc theo thân cuống (Gấp 5 lần: 40px dài, 15px rộng)
        static const float t_thorns[3] = { 0.25f, 0.55f, 0.80f };
        for (int th = 0; th < 3; ++th)
        {
            float t = t_thorns[th];
            float px = (1.0f - t) * (1.0f - t) * cx + 2.0f * (1.0f - t) * t * mx + t * t * ex;
            float py = (1.0f - t) * (1.0f - t) * cy + 2.0f * (1.0f - t) * t * my + t * t * ey;

            float dx = 2.0f * (1.0f - t) * (mx - cx) + 2.0f * t * (ex - mx);
            float dy = 2.0f * (1.0f - t) * (my - cy) + 2.0f * t * (ey - my);
            float l = sqrtf(dx * dx + dy * dy);
            if (l < 0.001f) l = 1.0f;
            float tx = dx / l, ty = dy / l;

            float side = (th % 2 == 0) ? 1.0f : -1.0f;
            float nx_v = -ty * side;
            float ny_v = tx * side;
            draw_hc_thorn(r, px, py, nx_v, ny_v, tx, ty, 40.0f, 15.0f);
        }

        // 3. Các cặp lá nhọn có gân và viền (#397B19, viền #2C6212, Gấp 5 lần: llen=78px, lw=52px, KHÔNG hình tròn!)
        static const float t_leaves[2] = { 0.40f, 0.75f };
        for (int k = 0; k < 2; ++k)
        {
            float t = t_leaves[k];
            float px = (1.0f - t) * (1.0f - t) * cx + 2.0f * (1.0f - t) * t * mx + t * t * ex;
            float py = (1.0f - t) * (1.0f - t) * cy + 2.0f * (1.0f - t) * t * my + t * t * ey;

            float dx = 2.0f * (1.0f - t) * (mx - cx) + 2.0f * t * (ex - mx);
            float dy = 2.0f * (1.0f - t) * (my - cy) + 2.0f * t * (ey - my);
            float tang = atan2f(dy, dx);

            float llen = 78.0f;
            float lw = 52.0f;
            float al = tang - 0.85f;
            float ar = tang + 0.85f;

            draw_hc_iconic_leaf(r, px, py, px + cosf(al) * llen, py + sinf(al) * llen, lw, 0.16f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 6.0f);
            draw_hc_iconic_leaf(r, px, py, px + cosf(ar) * llen, py + sinf(ar) * llen, lw, -0.16f, COLOR_HC_LEAF_FILL, COLOR_HC_LEAF_BORDER, 6.0f);
        }

        // 4. Lá ngọn đỉnh nhọn
        float dx = 2.0f * (ex - mx);
        float dy = 2.0f * (ey - my);
        float tang = atan2f(dy, dx);
        draw_hc_iconic_leaf(r, ex, ey, ex + cosf(tang) * 72.0f, ey + sinf(tang) * 72.0f, 48.0f, 0.0f, COLOR_HC_LEAF_FILL_UPPER, COLOR_HC_LEAF_BORDER_UPPER, 6.0f);
    }
}

// -------------------------------------------------------------
// RENDER HELL CREEK WALL MAP (Multi-Pass Prehistoric Cliff Walls)
// -------------------------------------------------------------
void render_hellcreek_rough_map(struct rr_renderer *r,
                                struct rr_maze_grid *grid,
                                uint32_t maze_dim,
                                float grid_size,
                                double leftX, double topY,
                                double rightX, double bottomY,
                                uint8_t detail_level)
{
    uint8_t lvl = detail_level;
    if (lvl < 1) lvl = 1;
    if (lvl > 4) lvl = 4;

    float G = grid_size;
    float pad = 2.0f;
    float cam_x = (float)(leftX + rightX) * 0.5f;
    float cam_y = (float)(topY + bottomY) * 0.5f;

    // Khoảng cách tải động theo tầm nhìn người chơi ("đi đến đâu load đến đấy khi fov cao")
    // Ở Ultra/High: Bán kính bao trọn màn hình, đảm bảo đầy đủ cây cối, dây leo, địa tầng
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

    int32_t nx0 = (int32_t)floor(leftX / G) - 1;
    int32_t ny0 = (int32_t)floor(topY / G) - 1;
    int32_t nx1 = (int32_t)ceil(rightX / G) + 1;
    int32_t ny1 = (int32_t)ceil(bottomY / G) + 1;

    if (nx0 < 0) nx0 = 0;
    if (ny0 < 0) ny0 = 0;
    if (nx1 > (int32_t)maze_dim) nx1 = (int32_t)maze_dim;
    if (ny1 > (int32_t)maze_dim) ny1 = (int32_t)maze_dim;

    // PASS 1: Base Wall Fills (Màu nâu sáng ấm áp tiền sử)
    rr_renderer_set_fill(r, COLOR_HC_WALL_FILL);

    for (int32_t ny = ny0; ny < ny1; ++ny)
    {
        for (int32_t nx = nx0; nx < nx1; ++nx)
        {
            if (!is_wall_cell(grid, maze_dim, nx, ny))
                continue; // floor cell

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

            uint32_t wall_fill_col = COLOR_HC_WALL_FILL;

            if (!left_floor && !right_floor && !top_floor && !bottom_floor)
            {
                // Fully solid interior wall cell: extend on all 4 sides to overlap adjacent walls
                rr_renderer_set_fill(r, wall_fill_col);
                rr_renderer_fill_rect(r, x0 - pad, y0 - pad, G + 2.0f * pad, G + 2.0f * pad);
                if (lvl >= 2 && dist <= 3200.0f)
                    draw_hc_geological_strata(r, nx, ny, G, false, false, false, false, lvl);
                continue;
            }

            // Perpendicular cell with rough rocky edges facing floor
            rr_renderer_set_fill(r, wall_fill_col);
            rr_renderer_begin_path(r);

            if (top_floor || left_floor)
                rr_renderer_move_to(r, x0, y0);
            else
                rr_renderer_move_to(r, x0_ext, y0_ext);

            // Top edge: x0 -> x1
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

            // Right edge: y0 -> y1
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

            // Bottom edge: x1 -> x0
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

            // Left edge: y1 -> y0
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
            rr_renderer_set_fill(r, wall_fill_col);
            rr_renderer_fill(r);

            if (lvl >= 2 && dist <= load_dist_decor)
                draw_hc_geological_strata(r, nx, ny, G, left_floor, right_floor, top_floor, bottom_floor, lvl);
        }
    }

    // PASS 2: Drop Shadow (outer depth against floor)
    if (lvl > 1)
    {
        rr_renderer_set_stroke(r, 0xff000000);
        rr_renderer_set_line_width(r, 18.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);
        rr_renderer_set_global_alpha(r, 0.20f);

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
            }
        }
        rr_renderer_set_global_alpha(r, 1.0f);
    }

    // Cấp 1 (Low): Dừng tại đây! "chỉ có texture tường ko có cái gì trang trí cả"
    if (lvl <= 1)
        return;

    // PASS 3: Prehistoric Hanging & Creeping Vines on Wall Edges (Cấp 2+)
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

            uint64_t vseed = rr_get_hash(((uint64_t)(uint32_t)nx << 32) | (uint32_t)ny);
            if (top_floor && ((vseed & 3) != 0))
                draw_hc_wall_vines_horizontal(r, x0, x1, y0, nx, ny, true, G);
            if (bottom_floor && (((vseed >> 2) & 3) != 0))
                draw_hc_wall_vines_horizontal(r, x0, x1, y1, nx, ny, false, G);
            if (left_floor && (((vseed >> 4) & 3) != 0))
                draw_hc_wall_vines_vertical(r, x0, y0, y1, nx, ny, true, G);
            if (right_floor && (((vseed >> 6) & 3) != 0))
                draw_hc_wall_vines_vertical(r, x1, y0, y1, nx, ny, false, G);
        }
    }

    // PASS 4: Base Boulders & Scree along Cliff Footings (Cấp 2+)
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

            bool left_floor   = is_floor_cell(grid, maze_dim, nx - 1, ny);
            bool right_floor  = is_floor_cell(grid, maze_dim, nx + 1, ny);
            bool top_floor    = is_floor_cell(grid, maze_dim, nx, ny - 1);
            bool bottom_floor = is_floor_cell(grid, maze_dim, nx, ny + 1);

            if (!left_floor && !right_floor && !top_floor && !bottom_floor)
                continue;

            uint64_t seed = rr_get_hash(((uint64_t)(uint32_t)nx << 32) | (uint32_t)ny ^ 0x9955);
            float x0 = nx * G;
            float y0 = ny * G;
            float x1 = x0 + G;
            float y1 = y0 + G;

            if (top_floor)
            {
                float bx = x0 + G * 0.25f + ((seed >> 4) & 15) * (G * 0.03f);
                float by = y0 - rr_hc_wall_bump_h(nx, ny, bx, G) + 8.0f;
                draw_hc_boulder_fast(r, bx, by, 14.0f, 10.0f, 0.4f, COLOR_HC_ROCK_BASE);
            }
            if (bottom_floor)
            {
                float bx = x0 + G * 0.65f + ((seed >> 8) & 15) * (G * 0.02f);
                float by = y1 + rr_hc_wall_bump_h(nx, ny + 1, bx, G) - 8.0f;
                draw_hc_boulder_fast(r, bx, by, 16.0f, 11.0f, -0.3f, COLOR_HC_ROCK_LIGHT);
            }
        }
    }

    // PASS 5: Prehistoric Clifftop Trees (Cấp 3+)
    if (lvl >= 3)
    {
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

                uint64_t tseed = rr_get_hash(((uint64_t)(uint32_t)nx << 32) | (uint32_t)ny ^ 0x77aa);
                // Random xem ô nào có cây hoặc không có cây (~45% số ô vách đá)
                if ((tseed % 100) >= 45)
                    continue;

                float x0 = nx * G;
                float y0 = ny * G;

                // Đặt ở bất kì vị trí nào trong ô tường (0.05*G đến 0.95*G)
                float rx = (float)((tseed >> 16) & 255) / 255.0f;
                float ry = (float)((tseed >> 24) & 255) / 255.0f;
                float tx = x0 + (0.05f + rx * 0.90f) * G;
                float ty = y0 + (0.05f + ry * 0.90f) * G;
                float trot = (float)((tseed >> 8) & 0xff) * 0.0245f;

                // Kích thước tăng 2.5 lần cơ bản (base 40.0f * 2.5 = 100.0f), sau đó random thêm từ x1.5 đến x2.2
                float rand_mul = 1.50f + ((float)((tseed >> 12) & 255) / 255.0f) * 0.70f;
                float tscale = (40.0f * 2.5f) * rand_mul; // 150.0f đến 220.0f

                uint32_t tree_type = (uint32_t)((tseed >> 4) % 6);
                switch (tree_type)
                {
                    case 0:
                        // Cây 1: Prehistoric Fern (Dương xỉ 3 nhánh - đúng mẫu trái)
                        draw_hc_clifftop_fern_fast(r, tx, ty, tscale * 0.95f, trot);
                        break;
                    case 1:
                        // Cây 2: Prehistoric Fern Ancient (Đại thụ dương xỉ cổ đại - đúng mẫu phải)
                        draw_hc_clifftop_ancient_fern_fast(r, tx, ty, tscale * 1.05f, trot);
                        break;
                    case 2:
                        // Cây 3: Prehistoric Star Cycad (Tuế tiền sử 5 cánh sao)
                        draw_hc_clifftop_star_cycad_fast(r, tx, ty, tscale * 0.95f, trot);
                        break;
                    case 3:
                        // Cây 4: Prehistoric Sprawling Canopy Tree (Đại thụ thân gỗ phân nhánh tán rộng)
                        draw_hc_clifftop_canopy_tree_fast(r, tx, ty, tscale * 1.05f, trot);
                        break;
                    case 4:
                        // Cây 5: Prehistoric Calamites (Cây mộc tặc cổ đại 2 vòng lá tỏa tia)
                        draw_hc_clifftop_calamites_fast(r, tx, ty, tscale * 1.00f, trot);
                        break;
                    case 5:
                    default:
                        // Cây 6: Prehistoric Amber Cone Cycad (Cây tuế nón hổ phách 4 nhánh thập tự)
                        draw_hc_clifftop_amber_cycad_fast(r, tx, ty, tscale * 0.95f, trot);
                        break;
                }

                // Cây phụ (companion shrub) ở ~30% số ô có cây - tải trong tầm gần/vừa
                if (dist <= load_dist_companion && (((tseed >> 6) % 100) < 30))
                {
                    float rx2 = 1.0f - rx;
                    float ry2 = 1.0f - ry;
                    float cx2 = x0 + (0.15f + rx2 * 0.70f) * G;
                    float cy2 = y0 + (0.15f + ry2 * 0.70f) * G;
                    float rot2 = trot + 1.8f;
                    float sc2 = (40.0f * 1.6f) * (1.1f + ((float)((tseed >> 18) & 63) / 63.0f) * 0.4f);
                    uint32_t ctype = (uint32_t)((tseed >> 10) % 3);
                    if (ctype == 0)
                        draw_hc_clifftop_fern_fast(r, cx2, cy2, sc2, rot2);
                    else if (ctype == 1)
                        draw_hc_clifftop_star_cycad_fast(r, cx2, cy2, sc2, rot2);
                    else
                        draw_hc_clifftop_amber_cycad_fast(r, cx2, cy2, sc2, rot2);
                }
            }
        }
    }

    // PASS 3B: Interior Creeping Plateau Vines across cliff surface (Cấp 4 Ultra: Bụi dây leo gai to gấp 5 lần)
    if (lvl >= 4)
    {
        for (int32_t ny = ny0; ny < ny1; ++ny)
        {
            for (int32_t nx = nx0; nx < nx1; ++nx)
            {
                if (!is_wall_cell(grid, maze_dim, nx, ny))
                    continue;

                float cell_cx = nx * G + G * 0.5f;
                float cell_cy = ny * G + G * 0.5f;
                float dist = rr_fast_dist(cell_cx, cell_cy, cam_x, cam_y);
                if (dist <= 4000.0f)
                    draw_hc_plateau_creeping_vines(r, (float)nx * G, (float)ny * G, G, nx, ny);
            }
        }
    }
}

// -------------------------------------------------------------
// PREHISTORIC HELL CREEK BACKGROUND
// ZERO SỌC (Single continuous base fill) & ZERO LAG AT HIGH FOV
// Màu nâu sáng ấm áp ("nâu sáng thay vì đen quá")
// -------------------------------------------------------------
void render_hellcreek_prehistoric_background(struct rr_renderer *r,
                                             double leftX, double topY,
                                             double rightX, double bottomY,
                                             uint8_t detail_level)
{
    uint8_t lvl = detail_level;
    if (lvl < 1) lvl = 1;
    if (lvl > 4) lvl = 4;

    // 1. Expansive continuous warm light-brown soil base (ZERO seams, ZERO stripes / sọc!)
    rr_renderer_set_fill(r, COLOR_HC_GROUND_BASE);
    rr_renderer_fill_rect(r, leftX - 150.0, topY - 150.0,
                          (rightX - leftX) + 300.0, (bottomY - topY) + 300.0);

    // 2. Prehistoric Floodplain Silt & Sediment Waves (Continuous in world space, the subtle ground strata bands / vân nền!)
    // Luôn hiển thị kể cả ở Cấp 1 Low ("vẫn có mấy cái vân chỉ ko có chi tiết nào trên backgroud")
    const float SEDIMENT_PERIOD = 950.0f;
    const float SEDIMENT_THICKNESS = 360.0f;
    const float SLANT = 0.32f;
    // Tối ưu khi FOV cao / zoom xa: tăng bước x_step để giảm một nửa số phép tính lượng giác mà đường nét vẫn mượt mà
    float w = (float)(rightX - leftX);
    float X_STEP = (w > 6000.0f) ? 360.0f : ((w > 3000.0f) ? 240.0f : 120.0f);
    if (lvl <= 1)
        X_STEP *= 1.5f;

    int32_t min_k = (int32_t)floor((topY - SLANT * rightX - 450.0) / SEDIMENT_PERIOD) - 1;
    int32_t max_k = (int32_t)ceil((bottomY - SLANT * leftX + 450.0) / SEDIMENT_PERIOD) + 1;

    float x_start = floorf((float)(leftX - 220.0) / X_STEP) * X_STEP;
    float x_end   = ceilf((float)(rightX + 220.0) / X_STEP) * X_STEP;
    int count = (int)((x_end - x_start) / X_STEP) + 1;
    if (count > 128) count = 128;

    for (int32_t k = min_k; k <= max_k; ++k)
    {
        float base_y = (float)k * SEDIMENT_PERIOD;

        // Rich organic alluvial silt band in warm prehistoric tones
        rr_renderer_set_fill(r, (k % 2 == 0) ? COLOR_HC_GROUND_MUD : COLOR_HC_GROUND_EARTH);
        rr_renderer_begin_path(r);

        for (int i = 0; i < count; ++i)
        {
            float x = x_start + (float)i * X_STEP;
            float crest = base_y + SLANT * x +
                          110.0f * sinf(x * 0.0013f + (float)k * 2.3f) +
                          40.0f * cosf(x * 0.0029f + (float)k * 0.8f);
            if (i == 0) rr_renderer_move_to(r, x, crest);
            else rr_renderer_line_to(r, x, crest);
        }

        for (int i = count - 1; i >= 0; --i)
        {
            float x = x_start + (float)i * X_STEP;
            float crest = base_y + SLANT * x +
                          110.0f * sinf(x * 0.0013f + (float)k * 2.3f) +
                          40.0f * cosf(x * 0.0029f + (float)k * 0.8f);
            rr_renderer_line_to(r, x, crest + SEDIMENT_THICKNESS);
        }

        rr_renderer_close_path(r);
        rr_renderer_fill(r);
    }

    // Cấp 1 (Low): Ẩn toàn bộ chi tiết scatter trên background ("chỉ ko có chi tiết nào trên backgroud")
    if (lvl <= 1)
        return;

    // 3. Prehistoric Ancient Details: Footprints, Boulders, Ground Vines, Ferns & Mud Cracks
    // Fixed static grid (CELL = 460.0f) - ALWAYS stays in one static state at ANY zoom / FOV!
    const float CELL = 460.0f;

    int32_t cx0 = (int32_t)floor((leftX - 80.0) / CELL);
    int32_t cy0 = (int32_t)floor((topY - 80.0) / CELL);
    int32_t cx1 = (int32_t)ceil((rightX + 80.0) / CELL);
    int32_t cy1 = (int32_t)ceil((bottomY + 80.0) / CELL);

    float cam_x = (float)(leftX + rightX) * 0.5f;
    float cam_y = (float)(topY + bottomY) * 0.5f;
    float load_dist_bg = (lvl >= 4) ? 7500.0f : ((lvl == 3) ? 5000.0f : 3500.0f);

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
            if (dist > load_dist_bg && type != 1 && type != 4)
                continue;
            // Cấp 2 (Med): Chỉ có đá tảng (1) và mảng nứt bùn (4)
            if (lvl == 2 && type != 1 && type != 4)
                continue;
            // Cấp 3 (High): Thêm vết chân khủng long (0) và hóa thạch xương (5) (chưa có dây leo & dương xỉ đất)
            if (lvl == 3 && (type == 2 || type == 3))
                continue;
            // Cấp 4 (Ultra): Hiển thị tất cả bao gồm dây leo bò mặt đất (2) & dương xỉ mặt đất (3)

            switch (type)
            {
            case 0:
            {
                // Prehistoric Giant Dinosaur Footprint ("Vết chân khủng long khổng lồ")
                float fp_ang = (float)((h >> 16) & 0xff) * 0.0245f;
                float fp_sc = 1.0f + (float)((h >> 24) & 7) * 0.06f;
                draw_hc_dinosaur_footprint_fast(r, bx, by, fp_ang, fp_sc);

                // Occasional follow-up stride footprint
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
                // Prehistoric Riverbed Boulders ("có đá")
                float rw = 16.0f + (float)((h >> 16) & 0x17);
                float rh = 11.0f + (float)((h >> 21) & 0xf);
                float ra = (float)((h >> 26) & 0xff) * 0.0245f;
                uint32_t col = (h & 1) ? COLOR_HC_ROCK_BASE : COLOR_HC_ROCK_LIGHT;
                draw_hc_boulder_fast(r, bx, by, rw, rh, ra, col);

                // Small companion pebble
                float px2 = bx + 22.0f;
                float py2 = by + 14.0f;
                draw_hc_boulder_fast(r, px2, py2, rw * 0.55f, rh * 0.55f, ra + 0.8f, COLOR_HC_ROCK_MUDDY);
                break;
            }
            case 2:
            {
                // Prehistoric Creeping Ground Vines ("có dây leo")
                float vx1 = bx + 95.0f + (float)((h >> 16) & 31) * 3.0f;
                float vy1 = by + 45.0f + (float)((h >> 21) & 31) * 3.0f;
                draw_hc_ground_vine_fast(r, bx, by, vx1, vy1, h);
                break;
            }
            case 3:
            {
                // Prehistoric Ground Fern / Cycad Bush ("bụi dương xỉ cổ đại")
                float fr_ang = (float)((h >> 16) & 0xff) * 0.0245f;
                float fr_sz = 26.0f + (float)((h >> 24) & 7) * 2.0f;
                draw_hc_ground_fern_fast(r, bx, by, fr_ang, fr_sz);
                break;
            }
            case 4:
            {
                // Prehistoric Alluvial Mud Crack Patch ("khe nứt bùn nung trầm tích")
                float mrx = 35.0f + (float)((h >> 16) & 15) * 2.0f;
                float mry = 22.0f + (float)((h >> 20) & 15) * 1.5f;
                draw_hc_mud_patch_fast(r, bx, by, mrx, mry, h);
                break;
            }
            case 5:
            {
                // Prehistoric Dinosaur Bones & Fossils Scattered in Sediment ("hóa thạch rải rác trên nền đất")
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
