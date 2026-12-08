#include <Client/Renderer/RenderDesertWall.h>
#include <Client/Renderer/RenderHellCreekWall.h>
#include <Client/Renderer/Renderer.h>
#include <Shared/DesertWall.h>
#include <Shared/Crypto.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// Triassic (Kỷ Trias) - Ancient Red Sandstone & Terracotta Ironstone
#define COLOR_TRIAS_FILL       0xffb85d3f // Warm oxidized red sandstone #b85d3f
#define COLOR_TRIAS_STROKE     0xff7c341e // Deep ironstone contour #7c341e
#define COLOR_TRIAS_PEBBLE1    0xffd97d5b // Weathered sandstone nodule #d97d5b
#define COLOR_TRIAS_PEBBLE2    0xff7c341e // Deep iron oxide nodule #7c341e
#define COLOR_SHADOW           0xff000000 // Deep shadow #000000

// Trias palette requested by user:
#define COLOR_TRIAS_GROUND        0xffB96F46 // GROUND #B96F46
#define COLOR_TRIAS_DARK_GROUND   0xff7E4935 // DARK GROUND #7E4935
#define COLOR_TRIAS_SAND          0xffD2AA67 // SAND #D2AA67
#define COLOR_TRIAS_ROCK          0xff716052 // ROCK #716052
#define COLOR_TRIAS_RED_ROCK      0xff9E4938 // RED ROCK #9E4938
#define COLOR_TRIAS_PLANTS        0xff53633A // PLANTS #53633A
#define COLOR_TRIAS_DARK_PLANTS   0xff35452D // DARK PLANTS #35452D
#define COLOR_TRIAS_DRY_GRASS     0xff8A8C4A // DRY GRASS #8A8C4A


// Prehistoric Flora Palette for Map Trias (Fern, Cycad & Conifer Mẫu 2)
#define COLOR_TRIAS_LEAF_BORDER       0xff2C6212 // #2C6212 Viền xanh sẫm
#define COLOR_TRIAS_LEAF_FILL         0xff397B19 // #397B19 Ruột xanh tươi
#define COLOR_TRIAS_LEAF_BORDER_UPPER 0xff347216 // #347216
#define COLOR_TRIAS_LEAF_FILL_UPPER   0xff43901E // #43901E

#define COLOR_TRIAS_CONIFER_BORDER    0xff193E12 // #193E12 Viền thông sẫm
#define COLOR_TRIAS_CONIFER_BASE      0xff265C1C // #265C1C Xanh thông cổ đại
#define COLOR_TRIAS_CONIFER_MID       0xff378026 // #378026 Tầng thông giữa
#define COLOR_TRIAS_CONIFER_LIGHT     0xff489B30 // #489B30 Ngọn thông sáng
#define COLOR_TRIAS_PINECONE_BASE     0xff874620 // #874620 Nón thông nâu hổ phách
#define COLOR_TRIAS_PINECONE_SCALE    0xffEBA555 // #EBA555 Vảy nón thông

#define COLOR_TRIAS_WOOD_FILL         0xff4C270B // #4C270B Thân gỗ
#define COLOR_TRIAS_WOOD_BORDER       0xff2D1806 // #2D1806 Viền gỗ
#define COLOR_TRIAS_AMBER_CONE        0xffE6A040 // #E6A040 Nón hạt hổ phách cây tuế
#define COLOR_TRIAS_AMBER_BORDER      0xff824614 // #824614

// 4 Trias Wall Features Palette - Extra Lightened & Harmonized with Wall #B85D3F and #D57957
#define COLOR_TRIAS_CREVICE_BASE      0xffa8563a // Warm soft sandstone crevice #A8563A (nhạt & dịu, gần màu tường #B85D3F)
#define COLOR_TRIAS_CREVICE_INNER     0xff94472f // Soft inner cavity depth #94472F
#define COLOR_TRIAS_BOLD_BORDER       0xff763824 // Warm ironstone border #763824 (nhạt & ấm, không đen đậm, ăn khớp nét vẽ)

// Petrified Wood (Tông ngọc sa thạch ấm sáng)
#define COLOR_TRIAS_WOOD_BARK         0xffb05e3e // #B05E3E Vỏ gỗ sa thạch phong hóa sáng
#define COLOR_TRIAS_WOOD_BARK_LIGHT   0xffcc7650 // #CC7650 Thớ vỏ sáng
#define COLOR_TRIAS_WOOD_BARK_DARK    0xff8c4028 // #8C4028 Rãnh vỏ dịu
#define COLOR_TRIAS_WOOD_JASPER       0xffdd7e54 // #DD7E54 Ngọc Jasper đỏ sa thạch nhạt
#define COLOR_TRIAS_WOOD_CARNELIAN    0xfff0a466 // #F0A466 Ngọc Carnelian cam ấm dịu
#define COLOR_TRIAS_WOOD_AMBER        0xfff8cf88 // #F8CF88 Vàng hổ phách sáng
#define COLOR_TRIAS_WOOD_QUARTZ       0xfffffaf0 // #FFFAF0 Thạch anh sáng ngà
#define COLOR_TRIAS_WOOD_GEODE_DEEP   0xff7e3a26 // #7E3A26 Lòng hốc rỗng sâu dịu
#define COLOR_TRIAS_WOOD_VIOLET       0xffdec4d8 // #DEC4D8 Tinh thể thạch anh tím khói sáng

// Fossil Bone (Coelophysis Skull)
#define COLOR_TRIAS_BONE_IVORY        0xfffaf6ec // #FAF6EC Xương ngà sáng ấm
#define COLOR_TRIAS_BONE_SHADE        0xffe2cbb2 // #E2CBB2 Bóng xương màu cát dịu
#define COLOR_TRIAS_BONE_BORDER       0xff763824 // #763824 Viền xương ấm

// Footprints (Redesigned with Fleshy Jointed Pads)
#define COLOR_TRIAS_TRACK_RIM         0xfff3e2be // #F3E2BE Gờ cát sa mạc nén đùn sáng
#define COLOR_TRIAS_TRACK_BASE        0xff984a32 // #984A32 Lòng vết chân nén dịu
#define COLOR_TRIAS_TRACK_PAD         0xffb56244 // #B56244 Đệm thịt ngón chân dày dặn
#define COLOR_TRIAS_TRACK_CLAW        0xff743220 // #743220 Móng vuốt cắm sâu vừa phải

// Fossil Burrows (Camborygma)
#define COLOR_TRIAS_BURROW_WALL       0xffeeb98c // #EEB98C Vỏ khoáng hóa đất nung sáng
#define COLOR_TRIAS_BURROW_CORE       0xffa45438 // #A45438 Lõi trầm tích vừa phải
#define COLOR_TRIAS_BURROW_PIT        0xff783624 // #783624 Lỗ phễu hang sâu vừa phải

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

static void draw_pebble(struct rr_renderer *r, float cx, float cy, float rx, float ry, float angle, uint32_t color)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);
    rr_renderer_set_fill(r, color);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 0, rx, ry);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// HELPER: HỐC ĐÁ NHĂN NHÚM (WRINKLED CREVICE) THEO VÁCH SA THẠCH
// -------------------------------------------------------------
static void draw_trias_wrinkled_crevice(struct rr_renderer *r, float cx, float cy, float rx, float ry, float scale, uint64_t seed)
{
    float sc = scale;
    float seed_f = (float)(seed & 0xff) * 0.05f;
    const int num_pts = 16;
    float outer_x[16], outer_y[16];
    float inner_x[16], inner_y[16];

    for (int i = 0; i < num_pts; ++i)
    {
        float ang = ((float)i / (float)num_pts) * 2.0f * (float)M_PI;
        float w1 = 0.14f * sinf(ang * 5.0f + seed_f);
        float w2 = 0.08f * cosf(ang * 7.0f + seed_f * 1.5f);
        float r_mult = 1.0f + w1 + w2;

        outer_x[i] = cx + cosf(ang) * rx * sc * r_mult;
        outer_y[i] = cy + sinf(ang) * ry * sc * r_mult;

        float r_inner = r_mult * 0.80f;
        inner_x[i] = cx + cosf(ang) * rx * sc * r_inner;
        inner_y[i] = cy + sinf(ang) * ry * sc * r_inner;
    }

    // Outer crevice polygon
    rr_renderer_set_fill(r, COLOR_TRIAS_CREVICE_BASE);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 4.0f * sc);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, outer_x[0], outer_y[0]);
    for (int i = 1; i < num_pts; ++i)
        rr_renderer_line_to(r, outer_x[i], outer_y[i]);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Inner cavity zone
    rr_renderer_set_fill(r, COLOR_TRIAS_CREVICE_INNER);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, inner_x[0], inner_y[0]);
    for (int i = 1; i < num_pts; ++i)
        rr_renderer_line_to(r, inner_x[i], inner_y[i]);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // Strata cracks across crevice
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 2.0f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, cx - rx * sc * 0.60f, cy - ry * sc * 0.25f);
    rr_renderer_line_to(r, cx + rx * sc * 0.60f, cy - ry * sc * 0.20f);
    rr_renderer_move_to(r, cx - rx * sc * 0.50f, cy + ry * sc * 0.30f);
    rr_renderer_line_to(r, cx + rx * sc * 0.55f, cy + ry * sc * 0.35f);
    rr_renderer_stroke(r);
}

// -------------------------------------------------------------
// 5 KIỂU PETRIFIED WOOD BÈ NGANG MẬP MẠP (GIRTH/THICKNESS)
// -------------------------------------------------------------

// Kiểu 1: Thân Gỗ Gãy Đoạn 3D (Đường kính to bự, mặt cắt tròn ngọc khổng lồ)
static void draw_trias_pw_style1(struct rr_renderer *r, float scale)
{
    float sc = scale;
    draw_trias_wrinkled_crevice(r, 0, 0, 56.0f, 38.0f, sc, 0x15);

    // Thân cây trụ nằm ngang dày cộp
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_BARK);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 3.5f * sc);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -15.0f * sc, -20.0f * sc);
    rr_renderer_line_to(r,  18.0f * sc, -21.0f * sc);
    rr_renderer_line_to(r,  42.0f * sc, -14.0f * sc);
    rr_renderer_line_to(r,  48.0f * sc,  -3.0f * sc);
    rr_renderer_line_to(r,  44.0f * sc,  12.0f * sc);
    rr_renderer_line_to(r,  16.0f * sc,  21.0f * sc);
    rr_renderer_line_to(r, -15.0f * sc,  20.0f * sc);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Thớ vỏ cây sáng
    rr_renderer_set_stroke(r, COLOR_TRIAS_WOOD_BARK_LIGHT);
    rr_renderer_set_line_width(r, 2.2f * sc);
    for (int i = -1; i <= 1; ++i)
    {
        float yoff = (float)i * 11.0f * sc;
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -12.0f * sc, yoff);
        rr_renderer_line_to(r,  38.0f * sc, yoff + 1.5f * sc);
        rr_renderer_stroke(r);
    }

    // Vết nứt phân đốt ngang thân
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 3.0f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 17.0f * sc, -21.0f * sc);
    rr_renderer_line_to(r, 14.0f * sc,  21.0f * sc);
    rr_renderer_stroke(r);

    // Mặt gãy ngọc 2.5D tròn to ở bên trái
    float fx = -22.0f * sc;
    float fy = 0.0f;

    // Vành vỏ sần sùi mặt cắt
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_BARK_DARK);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 3.2f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, fx, fy, 25.0f * sc, 22.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Vòng Jasper đỏ
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_JASPER);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, fx, fy, 19.5f * sc, 17.0f * sc);
    rr_renderer_fill(r);

    // Vòng Carnelian cam
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_CARNELIAN);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, fx, fy, 14.0f * sc, 12.0f * sc);
    rr_renderer_fill(r);

    // Vòng hổ phách vàng
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_AMBER);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, fx, fy, 9.0f * sc, 7.5f * sc);
    rr_renderer_fill(r);

    // Lõi thạch anh sáng ngà
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_QUARTZ);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.6f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, fx, fy, 5.0f * sc, 4.2f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Vết nứt tỏa tia
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.6f * sc);
    const float fangs[4] = {-0.5f, 0.7f, 2.2f, 3.8f};
    for (int k = 0; k < 4; ++k)
    {
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, fx + cosf(fangs[k]) * 4.0f * sc, fy + sinf(fangs[k]) * 3.5f * sc);
        rr_renderer_line_to(r, fx + cosf(fangs[k]) * 20.0f * sc, fy + sinf(fangs[k]) * 17.5f * sc);
        rr_renderer_stroke(r);
    }
}

// Kiểu 2: Thân Chẻ Toạc (Bè ngang vững chãi, khe nứt toác rộng mở)
static void draw_trias_pw_style2(struct rr_renderer *r, float scale)
{
    float sc = scale;
    draw_trias_wrinkled_crevice(r, 0, 0, 54.0f, 36.0f, sc, 0x31);

    // Thân gỗ bè ngang dày cộp
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_BARK);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 3.5f * sc);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -44.0f * sc,  -3.0f * sc);
    rr_renderer_line_to(r, -38.0f * sc, -18.0f * sc);
    rr_renderer_line_to(r, -15.0f * sc, -21.0f * sc);
    rr_renderer_line_to(r,  10.0f * sc, -19.0f * sc);
    rr_renderer_line_to(r,  33.0f * sc, -20.0f * sc);
    rr_renderer_line_to(r,  45.0f * sc,  -4.0f * sc);
    rr_renderer_line_to(r,  39.0f * sc,  11.0f * sc);
    rr_renderer_line_to(r,  43.0f * sc,  19.0f * sc);
    rr_renderer_line_to(r,  22.0f * sc,  21.0f * sc);
    rr_renderer_line_to(r,  -8.0f * sc,  20.0f * sc);
    rr_renderer_line_to(r, -30.0f * sc,  21.0f * sc);
    rr_renderer_line_to(r, -39.0f * sc,  11.0f * sc);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Khe nứt toác ngọc Jasper mở rộng
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_JASPER);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 2.2f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -35.0f * sc, -2.0f * sc);
    rr_renderer_line_to(r, -25.0f * sc, -9.0f * sc);
    rr_renderer_line_to(r,  -9.0f * sc, -4.0f * sc);
    rr_renderer_line_to(r,   6.0f * sc, -10.0f * sc);
    rr_renderer_line_to(r,  23.0f * sc, -5.0f * sc);
    rr_renderer_line_to(r,  35.0f * sc,  1.0f * sc);
    rr_renderer_line_to(r,  24.0f * sc,  9.0f * sc);
    rr_renderer_line_to(r,   9.0f * sc,  5.0f * sc);
    rr_renderer_line_to(r,  -6.0f * sc, 11.0f * sc);
    rr_renderer_line_to(r, -23.0f * sc,  6.0f * sc);
    rr_renderer_line_to(r, -31.0f * sc,  5.0f * sc);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Lõi Carnelian cam ấm dịu
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_CARNELIAN);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -28.0f * sc, -1.5f * sc);
    rr_renderer_line_to(r, -18.0f * sc, -5.5f * sc);
    rr_renderer_line_to(r,  -5.0f * sc, -2.0f * sc);
    rr_renderer_line_to(r,   8.0f * sc, -6.0f * sc);
    rr_renderer_line_to(r,  20.0f * sc, -2.0f * sc);
    rr_renderer_line_to(r,  28.0f * sc,  1.0f * sc);
    rr_renderer_line_to(r,  18.0f * sc,  5.0f * sc);
    rr_renderer_line_to(r,   6.0f * sc,  3.0f * sc);
    rr_renderer_line_to(r,  -5.0f * sc,  6.5f * sc);
    rr_renderer_line_to(r, -18.0f * sc,  3.5f * sc);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // Tinh thể thạch anh sáng
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_QUARTZ);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -19.0f * sc, -1.5f * sc, 6.0f * sc, 3.5f * sc);
    rr_renderer_ellipse(r,   0.0f * sc,  0.0f * sc, 7.0f * sc, 4.0f * sc);
    rr_renderer_ellipse(r,  19.0f * sc,  0.0f * sc, 6.5f * sc, 3.8f * sc);
    rr_renderer_fill(r);
}

// Kiểu 3: Đĩa Thớt Ngọc 'Cookie' Arizona (Bè ngang, tròn đầy)
static void draw_trias_pw_style3(struct rr_renderer *r, float scale)
{
    float sc = scale;
    draw_trias_wrinkled_crevice(r, 0, 0, 52.0f, 40.0f, sc, 0x43);

    // Vỏ cây sần sùi tròn mập mạp
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_BARK);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 3.5f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 0, 42.0f * sc, 32.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Vòng Jasper đỏ
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_JASPER);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -2.0f * sc, 1.5f * sc, 34.0f * sc, 25.5f * sc);
    rr_renderer_fill(r);

    // Vòng Carnelian cam
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_CARNELIAN);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -3.0f * sc, 2.0f * sc, 26.0f * sc, 19.5f * sc);
    rr_renderer_fill(r);

    // Vòng hổ phách
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_AMBER);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -4.0f * sc, 2.5f * sc, 18.0f * sc, 13.5f * sc);
    rr_renderer_fill(r);

    // Lõi thạch anh sáng ngà
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_QUARTZ);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.8f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -4.5f * sc, 2.5f * sc, 8.5f * sc, 6.5f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Vết nứt tỏa tia
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.8f * sc);
    const float cangs[4] = {0.4f, 1.5f, 2.8f, 4.2f};
    for (int k = 0; k < 4; ++k)
    {
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cosf(cangs[k]) * 7.0f * sc, sinf(cangs[k]) * 5.5f * sc);
        rr_renderer_line_to(r, cosf(cangs[k]) * 36.0f * sc, sinf(cangs[k]) * 27.5f * sc);
        rr_renderer_stroke(r);
    }
}

// Kiểu 5: Gốc Cây Cổ Sinh Nhánh Gãy (Gốc To Bự, Bè Ngang Vững Chắc)
static void draw_trias_pw_style5(struct rr_renderer *r, float scale)
{
    float sc = scale;
    draw_trias_wrinkled_crevice(r, 0, 0, 54.0f, 38.0f, sc, 0x55);

    // Gốc cây to bự bè ngang
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_BARK);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 3.5f * sc);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -38.0f * sc,  -7.0f * sc);
    rr_renderer_line_to(r, -33.0f * sc, -21.0f * sc);
    rr_renderer_line_to(r,  -9.0f * sc, -20.0f * sc);
    rr_renderer_line_to(r,  11.0f * sc, -24.0f * sc);
    rr_renderer_line_to(r,  26.0f * sc, -22.0f * sc);
    rr_renderer_line_to(r,  29.0f * sc, -14.0f * sc);
    rr_renderer_line_to(r,  17.0f * sc,  -7.0f * sc);
    rr_renderer_line_to(r,  39.0f * sc,   7.0f * sc);
    rr_renderer_line_to(r,  46.0f * sc,  18.0f * sc);
    rr_renderer_line_to(r,  34.0f * sc,  23.0f * sc);
    rr_renderer_line_to(r,  14.0f * sc,  19.0f * sc);
    rr_renderer_line_to(r, -12.0f * sc,  22.0f * sc);
    rr_renderer_line_to(r, -35.0f * sc,  15.0f * sc);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Thớ vỏ xoắn
    rr_renderer_set_stroke(r, COLOR_TRIAS_WOOD_BARK_LIGHT);
    rr_renderer_set_line_width(r, 2.0f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -28.0f * sc, -9.0f * sc);
    rr_renderer_line_to(r,   5.0f * sc, -9.0f * sc);
    rr_renderer_move_to(r, -30.0f * sc,  3.0f * sc);
    rr_renderer_line_to(r,  10.0f * sc,  3.0f * sc);
    rr_renderer_stroke(r);

    // Mắt ngọc cắt ngang nhánh trên
    float tb_x = 21.0f * sc, tb_y = -19.0f * sc;
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_CARNELIAN);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.8f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, tb_x, tb_y, 8.0f * sc, 6.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_QUARTZ);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, tb_x, tb_y, 4.0f * sc, 3.0f * sc);
    rr_renderer_fill(r);

    // Mắt ngọc cắt ngang nhánh dưới
    float bb_x = 40.0f * sc, bb_y = 17.0f * sc;
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_JASPER);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.8f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, bb_x, bb_y, 8.5f * sc, 6.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_AMBER);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, bb_x, bb_y, 4.5f * sc, 3.0f * sc);
    rr_renderer_fill(r);

    // Mấu ngọc xoắn lớn thân chính
    float mk_x = -13.0f * sc, mk_y = 0.0f;
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_JASPER);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 2.0f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, mk_x, mk_y, 19.0f * sc, 12.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_CARNELIAN);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, mk_x, mk_y, 13.0f * sc, 8.0f * sc);
    rr_renderer_fill(r);

    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_QUARTZ);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, mk_x, mk_y, 7.5f * sc, 4.5f * sc);
    rr_renderer_fill(r);
}

// Hàm điều phối 5 kiểu Petrified Wood (40% xuất hiện, chia đều 5 kiểu)
static void draw_trias_petrified_wood(struct rr_renderer *r, float cx, float cy, float scale, float angle, uint64_t seed)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);

    float fsc = scale * 1.35f; // Kích thước to lớn mập mạp bề thế
    uint32_t wood_style = (uint32_t)((seed >> 20) % 4);

    switch (wood_style)
    {
        case 0:  draw_trias_pw_style1(r, fsc); break;
        case 1:  draw_trias_pw_style2(r, fsc); break;
        case 2:  draw_trias_pw_style3(r, fsc); break;
        case 3:
        default: draw_trias_pw_style5(r, fsc); break;
    }

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// 2. FOSSIL BONE (25% - SỌ KHỦNG LONG COELOPHYSIS NGÀ SÁNG ẤM)
// -------------------------------------------------------------
static void draw_trias_fossil_bone(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);

    float sc = scale * 1.35f;
    draw_trias_wrinkled_crevice(r, 0, 0, 58.0f, 26.0f, sc, 0x47);

    // Coelophysis fossil skull polygon
    rr_renderer_set_fill(r, COLOR_TRIAS_BONE_IVORY);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 3.2f * sc);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -38.0f * sc,  -2.0f * sc);
    rr_renderer_line_to(r, -28.0f * sc,  -7.0f * sc);
    rr_renderer_line_to(r,  -8.0f * sc, -10.0f * sc);
    rr_renderer_line_to(r,  26.0f * sc, -11.0f * sc);
    rr_renderer_line_to(r,  38.0f * sc,  -4.0f * sc);
    rr_renderer_line_to(r,  30.0f * sc,   4.0f * sc);
    rr_renderer_line_to(r,  10.0f * sc,   7.0f * sc);
    rr_renderer_line_to(r, -14.0f * sc,   8.0f * sc);
    rr_renderer_line_to(r, -30.0f * sc,   5.0f * sc);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Hốc mắt lớn (Orbit)
    rr_renderer_set_fill(r, COLOR_TRIAS_CREVICE_INNER);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.6f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 14.0f * sc, -4.0f * sc, 6.0f * sc, 4.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Hốc trước mắt (Antorbital fenestra)
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -5.0f * sc, -3.0f * sc, 7.5f * sc, 3.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Hốc mũi (Naris)
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -23.0f * sc, -1.5f * sc, 4.5f * sc, 2.2f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // 5 răng nhọn sắc bén của Coelophysis
    rr_renderer_set_fill(r, COLOR_TRIAS_BONE_IVORY);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.2f * sc);
    for (int t = 0; t < 5; ++t)
    {
        float tx = -28.0f * sc + (float)t * 5.8f * sc;
        float ty = 4.5f * sc;
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, tx - 1.8f * sc, ty);
        rr_renderer_line_to(r, tx + 1.8f * sc, ty);
        rr_renderer_line_to(r, tx, ty + 4.8f * sc);
        rr_renderer_close_path(r);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);
    }

    // Các xương sườn cong phía sau sọ
    rr_renderer_set_stroke(r, COLOR_TRIAS_BONE_IVORY);
    rr_renderer_set_line_width(r, 2.6f * sc);
    for (int i = 0; i < 3; ++i)
    {
        float rx = -44.0f * sc - (float)i * 7.5f * sc;
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, rx, -5.0f * sc);
        rr_renderer_quadratic_curve_to(r, rx - 7.0f * sc, 3.0f * sc, rx, 10.0f * sc);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// 3. FOOTPRINTS (20% - DẤU CHÂN KHỦNG LONG THIẾT KẾ MỚI ĐỆM THỊT)
// -------------------------------------------------------------
static void draw_single_trias_footprint(struct rr_renderer *r, float px, float py, float scale, float rot_deg)
{
    float sc = scale;
    float rad = rot_deg * (float)M_PI / 180.0f;
    float c_rot = cosf(rad);
    float s_rot = sinf(rad);

    #define TR_ROT_X(lx, ly) (px + ((lx) * c_rot - (ly) * s_rot) * sc)
    #define TR_ROT_Y(lx, ly) (py + ((lx) * s_rot + (ly) * c_rot) * sc)

    // 1. Gờ bùn đùn xung quanh (Displacement rim) màu vàng cát sa mạc sáng
    rr_renderer_set_fill(r, COLOR_TRIAS_TRACK_RIM);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 2.4f * sc);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, TR_ROT_X(-13.0f,  12.0f), TR_ROT_Y(-13.0f,  12.0f));
    rr_renderer_line_to(r, TR_ROT_X(-16.0f,   3.0f), TR_ROT_Y(-16.0f,   3.0f));
    rr_renderer_line_to(r, TR_ROT_X(-17.0f,  -7.0f), TR_ROT_Y(-17.0f,  -7.0f));
    rr_renderer_line_to(r, TR_ROT_X(-11.0f, -16.0f), TR_ROT_Y(-11.0f, -16.0f));
    rr_renderer_line_to(r, TR_ROT_X( -6.0f, -21.0f), TR_ROT_Y( -6.0f, -21.0f));
    rr_renderer_line_to(r, TR_ROT_X(  0.0f, -28.0f), TR_ROT_Y(  0.0f, -28.0f));
    rr_renderer_line_to(r, TR_ROT_X(  6.0f, -21.0f), TR_ROT_Y(  6.0f, -21.0f));
    rr_renderer_line_to(r, TR_ROT_X( 11.0f, -16.0f), TR_ROT_Y( 11.0f, -16.0f));
    rr_renderer_line_to(r, TR_ROT_X( 17.0f,  -7.0f), TR_ROT_Y( 17.0f,  -7.0f));
    rr_renderer_line_to(r, TR_ROT_X( 16.0f,   3.0f), TR_ROT_Y( 16.0f,   3.0f));
    rr_renderer_line_to(r, TR_ROT_X( 13.0f,  12.0f), TR_ROT_Y( 13.0f,  12.0f));
    rr_renderer_line_to(r, TR_ROT_X(  8.0f,  17.0f), TR_ROT_Y(  8.0f,  17.0f));
    rr_renderer_line_to(r, TR_ROT_X( -1.0f,  18.0f), TR_ROT_Y( -1.0f,  18.0f));
    rr_renderer_line_to(r, TR_ROT_X( -8.0f,  17.0f), TR_ROT_Y( -8.0f,  17.0f));
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // 2. Lòng dấu chân lún dịu
    rr_renderer_set_fill(r, COLOR_TRIAS_TRACK_BASE);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, TR_ROT_X( -9.0f,   9.0f), TR_ROT_Y( -9.0f,   9.0f));
    rr_renderer_line_to(r, TR_ROT_X(-12.0f,   2.0f), TR_ROT_Y(-12.0f,   2.0f));
    rr_renderer_line_to(r, TR_ROT_X(-13.0f,  -5.0f), TR_ROT_Y(-13.0f,  -5.0f));
    rr_renderer_line_to(r, TR_ROT_X( -8.0f, -13.0f), TR_ROT_Y( -8.0f, -13.0f));
    rr_renderer_line_to(r, TR_ROT_X(  0.0f, -24.0f), TR_ROT_Y(  0.0f, -24.0f));
    rr_renderer_line_to(r, TR_ROT_X(  8.0f, -13.0f), TR_ROT_Y(  8.0f, -13.0f));
    rr_renderer_line_to(r, TR_ROT_X( 13.0f,  -5.0f), TR_ROT_Y( 13.0f,  -5.0f));
    rr_renderer_line_to(r, TR_ROT_X( 12.0f,   2.0f), TR_ROT_Y( 12.0f,   2.0f));
    rr_renderer_line_to(r, TR_ROT_X(  9.0f,   9.0f), TR_ROT_Y(  9.0f,   9.0f));
    rr_renderer_line_to(r, TR_ROT_X(  0.0f,  14.0f), TR_ROT_Y(  0.0f,  14.0f));
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // 3. Gót chân sau (Metatarsal Heel Pad)
    rr_renderer_set_fill(r, COLOR_TRIAS_TRACK_PAD);
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 1.3f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, TR_ROT_X(0.0f, 7.0f), TR_ROT_Y(0.0f, 7.0f), 5.5f * sc, 4.5f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // 4. Ngón giữa (Digit III) - 3 đốt đệm thịt + móng vuốt
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, TR_ROT_X(0.0f, -1.0f), TR_ROT_Y(0.0f, -1.0f), 3.2f * sc, 3.8f * sc);
    rr_renderer_ellipse(r, TR_ROT_X(0.0f, -9.0f), TR_ROT_Y(0.0f, -9.0f), 3.0f * sc, 3.5f * sc);
    rr_renderer_ellipse(r, TR_ROT_X(0.0f, -16.0f), TR_ROT_Y(0.0f, -16.0f), 2.6f * sc, 3.2f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Móng vuốt ngón giữa cắm sâu
    rr_renderer_set_fill(r, COLOR_TRIAS_TRACK_CLAW);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, TR_ROT_X(-2.0f, -17.5f), TR_ROT_Y(-2.0f, -17.5f));
    rr_renderer_line_to(r, TR_ROT_X( 2.0f, -17.5f), TR_ROT_Y( 2.0f, -17.5f));
    rr_renderer_line_to(r, TR_ROT_X( 0.0f, -24.5f), TR_ROT_Y( 0.0f, -24.5f));
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // 5. Ngón trái (Digit II) - 2 đốt đệm thịt + móng vuốt
    rr_renderer_set_fill(r, COLOR_TRIAS_TRACK_PAD);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, TR_ROT_X(-6.5f, 1.0f), TR_ROT_Y(-6.5f, 1.0f), 2.8f * sc, 3.2f * sc);
    rr_renderer_ellipse(r, TR_ROT_X(-9.5f, -7.0f), TR_ROT_Y(-9.5f, -7.0f), 2.5f * sc, 3.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    rr_renderer_set_fill(r, COLOR_TRIAS_TRACK_CLAW);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, TR_ROT_X(-8.5f, -9.5f), TR_ROT_Y(-8.5f, -9.5f));
    rr_renderer_line_to(r, TR_ROT_X(-11.5f, -8.0f), TR_ROT_Y(-11.5f, -8.0f));
    rr_renderer_line_to(r, TR_ROT_X(-12.5f, -15.0f), TR_ROT_Y(-12.5f, -15.0f));
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // 6. Ngón phải (Digit IV) - 2-3 đốt đệm thịt + móng vuốt
    rr_renderer_set_fill(r, COLOR_TRIAS_TRACK_PAD);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, TR_ROT_X(6.5f, 1.0f), TR_ROT_Y(6.5f, 1.0f), 2.8f * sc, 3.2f * sc);
    rr_renderer_ellipse(r, TR_ROT_X(9.5f, -7.0f), TR_ROT_Y(9.5f, -7.0f), 2.5f * sc, 3.0f * sc);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    rr_renderer_set_fill(r, COLOR_TRIAS_TRACK_CLAW);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, TR_ROT_X(8.5f, -9.5f), TR_ROT_Y(8.5f, -9.5f));
    rr_renderer_line_to(r, TR_ROT_X(11.5f, -8.0f), TR_ROT_Y(11.5f, -8.0f));
    rr_renderer_line_to(r, TR_ROT_X(12.5f, -15.0f), TR_ROT_Y(12.5f, -15.0f));
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    #undef TR_ROT_X
    #undef TR_ROT_Y
}

static void draw_trias_footprints(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);

    float sc = scale * 1.35f;

    // Chuỗi 3 bước chân khủng long đi so le
    draw_single_trias_footprint(r, -24.0f * sc,   8.0f * sc, sc, -18.0f);
    draw_single_trias_footprint(r,   0.0f * sc,  -6.0f * sc, sc,   8.0f);
    draw_single_trias_footprint(r,  24.0f * sc,   5.0f * sc, sc,  -5.0f);

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// 4. FOSSIL BURROWS (15% - HANG Ổ CỔ SINH CAMBORYGMA UỐN LƯỢN)
// -------------------------------------------------------------
static void draw_trias_fossil_burrows(struct rr_renderer *r, float cx, float cy, float scale, float angle)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);

    float sc = scale * 1.35f;
    draw_trias_wrinkled_crevice(r, 0, 0, 58.0f, 26.0f, sc, 0x25);

    // Ống hang uốn lượn uốn khúc
    const float nodes[5][2] = {
        {-38.0f,  3.0f},
        {-18.0f, -4.5f},
        {  4.0f,  4.0f},
        { 26.0f, -3.0f},
        { 42.0f,  4.5f}
    };

    // Vỏ khoáng hóa đất nung sáng
    rr_renderer_set_stroke(r, COLOR_TRIAS_BURROW_WALL);
    rr_renderer_set_line_width(r, 11.0f * sc);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, nodes[0][0] * sc, nodes[0][1] * sc);
    for (int i = 1; i < 5; ++i)
        rr_renderer_line_to(r, nodes[i][0] * sc, nodes[i][1] * sc);
    rr_renderer_stroke(r);

    // Viền đậm ngăn cách
    rr_renderer_set_stroke(r, COLOR_TRIAS_BOLD_BORDER);
    rr_renderer_set_line_width(r, 8.0f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, nodes[0][0] * sc, nodes[0][1] * sc);
    for (int i = 1; i < 5; ++i)
        rr_renderer_line_to(r, nodes[i][0] * sc, nodes[i][1] * sc);
    rr_renderer_stroke(r);

    // Lõi trầm tích hang vừa phải
    rr_renderer_set_stroke(r, COLOR_TRIAS_BURROW_CORE);
    rr_renderer_set_line_width(r, 5.0f * sc);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, nodes[0][0] * sc, nodes[0][1] * sc);
    for (int i = 1; i < 5; ++i)
        rr_renderer_line_to(r, nodes[i][0] * sc, nodes[i][1] * sc);
    rr_renderer_stroke(r);

    // 4 miệng hốc phễu tự nhiên
    const float pits[4][3] = {
        {-36.0f,  3.0f, 6.0f},
        {-11.0f, -5.0f, 5.2f},
        { 14.0f,  4.0f, 6.2f},
        { 38.0f,  5.0f, 5.5f}
    };

    for (int p = 0; p < 4; ++p)
    {
        float px = pits[p][0] * sc;
        float py = pits[p][1] * sc;
        float pr = pits[p][2] * sc;

        rr_renderer_set_fill(r, COLOR_TRIAS_BURROW_WALL);
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, px, py, pr + 2.5f * sc, pr + 1.8f * sc);
        rr_renderer_fill(r);

        rr_renderer_set_fill(r, COLOR_TRIAS_BOLD_BORDER);
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, px, py, pr + 0.8f * sc, pr + 0.5f * sc);
        rr_renderer_fill(r);

        rr_renderer_set_fill(r, COLOR_TRIAS_BURROW_PIT);
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, px, py, pr - 1.2f * sc, pr - 1.5f * sc);
        rr_renderer_fill(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// -------------------------------------------------------------
// PREHISTORIC FLORA: FERN, CYCAD & CONIFER (MẪU 2 GỌN GÀNG) CHO MAP TRIAS
// -------------------------------------------------------------

static void draw_trias_iconic_leaf(struct rr_renderer *r,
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
    float r_bo = width * 0.20f;

    float t_left_x = tx + px * (c_shift * 0.20f + r_bo * 0.70f) - ux * (r_bo * 0.40f);
    float t_left_y = ty + py * (c_shift * 0.20f + r_bo * 0.70f) - uy * (r_bo * 0.40f);
    float t_apex_x = tx + px * (c_shift * 0.20f) + ux * (r_bo * 0.50f);
    float t_apex_y = ty + py * (c_shift * 0.20f) + uy * (r_bo * 0.50f);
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
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, bx, by);
    rr_renderer_bezier_curve_to(r, cp1x, cp1y, cp2x, cp2y, t_left_x, t_left_y);
    rr_renderer_quadratic_curve_to(r, t_apex_x, t_apex_y, t_right_x, t_right_y);
    rr_renderer_bezier_curve_to(r, cp3x, cp3y, cp4x, cp4y, bx, by);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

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

// Helper: Lá kim thông vuốt nhọn (Pine needle blade)
static void draw_trias_pine_needle_leaf(struct rr_renderer *r,
                                       float bx, float by,
                                       float tx, float ty,
                                       float width,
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
    float hw = width * 0.5f;

    rr_renderer_set_fill(r, fill_color);
    rr_renderer_set_stroke(r, stroke_color);
    rr_renderer_set_line_width(r, stroke_w);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, bx, by);
    rr_renderer_line_to(r, bx + ux * (L * 0.35f) + px * hw, by + uy * (L * 0.35f) + py * hw);
    rr_renderer_line_to(r, bx + ux * (L * 0.75f) + px * (hw * 0.70f), by + uy * (L * 0.75f) + py * (hw * 0.70f));
    rr_renderer_line_to(r, tx, ty);
    rr_renderer_line_to(r, bx + ux * (L * 0.75f) - px * (hw * 0.70f), by + uy * (L * 0.75f) - py * (hw * 0.70f));
    rr_renderer_line_to(r, bx + ux * (L * 0.35f) - px * hw, by + uy * (L * 0.35f) - py * hw);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
}

// 1. Prehistoric Fern (Dương Xỉ - lấy từ Map Hell Creek)
static void draw_trias_clifftop_fern_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    const int fronds = 3;
    const float step = 2.0f * (float)M_PI / 3.0f;
    const float curl_dir = 1.0f;

    rr_renderer_set_stroke(r, COLOR_TRIAS_LEAF_BORDER);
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

    rr_renderer_set_fill(r, COLOR_TRIAS_LEAF_BORDER);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, 6.0f);
    rr_renderer_fill(r);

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

            float al = t_ang - 0.90f * pairs[p].spread;
            draw_trias_iconic_leaf(r, px, py,
                                   px + cosf(al) * leaf_len,
                                   py + sinf(al) * leaf_len,
                                   leaf_w, 0.18f, COLOR_TRIAS_LEAF_FILL, COLOR_TRIAS_LEAF_BORDER, 5.0f);

            float ar = t_ang + 0.90f * pairs[p].spread;
            draw_trias_iconic_leaf(r, px, py,
                                   px + cosf(ar) * leaf_len,
                                   py + sinf(ar) * leaf_len,
                                   leaf_w, -0.18f, COLOR_TRIAS_LEAF_FILL, COLOR_TRIAS_LEAF_BORDER, 5.0f);
        }

        float tang_x = 2.0f * (ex - mx);
        float tang_y = 2.0f * (ey - my);
        float t_ang = atan2f(tang_y, tang_x);
        float t_len = R * 0.25f;
        draw_trias_iconic_leaf(r, ex, ey,
                               ex + cosf(t_ang) * t_len,
                               ey + sinf(t_ang) * t_len,
                               R * 0.20f, 0.08f * curl_dir, COLOR_TRIAS_LEAF_FILL_UPPER, COLOR_TRIAS_LEAF_BORDER_UPPER, 5.0f);
    }
}

// 2. Prehistoric Cycad (Cây Tuế Tiền Sử 5 Cánh Sao + Nón Hạt Hổ Phách - lấy từ Map Hell Creek)
static void draw_trias_clifftop_cycad_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    const int fronds = 5;
    const float step = 2.0f * (float)M_PI / 5.0f;
    const float curl_dir = 1.0f;

    rr_renderer_set_stroke(r, COLOR_TRIAS_WOOD_BORDER);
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

            float al = t_ang - 0.90f * pairs[p].spread;
            draw_trias_iconic_leaf(r, px, py,
                                   px + cosf(al) * leaf_len,
                                   py + sinf(al) * leaf_len,
                                   leaf_w, 0.18f, COLOR_TRIAS_LEAF_FILL, COLOR_TRIAS_LEAF_BORDER, 5.0f);

            float ar = t_ang + 0.90f * pairs[p].spread;
            draw_trias_iconic_leaf(r, px, py,
                                   px + cosf(ar) * leaf_len,
                                   py + sinf(ar) * leaf_len,
                                   leaf_w, -0.18f, COLOR_TRIAS_LEAF_FILL, COLOR_TRIAS_LEAF_BORDER, 5.0f);
        }

        float tang_x = 2.0f * (ex - mx);
        float tang_y = 2.0f * (ey - my);
        float t_ang = atan2f(tang_y, tang_x);
        float t_len = R * 0.24f;
        draw_trias_iconic_leaf(r, ex, ey,
                               ex + cosf(t_ang) * t_len,
                               ey + sinf(t_ang) * t_len,
                               R * 0.18f, 0.08f * curl_dir, COLOR_TRIAS_LEAF_FILL_UPPER, COLOR_TRIAS_LEAF_BORDER_UPPER, 5.0f);
    }

    // Nón hạt hổ phách trung tâm
    rr_renderer_set_fill(r, COLOR_TRIAS_AMBER_BORDER);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, cx, cy, 18.0f, 18.0f);
    rr_renderer_fill(r);

    rr_renderer_set_fill(r, COLOR_TRIAS_AMBER_CONE);
    rr_renderer_set_stroke(r, COLOR_TRIAS_AMBER_BORDER);
    rr_renderer_set_line_width(r, 2.5f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, cx, cy, 14.0f, 14.0f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    rr_renderer_set_fill(r, 0xfffcd882);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, cx, cy, 6.0f, 6.0f);
    rr_renderer_fill(r);
}

// 3. Prehistoric Conifer (MẪU 2 ĐƯỢC CHỌN: Thông Vảy Lá Kim 6 Cánh Sao Xếp Lớp Gọn Gàng)
static void draw_trias_clifftop_conifer_fast(struct rr_renderer *r, float cx, float cy, float R, float rot)
{
    const int boughs = 6;
    const float step = 2.0f * (float)M_PI / (float)boughs;

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // 1. 6 cành chính tỏa đều
    for (int b = 0; b < boughs; ++b)
    {
        float ang = rot + (float)b * step;
        float ex = cx + cosf(ang) * (R * 0.95f);
        float ey = cy + sinf(ang) * (R * 0.95f);

        // Cuống cành gỗ
        rr_renderer_set_stroke(r, COLOR_TRIAS_WOOD_BORDER);
        rr_renderer_set_line_width(r, 5.0f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_line_to(r, ex, ey);
        rr_renderer_stroke(r);

        // 4 tầng lá kim hình mác xếp lớp dày dặn (Mẫu 2)
        static const struct {
            float t;
            float l_mul;
            float w_mul;
        } tiers[4] = {
            {0.28f, 0.32f, 0.22f},
            {0.50f, 0.36f, 0.24f},
            {0.72f, 0.33f, 0.22f},
            {0.90f, 0.26f, 0.18f}
        };

        for (int p = 0; p < 4; ++p)
        {
            float t = tiers[p].t;
            float px = cx + cosf(ang) * (R * 0.95f * t);
            float py = cy + sinf(ang) * (R * 0.95f * t);
            float leaf_len = R * tiers[p].l_mul;
            float leaf_w = R * tiers[p].w_mul;

            float al = ang - 0.75f;
            float ar = ang + 0.75f;
            uint32_t col = (t < 0.70f) ? COLOR_TRIAS_CONIFER_BASE : COLOR_TRIAS_CONIFER_MID;

            draw_trias_pine_needle_leaf(r, px, py, px + cosf(al) * leaf_len, py + sinf(al) * leaf_len, leaf_w, col, COLOR_TRIAS_CONIFER_BORDER, 3.5f);
            draw_trias_pine_needle_leaf(r, px, py, px + cosf(ar) * leaf_len, py + sinf(ar) * leaf_len, leaf_w, col, COLOR_TRIAS_CONIFER_BORDER, 3.5f);
        }

        // Đỉnh lá kim ngọn cành
        draw_trias_pine_needle_leaf(r, ex, ey, ex + cosf(ang) * (R * 0.22f), ey + sinf(ang) * (R * 0.22f), R * 0.16f, COLOR_TRIAS_CONIFER_LIGHT, COLOR_TRIAS_CONIFER_BORDER, 3.5f);
    }

    // 2. Vòng lá thông so le bên trong (Inner rosette)
    for (int b = 0; b < boughs; ++b)
    {
        float ang = rot + ((float)b + 0.5f) * step;
        float ex = cx + cosf(ang) * (R * 0.42f);
        float ey = cy + sinf(ang) * (R * 0.42f);
        draw_trias_pine_needle_leaf(r, cx, cy, ex, ey, R * 0.18f, COLOR_TRIAS_CONIFER_LIGHT, COLOR_TRIAS_CONIFER_BORDER, 3.2f);
    }

    // 3. Nón thông tâm bo tròn
    rr_renderer_set_fill(r, COLOR_TRIAS_WOOD_BORDER);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, cx, cy, 14.0f, 14.0f);
    rr_renderer_fill(r);

    rr_renderer_set_fill(r, COLOR_TRIAS_PINECONE_BASE);
    rr_renderer_set_stroke(r, COLOR_TRIAS_WOOD_BORDER);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, cx, cy, 10.0f, 10.0f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    rr_renderer_set_fill(r, COLOR_TRIAS_PINECONE_SCALE);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, cx, cy, 4.0f, 4.0f);
    rr_renderer_fill(r);
}

static void draw_trias_geological_strata(struct rr_renderer *r, int32_t nx, int32_t ny, float G,
                                        bool left_floor, bool right_floor, bool top_floor, bool bottom_floor,
                                        uint8_t detail_level, uint8_t hide_decor)
{
    float bx = nx * G;
    float by = ny * G;
    float x_start = bx + (left_floor ? 24.0f : 0.0f);
    float x_end   = bx + G - (right_floor ? 24.0f : 0.0f);
    if (x_end <= x_start) return;

    uint64_t seed = rr_get_hash(((uint64_t)(uint32_t)nx << 32) | (uint32_t)ny);

    // 1. Flowing continuous horizontal sedimentary strata veins (đường vân địa tầng Trias)
    // Vein 1: Warm ochre sandstone strata band
    float y_base1 = by + G * 0.28f;
    if (!top_floor || y_base1 > by + 30.0f)
    {
        rr_renderer_set_stroke(r, 0x80d97d5b); // Light ochre vein
        rr_renderer_set_line_width(r, 3.5f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_begin_path(r);
        int steps = 10;
        for (int k = 0; k <= steps; ++k)
        {
            float t = (float)k / (float)steps;
            float px = x_start + t * (x_end - x_start);
            float world_x = px;
            float wave = 8.0f * sinf(world_x * 0.012f + (float)ny * 1.5f) +
                         4.0f * cosf(world_x * 0.028f + (float)seed * 0.001f);
            float py = y_base1 + wave;
            if (k == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    // Vein 2: Red Rock sedimentary vein (#9E4938)
    float y_base_red = by + G * 0.42f;
    rr_renderer_set_stroke(r, 0x889e4938); // Red rock vein #9e4938
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_begin_path(r);
    for (int k = 0; k <= 10; ++k)
    {
        float t = (float)k / 10.0f;
        float px = x_start + t * (x_end - x_start);
        float wave = 6.0f * sinf(px * 0.018f + (float)ny * 1.8f) +
                     3.0f * cosf(px * 0.030f);
        float py = y_base_red + wave;
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // Vein 3: Deep iron oxide sedimentary vein (vân đá sắt trầm tích)
    float y_base2 = by + G * 0.58f;
    rr_renderer_set_stroke(r, 0x906a2413); // Deep iron oxide vein
    rr_renderer_set_line_width(r, 2.8f);
    rr_renderer_begin_path(r);
    int steps = 10;
    for (int k = 0; k <= steps; ++k)
    {
        float t = (float)k / (float)steps;
        float px = x_start + t * (x_end - x_start);
        float world_x = px;
        float wave = 9.0f * sinf(world_x * 0.015f + 1.2f + (float)ny * 2.1f) +
                     5.0f * sinf(world_x * 0.035f + 0.8f);
        float py = y_base2 + wave;
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // Vein 4: Lower sandstone bedding plane (đường vân tầng đáy)
    float y_base3 = by + G * 0.78f;
    if (!bottom_floor || y_base3 < by + G - 30.0f)
    {
        rr_renderer_set_stroke(r, 0x80D2AA67); // Sandstone vein #D2AA67
        rr_renderer_set_line_width(r, 3.0f);
        rr_renderer_begin_path(r);
        int steps = 10;
        for (int k = 0; k <= steps; ++k)
        {
            float t = (float)k / (float)steps;
            float px = x_start + t * (x_end - x_start);
            float world_x = px;
            float wave = 7.0f * sinf(world_x * 0.011f + 2.5f + (float)ny * 0.9f) +
                         3.5f * cosf(world_x * 0.024f);
            float py = y_base3 + wave;
            if (k == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    // 2. Cross-bedding laminations (vân chéo gió - đặc trưng cát sa thạch kỷ Trias)
    rr_renderer_set_stroke(r, 0x407E4935); // DARK GROUND #7E4935
    rr_renderer_set_line_width(r, 1.8f);
    int num_lam = 4;
    for (int i = 0; i < num_lam; ++i)
    {
        float lx = x_start + (x_end - x_start) * ((float)(i + 1) / (float)(num_lam + 1));
        float ly0 = y_base1 + 6.0f;
        float ly1 = y_base2 - 6.0f;
        if (ly1 > ly0)
        {
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, lx - 12.0f, ly0);
            rr_renderer_line_to(r, lx + 12.0f, ly1);
            rr_renderer_stroke(r);
        }
    }

    // 3. Ancient mineral nodules (hạt quặng sắt sa thạch Trias)
    uint32_t count = 3 + (seed & 1);
    for (uint32_t i = 0; i < count; ++i)
    {
        uint64_t s = rr_get_hash(seed + i * 0x9e3779b97f4a7c15ULL);
        float px = bx + (0.18f + 0.64f * ((float)(s & 0xffff) / 65535.0f)) * G;
        float py = by + (0.18f + 0.64f * ((float)((s >> 16) & 0xffff) / 65535.0f)) * G;
        if (left_floor && px < bx + 24.0f) continue;
        if (right_floor && px > bx + G - 24.0f) continue;
        if (top_floor && py < by + 24.0f) continue;
        if (bottom_floor && py > by + G - 24.0f) continue;

        float rx = 10.0f + ((s >> 32) & 7) * 2.0f;
        float ry = 7.0f + ((s >> 35) & 7) * 1.5f;
        float rot = ((float)((s >> 40) & 0xff) / 255.0f) * (float)M_PI;
        uint32_t col;
        switch (i % 4)
        {
            case 0: col = COLOR_TRIAS_ROCK; break;     // #716052
            case 1: col = COLOR_TRIAS_RED_ROCK; break; // #9E4938
            case 2: col = COLOR_TRIAS_SAND; break;     // #D2AA67
            default: col = COLOR_TRIAS_PEBBLE2; break; // #7c341e
        }
        draw_pebble(r, px, py, rx, ry, rot, col);
    }

    // 4. EMBEDDED TRIAS WALL FOSSIL FEATURES (Cấp 3 High trở lên)
    // Tần suất phân bố theo đúng yêu cầu:
    // 1. Petrified Wood : 40%
    // 2. Fossil Bone    : 25%
    // 3. Footprints     : 20%
    // 4. Fossil Burrows : 15%
    if (detail_level >= 3 && !hide_decor)
    {
        uint32_t fossil_roll = (uint32_t)(seed % 100);
        if (fossil_roll < 60)
        {
            float fx = bx + G * 0.35f + ((seed >> 24) & 31) * (G * 0.010f);
            float fy = by + G * 0.35f + ((seed >> 29) & 31) * (G * 0.010f);
            float frot = ((float)((seed >> 16) & 255) / 255.0f) * 0.5f - 0.25f;
            float fscale = 1.05f + ((seed >> 12) & 7) * 0.05f;

            if (left_floor && fx < bx + 85.0f) fx = bx + 85.0f;
            if (right_floor && fx > bx + G - 85.0f) fx = bx + G - 85.0f;
            if (top_floor && fy < by + 85.0f) fy = by + 85.0f;
            if (bottom_floor && fy > by + G - 85.0f) fy = by + G - 85.0f;

            uint32_t feature_type = (uint32_t)((seed >> 8) % 100);
            if (feature_type < 40)
            {
                // 1. Petrified Wood (40%)
                draw_trias_petrified_wood(r, fx, fy, fscale, frot, seed);
            }
            else if (feature_type < 65)
            {
                // 2. Fossil Bone (25%)
                draw_trias_fossil_bone(r, fx, fy, fscale, frot);
            }
            else if (feature_type < 85)
            {
                // 3. Footprints (20%)
                draw_trias_footprints(r, fx, fy, fscale, frot);
            }
            else
            {
                // 4. Fossil Burrows (15%)
                draw_trias_fossil_burrows(r, fx, fy, fscale, frot);
            }
        }
    }
}

void render_desert_rough_map(struct rr_renderer *r,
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
    float pad = 2.0f; // 2px overlap on internal wall edges to eliminate seam gaps
    float cam_x = (float)(leftX + rightX) * 0.5f;
    float cam_y = (float)(topY + bottomY) * 0.5f;

    // Khoảng cách tải động theo tầm nhìn người chơi ("đi đến đâu load đến đấy khi fov cao")
    // Ở Ultra/High: Bán kính bao trọn màn hình, đảm bảo đầy đủ cây cối, địa tầng, nếp đá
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

    // PASS 1: Base Wall Fills (solid polygons) - NEVER dim black, always authentic Trias red sandstone
    rr_renderer_set_fill(r, COLOR_TRIAS_FILL);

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

            if (!left_floor && !right_floor && !top_floor && !bottom_floor)
            {
                // Fully solid interior wall cell: extend on all 4 sides to overlap adjacent walls
                rr_renderer_fill_rect(r, x0 - pad, y0 - pad, G + 2.0f * pad, G + 2.0f * pad);
                if (lvl >= 2 && dist <= 3200.0f)
                    draw_trias_geological_strata(r, nx, ny, G, false, false, false, false, lvl, hide_decor);
                continue;
            }

            // Square / perpendicular corners with rough bumpy edges facing floor
            rr_renderer_begin_path(r);

            // Start strictly at top-left corner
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
                    float py = y0 - rr_desert_wall_bump_h(nx, ny, px, G);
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
                    float px = x1 + rr_desert_wall_bump_v(nx + 1, ny, py, G);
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
                    float py = y1 + rr_desert_wall_bump_h(nx, ny + 1, px, G);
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
                    float px = x0 - rr_desert_wall_bump_v(nx, ny, py, G);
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

            if (lvl >= 2 && dist <= load_dist_decor)
                draw_trias_geological_strata(r, nx, ny, G, left_floor, right_floor, top_floor, bottom_floor, lvl, hide_decor);
        }
    }

    // PASS 2: Drop Shadow (outer depth against floor)
    if (lvl > 1)
    {
        rr_renderer_set_stroke(r, COLOR_SHADOW);
        rr_renderer_set_line_width(r, 18.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);
        rr_renderer_set_global_alpha(r, 0.18f);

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
                        float py = y0 - rr_desert_wall_bump_h(nx, ny, px, G);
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
                        float px = x1 + rr_desert_wall_bump_v(nx + 1, ny, py, G);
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
                        float py = y1 + rr_desert_wall_bump_h(nx, ny + 1, px, G);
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
                        float px = x0 - rr_desert_wall_bump_v(nx, ny, py, G);
                        rr_renderer_line_to(r, px, py);
                    }
                    rr_renderer_stroke(r);
                }
            }
        }

        rr_renderer_set_global_alpha(r, 1.0f);
    }

    // PASS 3: Crisp Contour Stroke
    rr_renderer_set_stroke(r, COLOR_TRIAS_STROKE);
    rr_renderer_set_line_width(r, 6.0f);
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
                    float py = y0 - rr_desert_wall_bump_h(nx, ny, px, G);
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
                    float px = x1 + rr_desert_wall_bump_v(nx + 1, ny, py, G);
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
                    float py = y1 + rr_desert_wall_bump_h(nx, ny + 1, px, G);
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
                    float px = x0 - rr_desert_wall_bump_v(nx, ny, py, G);
                    rr_renderer_line_to(r, px, py);
                }
                rr_renderer_stroke(r);
            }
        }
    }

    // Cấp 1 Low hoặc Hide Decor: Dừng tại đây
    if (lvl <= 1 || hide_decor)
        return;

    // PASS 4: Prehistoric Clifftop Trees (Fern, Cycad & Conifer Mẫu 2) - Cấp 3 High trở lên (Ẩn nếu bật Hide Decor)
    if (lvl >= 3)
    {
        uint32_t tree_threshold = (lvl >= 4) ? 60 : 45; // Cấp 4 Ultra tăng lên 60% ô có cây
        uint32_t comp_threshold = (lvl >= 4) ? 50 : 30; // Cấp 4 Ultra tăng companion shrub lên 50%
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
                if ((tseed % 100) >= tree_threshold)
                    continue;

                float x0 = nx * G;
                float y0 = ny * G;

                float rx = (float)((tseed >> 16) & 255) / 255.0f;
                float ry = (float)((tseed >> 24) & 255) / 255.0f;
                float tx = x0 + (0.08f + rx * 0.84f) * G;
                float ty = y0 + (0.08f + ry * 0.84f) * G;
                float trot = (float)((tseed >> 8) & 0xff) * 0.0245f;

                float rand_mul = 1.40f + ((float)((tseed >> 12) & 255) / 255.0f) * 0.70f;
                float tscale = (40.0f * 2.5f) * rand_mul; // 140.0f đến 210.0f

                uint32_t tree_type = (uint32_t)((tseed >> 4) % 3);
                switch (tree_type)
                {
                    case 0:
                        // Cây 1: Prehistoric Fern (Dương xỉ lấy từ Hell Creek)
                        draw_trias_clifftop_fern_fast(r, tx, ty, tscale * 0.95f, trot);
                        break;
                    case 1:
                        // Cây 2: Prehistoric Cycad (Cây Tuế tiền sử 5 cánh sao + nón hổ phách)
                        draw_trias_clifftop_cycad_fast(r, tx, ty, tscale * 0.95f, trot);
                        break;
                    case 2:
                    default:
                        // Cây 3: Prehistoric Conifer Mẫu 2 (Thông cổ sinh Araucaria)
                        draw_trias_clifftop_conifer_fast(r, tx, ty, tscale * 1.05f, trot);
                        break;
                }

                // Cây phụ (companion shrub) để tạo thành cụm sinh thái tiền sử - chỉ vẽ khi ở bán kính load_dist_companion
                if (dist <= load_dist_companion && (((tseed >> 6) % 100) < comp_threshold))
                {
                    float rx2 = 1.0f - rx;
                    float ry2 = 1.0f - ry;
                    float cx2 = x0 + (0.15f + rx2 * 0.70f) * G;
                    float cy2 = y0 + (0.15f + ry2 * 0.70f) * G;
                    float rot2 = trot + 1.8f;
                    float sc2 = (40.0f * 1.5f) * (1.0f + ((float)((tseed >> 18) & 63) / 63.0f) * 0.4f);
                    uint32_t ctype = (uint32_t)((tseed >> 10) % 3);
                    if (ctype == 0)
                        draw_trias_clifftop_fern_fast(r, cx2, cy2, sc2, rot2);
                    else if (ctype == 1)
                        draw_trias_clifftop_cycad_fast(r, cx2, cy2, sc2, rot2);
                    else
                        draw_trias_clifftop_conifer_fast(r, cx2, cy2, sc2, rot2);
                }
            }
        }
    }
}




void render_trias_pools(struct rr_renderer *r, float grid_size,
                        uint32_t maze_dim, double leftX, double topY,
                        double rightX, double bottomY,
                        uint8_t detail_level,
                        uint8_t hide_decor)
{
    (void)maze_dim;
    for (uint32_t i = 0; i < RR_TRIAS_POOL_COUNT; ++i)
    {
        const struct rr_trias_pool *p = &RR_TRIAS_POOLS[i];
        float px = p->center_x * grid_size;
        float py = p->center_y * grid_size;
        float radius = p->radius * grid_size;
        float max_r = radius * 1.30f + 40.0f;

        // Viewport culling: only render visible pools
        if (px + max_r < leftX || px - max_r > rightX ||
            py + max_r < topY || py - max_r > bottomY)
            continue;

        uint32_t seed = p->seed;
        const int STEPS = 48; // Smooth shoreline for large 6x6 pools

        // 1. Wet Sand Shoreline (Damp mud & sand ring)
        rr_renderer_set_fill(r, COLOR_TRIAS_DARK_GROUND);
        rr_renderer_begin_path(r);
        for (int k = 0; k <= STEPS; ++k)
        {
            float angle = (float)k * (2.0f * (float)M_PI / (float)STEPS);
            float er = rr_trias_pool_edge(seed, angle, radius) + 52.0f;
            float sx = px + cosf(angle) * er;
            float sy = py + sinf(angle) * er;
            if (k == 0) rr_renderer_move_to(r, sx, sy);
            else rr_renderer_line_to(r, sx, sy);
        }
        rr_renderer_close_path(r);
        rr_renderer_fill(r);

        rr_renderer_set_fill(r, COLOR_TRIAS_SAND);
        rr_renderer_begin_path(r);
        for (int k = 0; k <= STEPS; ++k)
        {
            float angle = (float)k * (2.0f * (float)M_PI / (float)STEPS);
            float er = rr_trias_pool_edge(seed, angle, radius) + 28.0f;
            float sx = px + cosf(angle) * er;
            float sy = py + sinf(angle) * er;
            if (k == 0) rr_renderer_move_to(r, sx, sy);
            else rr_renderer_line_to(r, sx, sy);
        }
        rr_renderer_close_path(r);
        rr_renderer_fill(r);

        // 2. Deep Oasis Water (vivid desert oasis teal/cyan blue)
        rr_renderer_set_fill(r, 0xff257d87);
        rr_renderer_begin_path(r);
        for (int k = 0; k <= STEPS; ++k)
        {
            float angle = (float)k * (2.0f * (float)M_PI / (float)STEPS);
            float er = rr_trias_pool_edge(seed, angle, radius);
            float sx = px + cosf(angle) * er;
            float sy = py + sinf(angle) * er;
            if (k == 0) rr_renderer_move_to(r, sx, sy);
            else rr_renderer_line_to(r, sx, sy);
        }
        rr_renderer_close_path(r);
        rr_renderer_fill(r);

        // Water border contour
        rr_renderer_set_stroke(r, 0xff1b585e);
        rr_renderer_set_line_width(r, 6.0f);
        rr_renderer_stroke(r);

        // 3. Inner Turquoise Glow & Prehistoric Spring Bubbles
        rr_renderer_set_fill(r, 0x504cd1db);
        rr_renderer_begin_path(r);
        for (int k = 0; k <= STEPS; ++k)
        {
            float angle = (float)k * (2.0f * (float)M_PI / (float)STEPS);
            float er = rr_trias_pool_edge(seed, angle, radius * 0.65f);
            float sx = px + cosf(angle) * er;
            float sy = py + sinf(angle) * er;
            if (k == 0) rr_renderer_move_to(r, sx, sy);
            else rr_renderer_line_to(r, sx, sy);
        }
        rr_renderer_close_path(r);
        rr_renderer_fill(r);

        // Center deep spring eye
        rr_renderer_set_fill(r, 0x48164b52);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, px, py, radius * 0.38f);
        rr_renderer_fill(r);

        // Prehistoric water spring ripple rings
        rr_renderer_set_stroke(r, 0x40a0f0ff);
        rr_renderer_set_line_width(r, 3.0f);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, px, py, radius * 0.22f);
        rr_renderer_stroke(r);

        // 4. Prehistoric Flora, Petrified Driftwood & Fossils (Cấp 2 Med trở lên, ẩn nếu bật Hide Decor)
        if (detail_level >= 2 && !hide_decor)
        {
            int num_plants = (int)(radius / 100.0f) + 4;
            if (num_plants < 9) num_plants = 9;
            if (num_plants > 20) num_plants = 20;
            for (int p = 0; p < num_plants; ++p)
            {
                float p_ang = (float)p * (2.0f * (float)M_PI / (float)num_plants) +
                              (float)((seed >> (p % 16)) & 0xf) * 0.05f;
                float er = rr_trias_pool_edge(seed, p_ang, radius) + 14.0f;
                float plant_x = px + cosf(p_ang) * er;
                float plant_y = py + sinf(p_ang) * er;

                int p_type = p % 4;
                if ((p_type == 0 || p_type == 1) && detail_level < 3)
                    continue; // Calamites và Cycad chỉ hiển thị ở Cấp 3 High trở lên

                if (p_type == 0)
                {
                    // Prehistoric Giant Calamites / Horsetails
                    rr_renderer_set_stroke(r, COLOR_TRIAS_PLANTS);
                    rr_renderer_set_line_width(r, 7.5f);
                    rr_renderer_set_line_cap(r, 1);

                    float stalk_len = 60.0f;
                    float tx = plant_x + cosf(p_ang) * stalk_len;
                    float ty = plant_y + sinf(p_ang) * stalk_len - 20.0f;

                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, plant_x, plant_y);
                    rr_renderer_line_to(r, tx, ty);
                    rr_renderer_stroke(r);

                    // Segment nodes
                    for (int seg = 1; seg <= 3; ++seg)
                    {
                        float factor = (float)seg / 3.5f;
                        float nx = plant_x + (tx - plant_x) * factor;
                        float ny = plant_y + (ty - plant_y) * factor;
                        draw_pebble(r, nx, ny, 7.0f, 4.0f, p_ang + (float)M_PI * 0.5f, COLOR_TRIAS_DARK_PLANTS);

                        // Radiating needles
                        rr_renderer_set_stroke(r, COLOR_TRIAS_DRY_GRASS);
                        rr_renderer_set_line_width(r, 2.5f);
                        rr_renderer_begin_path(r);
                        rr_renderer_move_to(r, nx - 12.0f, ny);
                        rr_renderer_line_to(r, nx + 12.0f, ny);
                        rr_renderer_stroke(r);
                    }

                    // Tip spore cone
                    draw_pebble(r, tx, ty, 8.0f, 15.0f, p_ang, 0xff704b28);
                }
                else if (p_type == 1)
                {
                    // Prehistoric Cycad / Giant Seed Fern Fronds
                    draw_pebble(r, plant_x, plant_y, 44.0f, 32.0f, p_ang, COLOR_TRIAS_PLANTS);
                    draw_pebble(r, plant_x - 4.0f, plant_y - 4.0f, 26.0f, 18.0f, p_ang, COLOR_TRIAS_DARK_PLANTS);
                    draw_pebble(r, plant_x + 3.0f, plant_y + 3.0f, 8.0f, 8.0f, 0.0f, 0xffd99834);
                }
                else if (p_type == 2)
                {
                    // Petrified Prehistoric Driftwood Log
                    draw_pebble(r, plant_x, plant_y, 32.0f, 12.0f, p_ang + 0.8f, 0x40000000);
                    draw_pebble(r, plant_x - 2.0f, plant_y - 2.0f, 30.0f, 11.0f, p_ang + 0.8f, 0xff543825);
                    draw_pebble(r, plant_x + 8.0f, plant_y, 8.0f, 7.0f, p_ang + 0.8f, 0xff332014);
                }
                else
                {
                    // Prehistoric Ammonite Shell Fossil Imprint
                    draw_pebble(r, plant_x, plant_y, 16.0f, 16.0f, 0.0f, COLOR_TRIAS_DARK_GROUND);
                    draw_pebble(r, plant_x, plant_y, 12.0f, 12.0f, 0.0f, COLOR_TRIAS_SAND);
                    draw_pebble(r, plant_x + 2.0f, plant_y + 2.0f, 6.0f, 6.0f, 0.0f, COLOR_TRIAS_DARK_GROUND);
                    draw_pebble(r, plant_x + 14.0f, plant_y + 8.0f, 18.0f, 12.0f, p_ang - 0.4f, COLOR_TRIAS_RED_ROCK);
                }
            }
        }

        // 5. Giant Prehistoric Water Lilies & Lotus (Cấp 4 Ultra, ẩn nếu bật Hide Decor)
        if (detail_level >= 4 && !hide_decor)
        {
            int num_lilies = (int)(radius / 180.0f) + 2;
            if (num_lilies > 7) num_lilies = 7;
            for (int l = 0; l < num_lilies; ++l)
            {
                float l_ang = (float)l * (6.2831853f / (float)num_lilies) + (float)(seed & 0xff) * 0.03f;
                float l_dist = radius * (0.35f + 0.38f * ((float)(l % 3) / 2.0f));
                float lx = px + cosf(l_ang) * l_dist;
                float ly = py + sinf(l_ang) * l_dist;

                draw_pebble(r, lx, ly, 34.0f, 26.0f, l_ang, COLOR_TRIAS_PLANTS);
                draw_pebble(r, lx - 3.0f, ly - 3.0f, 20.0f, 15.0f, l_ang, COLOR_TRIAS_DARK_PLANTS);

                draw_pebble(r, lx, ly, 13.0f, 13.0f, 0.0f, 0xfffcdbe4);
                draw_pebble(r, lx, ly, 6.0f, 6.0f, 0.0f, 0xfffbc02d);
            }
        }
    }
}

void render_trias_desert_background(struct rr_renderer *r, double leftX, double topY,
                                    double rightX, double bottomY,
                                    uint8_t detail_level,
                                    uint8_t hide_decor,
                                    uint8_t hide_background)
{
    // 1. Expansive continuous sandstone base #B96F46
    rr_renderer_set_fill(r, COLOR_TRIAS_GROUND);
    rr_renderer_fill_rect(r, leftX - 100, topY - 100,
                          (rightX - leftX) + 200, (bottomY - topY) + 200);

    // 2. Continuous Flowing S-Curved Sand Dunes (100% static in world space, ẩn khi bật Hide Background)
    if (!hide_background)
    {
        const float DUNE_PERIOD = 950.0f;
        const float DUNE_THICKNESS = 380.0f;
        const float SLANT = 0.38f;
        float w = (float)(rightX - leftX);
        float X_STEP = (w > 6000.0f) ? 320.0f : ((w > 3000.0f) ? 200.0f : 100.0f);
        if (detail_level <= 1)
            X_STEP *= 1.5f;

        int32_t min_k = (int32_t)floor((topY - SLANT * rightX - 450.0) / DUNE_PERIOD) - 1;
        int32_t max_k = (int32_t)ceil((bottomY - SLANT * leftX + 450.0) / DUNE_PERIOD) + 1;

        // Snap sampling strictly to fixed world coordinates so vertices NEVER slide or swim
        float x_start = floorf((float)(leftX - 240.0) / X_STEP) * X_STEP;
        float x_end   = ceilf((float)(rightX + 240.0) / X_STEP) * X_STEP;
        int count = (int)((x_end - x_start) / X_STEP) + 1;
        if (count > 128) count = 128;

        for (int32_t k = min_k; k <= max_k; ++k)
        {
            float base_y = (float)k * DUNE_PERIOD;

            // Golden Sand Dune Wave (#D2AA67)
            rr_renderer_set_fill(r, COLOR_TRIAS_SAND);
            rr_renderer_begin_path(r);

            // Top edge: fixed world-space sine wave
            for (int i = 0; i < count; ++i)
            {
                float x = x_start + (float)i * X_STEP;
                float crest = base_y + SLANT * x +
                              120.0f * sinf(x * 0.0014f + (float)k * 2.1f) +
                              45.0f * cosf(x * 0.0031f + (float)k * 0.7f);
                if (i == 0) rr_renderer_move_to(r, x, crest);
                else rr_renderer_line_to(r, x, crest);
            }

            // Bottom edge: uniform world-space thickness (never bulges or breathes with camera!)
            for (int i = count - 1; i >= 0; --i)
            {
                float x = x_start + (float)i * X_STEP;
                float crest = base_y + SLANT * x +
                              120.0f * sinf(x * 0.0014f + (float)k * 2.1f) +
                              45.0f * cosf(x * 0.0031f + (float)k * 0.7f);
                rr_renderer_line_to(r, x, crest + DUNE_THICKNESS);
            }

            rr_renderer_close_path(r);
            rr_renderer_fill(r);
        }
    }

    // Cấp 1 (Low) hoặc bật Hide Decor: Không hiển thị chi tiết rải rác trên nền
    if (detail_level <= 1 || hide_decor)
        return;

    // 3. Prehistoric Ancient Details & Soft Sand Crystals (Giảm 20% chi tiết theo yêu cầu: CELL 505px)
    float w = (float)(rightX - leftX);
    const float CELL = 505.0f;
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

            // Never draw ground details inside water pools
            if (rr_trias_in_water(bx, by, 1024.0f))
                continue;

            uint32_t type = h % 3;

            float dist = rr_fast_dist(bx, by, cam_x, cam_y);
            if (dist > load_dist_bg && type != 1)
                continue;

            if (type == 0 && detail_level >= 3)
            {
                // Prehistoric Fossil Bone Rib / Spine fragment (#EAD8B7) - Cấp 3+
                float len = 24.0f + (float)((h >> 16) & 0x17);
                float th = 3.2f + (float)((h >> 21) & 0x7) * 0.35f;
                float ang = (float)((h >> 26) & 0xff) * 0.0245f;
                float c = cosf(ang), s = sinf(ang);

                float x0 = bx - c * len * 0.5f, y0 = by - s * len * 0.5f;
                float x1 = bx + c * len * 0.5f, y1 = by + s * len * 0.5f;
                float mx = bx + s * 4.0f, my = by - c * 4.0f;

                // Soft shadow
                rr_renderer_set_fill(r, 0x18000000);
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x0 + 2.0f, y0 + 3.0f);
                rr_renderer_line_to(r, mx + s * th + 2.0f, my - c * th + 3.0f);
                rr_renderer_line_to(r, x1 + 2.0f, y1 + 3.0f);
                rr_renderer_line_to(r, mx - s * 1.5f + 2.0f, my + c * 1.5f + 3.0f);
                rr_renderer_close_path(r);
                rr_renderer_fill(r);

                // Ancient ivory bone
                rr_renderer_set_fill(r, 0xc8EAE0CC);
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x0, y0);
                rr_renderer_line_to(r, mx + s * th, my - c * th);
                rr_renderer_line_to(r, x1, y1);
                rr_renderer_line_to(r, mx - s * 1.5f, my + c * 1.5f);
                rr_renderer_close_path(r);
                rr_renderer_fill(r);
            }
            else if (type == 1)
            {
                // Prehistoric Red Sandstone Boulder (#9E4938) - Cấp 2+
                float rw = 16.0f + (float)((h >> 16) & 0x17);
                float rh = 11.0f + (float)((h >> 21) & 0xf);
                float ra = (float)((h >> 26) & 0xff) * 0.0245f;
                float ca = cosf(ra), sa = sinf(ra);

                float v0x = -0.5f * rw, v0y = -0.1f * rh;
                float v1x =  0.1f * rw, v1y = -0.55f * rh;
                float v2x =  0.55f * rw, v2y = -0.2f * rh;
                float v3x =  0.4f * rw, v3y =  0.55f * rh;
                float v4x = -0.35f * rw, v4y =  0.45f * rh;

                // Soft shadow
                rr_renderer_set_fill(r, 0x18000000);
                rr_renderer_begin_path(r);
                rr_renderer_ellipse(r, bx + 2.5f, by + 3.5f, rw + 2.0f, rh + 2.0f);
                rr_renderer_fill(r);

                // Chiseled rock body
                rr_renderer_set_fill(r, COLOR_TRIAS_RED_ROCK);
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, bx + v0x * ca - v0y * sa, by + v0x * sa + v0y * ca);
                rr_renderer_line_to(r, bx + v1x * ca - v1y * sa, by + v1x * sa + v1y * ca);
                rr_renderer_line_to(r, bx + v2x * ca - v2y * sa, by + v2x * sa + v2y * ca);
                rr_renderer_line_to(r, bx + v3x * ca - v3y * sa, by + v3x * sa + v3y * ca);
                rr_renderer_line_to(r, bx + v4x * ca - v4y * sa, by + v4x * sa + v4y * ca);
                rr_renderer_close_path(r);
                rr_renderer_fill(r);
            }
            else
            {
                // Dark mineral nodule (#716052) - Cấp 2+
                float rw = 11.0f + (float)((h >> 16) & 0xf);
                float rh = 7.5f + (float)((h >> 20) & 0x7);
                rr_renderer_set_fill(r, COLOR_TRIAS_ROCK);
                rr_renderer_begin_path(r);
                rr_renderer_ellipse(r, bx, by, rw, rh);
                rr_renderer_fill(r);
            }

            // Soft Translucent Sand Crystal Diamonds - Cấp 3+ (chỉ vẽ khi zoom vừa/gần)
            if (detail_level >= 3 && w <= 4500.0f)
            {
                uint64_t sh = rr_get_hash(h + 1337ULL);
                float px = (cx + (float)(sh & 0xff) / 255.0f * 0.7f + 0.15f) * CELL;
                float py = (cy + (float)((sh >> 8) & 0xff) / 255.0f * 0.7f + 0.15f) * CELL;
                if (!rr_trias_in_water(px, py, 1024.0f))
                {
                    float sz = 20.0f + (float)((sh >> 16) & 0x17);
                    float ang = (float)((sh >> 21) & 0xff) * 0.0245f;
                    float c = cosf(ang) * sz * 0.5f;
                    float s = sinf(ang) * sz * 0.5f;

                    rr_renderer_set_fill(r, 0x1effffff);
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, px - c + s, py - s - c);
                    rr_renderer_line_to(r, px + c + s, py + s - c);
                    rr_renderer_line_to(r, px + c - s, py + s + c);
                    rr_renderer_line_to(r, px - c - s, py - s + c);
                    rr_renderer_close_path(r);
                    rr_renderer_fill(r);
                }

                uint64_t sh2 = rr_get_hash(h + 7777ULL);
                float px2 = (cx + (float)(sh2 & 0xff) / 255.0f * 0.7f + 0.15f) * CELL;
                float py2 = (cy + (float)((sh2 >> 8) & 0xff) / 255.0f * 0.7f + 0.15f) * CELL;
                if (!rr_trias_in_water(px2, py2, 1024.0f))
                {
                    float sz2 = 18.0f + (float)((sh2 >> 16) & 0x17);
                    float ang2 = (float)((sh2 >> 21) & 0xff) * 0.0245f;
                    float c2 = cosf(ang2) * sz2 * 0.5f;
                    float s2 = sinf(ang2) * sz2 * 0.5f;

                    rr_renderer_set_fill(r, 0x1e000000);
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, px2 - c2 + s2, py2 - s2 - c2);
                    rr_renderer_line_to(r, px2 + c2 + s2, py2 + s2 - c2);
                    rr_renderer_line_to(r, px2 + c2 - s2, py2 + s2 + c2);
                    rr_renderer_line_to(r, px2 - c2 - s2, py2 - s2 + c2);
                    rr_renderer_close_path(r);
                    rr_renderer_fill(r);
                }
            }
        }
    }

}

