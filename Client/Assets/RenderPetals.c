// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include <Client/Assets/RenderFunctions.h>

#include <math.h>

#include <Shared/StaticData.h>

#include <Client/Assets/Render.h>

#include <Client/Renderer/Renderer.h>

// Petal cache texture resolution. Each petal is baked into a 128x128 cell
// and drawn at 50 world units, so the cache still supersamples petals on
// desktop and matches native resolution on high-DPI landscape phones while
// using one quarter of the GPU memory of the old 256x256 cells.
#define IMAGE_SIZE (128.0f)
struct rr_renderer petal_cache;

#define MISSILE_COLOR 0xff333333
void rr_petal_missile_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, MISSILE_COLOR);
    rr_renderer_set_stroke(renderer, MISSILE_COLOR);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 7.99f, -0.60f);
    rr_renderer_line_to(renderer, -7.99f, -5.40f);
    rr_renderer_quadratic_curve_to(renderer, -10.00f, -6.00f, -10.00f, -3.90f);
    rr_renderer_line_to(renderer, -10.00f, 3.90f);
    rr_renderer_quadratic_curve_to(renderer, -10.00f, 6.00f, -7.99f, 5.40f);
    rr_renderer_line_to(renderer, 7.99f, 0.60f);
    rr_renderer_quadratic_curve_to(renderer, 10.00f, 0.00f, 7.99f, -0.60f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

static void rr_draw_barrel_shape(struct rr_renderer *renderer, float cx, float cy,
                                  float w, float h, float r, float bv, float bh,
                                  uint32_t fill)
{
    rr_renderer_set_fill(renderer, fill);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx - w + r, cy - h);
    rr_renderer_quadratic_curve_to(renderer, cx, cy - h - bv, cx + w - r, cy - h);
    rr_renderer_quadratic_curve_to(renderer, cx + w, cy - h, cx + w, cy - h + r);
    rr_renderer_quadratic_curve_to(renderer, cx + w + bh, cy, cx + w, cy + h - r);
    rr_renderer_quadratic_curve_to(renderer, cx + w, cy + h, cx + w - r, cy + h);
    rr_renderer_quadratic_curve_to(renderer, cx, cy + h + bv, cx - w + r, cy + h);
    rr_renderer_quadratic_curve_to(renderer, cx - w, cy + h, cx - w, cy + h - r);
    rr_renderer_quadratic_curve_to(renderer, cx - w - bh, cy, cx - w, cy - h + r);
    rr_renderer_quadratic_curve_to(renderer, cx - w, cy - h, cx - w + r, cy - h);
    rr_renderer_fill(renderer);
}

static void rr_draw_custom_handle(struct rr_renderer *renderer, float cx,
                                   float y_start, float length, float w_top,
                                   float w_bot, float r, float stripe_factor,
                                   uint32_t fill_out, uint32_t fill_in)
{
    float y_end = y_start + length;

    rr_renderer_set_fill(renderer, fill_out);
    rr_renderer_set_stroke(renderer, 0xff3a270f);
    rr_renderer_set_line_width(renderer, 0.9f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx - w_top / 2, y_start);
    rr_renderer_line_to(renderer, cx + w_top / 2, y_start);
    rr_renderer_line_to(renderer, cx + w_bot / 2, y_end - r);
    rr_renderer_quadratic_curve_to(renderer, cx + w_bot / 2, y_end,
                                   cx + w_bot / 2 - r, y_end);
    rr_renderer_line_to(renderer, cx - w_bot / 2 + r, y_end);
    rr_renderer_quadratic_curve_to(renderer, cx - w_bot / 2, y_end,
                                   cx - w_bot / 2, y_end - r);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    float iw_top = w_top * stripe_factor;
    float iw_bot = w_bot * stripe_factor;
    float iy_end = y_end - (y_end - y_start) * 0.03f;
    float ir = r * stripe_factor;

    rr_renderer_set_fill(renderer, fill_in);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx - iw_top / 2, y_start);
    rr_renderer_line_to(renderer, cx + iw_top / 2, y_start);
    rr_renderer_line_to(renderer, cx + iw_bot / 2, iy_end - ir);
    rr_renderer_quadratic_curve_to(renderer, cx + iw_bot / 2, iy_end,
                                   cx + iw_bot / 2 - ir, iy_end);
    rr_renderer_line_to(renderer, cx - iw_bot / 2 + ir, iy_end);
    rr_renderer_quadratic_curve_to(renderer, cx - iw_bot / 2, iy_end,
                                   cx - iw_bot / 2, iy_end - ir);
    rr_renderer_fill(renderer);
}

static void rr_draw_custom_petal(struct rr_renderer *renderer, float cx, float cy,
                                  int spikes, float outer_r, float inner_r,
                                  float roundness, float slant,
                                  float angle_offset, uint32_t fill,
                                  uint32_t stroke, float stroke_width)
{
    rr_renderer_set_fill(renderer, fill);
    rr_renderer_set_stroke(renderer, stroke);
    rr_renderer_set_line_width(renderer, stroke_width);
    rr_renderer_set_line_join(renderer, roundness > 0.0f ? 1 : 0);
    rr_renderer_begin_path(renderer);

    int num_points = spikes * 2;
    float px[48], py[48];
    if (num_points > 48) num_points = 48;

    for (int i = 0; i < num_points; ++i)
    {
        float angle = angle_offset + ((float)i * (float)M_PI) / (float)spikes;
        float r = (i % 2 != 0) ? inner_r : outer_r;
        if (i % 2 != 0)
            angle += slant * ((float)M_PI / (float)spikes);
        px[i] = cx + r * cosf(angle);
        py[i] = cy + r * sinf(angle);
    }

    float mx[48], my[48];
    for (int i = 0; i < num_points; ++i)
    {
        int next = (i + 1) % num_points;
        mx[i] = (px[i] + px[next]) / 2.0f;
        my[i] = (py[i] + py[next]) / 2.0f;
    }

    int prev0 = num_points - 1;
    float s0_x = px[0] + roundness * (mx[prev0] - px[0]);
    float s0_y = py[0] + roundness * (my[prev0] - py[0]);
    rr_renderer_move_to(renderer, s0_x, s0_y);

    for (int i = 0; i < num_points; ++i)
    {
        int next = (i + 1) % num_points;
        float ex = px[i] + roundness * (mx[i] - px[i]);
        float ey = py[i] + roundness * (my[i] - py[i]);
        float sx_next = px[next] + roundness * (mx[i] - px[next]);
        float sy_next = py[next] + roundness * (my[i] - py[next]);

        rr_renderer_quadratic_curve_to(renderer, px[i], py[i], ex, ey);
        rr_renderer_line_to(renderer, sx_next, sy_next);
    }

    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

struct RockVertex
{
    float x;
    float y;
};

static void rr_draw_rounded_rock_polygon(struct rr_renderer *renderer,
                                          struct RockVertex *pts, int sides,
                                          float roundness, uint32_t fill,
                                          uint32_t stroke, float stroke_width)
{
    rr_renderer_set_fill(renderer, fill);
    if (stroke_width > 0.0f)
    {
        rr_renderer_set_stroke(renderer, stroke);
        rr_renderer_set_line_width(renderer, stroke_width);
        rr_renderer_set_line_join(renderer, roundness > 0.0f ? 1 : 0);
    }

    rr_renderer_begin_path(renderer);

    float mx[16], my[16];
    for (int i = 0; i < sides; ++i)
    {
        int next = (i + 1) % sides;
        mx[i] = (pts[i].x + pts[next].x) / 2.0f;
        my[i] = (pts[i].y + pts[next].y) / 2.0f;
    }

    int prev0 = sides - 1;
    float s0_x = pts[0].x + roundness * (mx[prev0] - pts[0].x);
    float s0_y = pts[0].y + roundness * (my[prev0] - pts[0].y);
    rr_renderer_move_to(renderer, s0_x, s0_y);

    for (int i = 0; i < sides; ++i)
    {
        int next = (i + 1) % sides;
        float ex = pts[i].x + roundness * (mx[i] - pts[i].x);
        float ey = pts[i].y + roundness * (my[i] - pts[i].y);
        float sx_next = pts[next].x + roundness * (mx[i] - pts[next].x);
        float sy_next = pts[next].y + roundness * (my[i] - pts[next].y);

        rr_renderer_quadratic_curve_to(renderer, pts[i].x, pts[i].y, ex, ey);
        rr_renderer_line_to(renderer, sx_next, sy_next);
    }

    rr_renderer_fill(renderer);
    if (stroke_width > 0.0f)
        rr_renderer_stroke(renderer);
}

static void draw_procedural_rock(struct rr_renderer *renderer, float cx,
                                  float cy)
{
    const int sides = 5;
    const float radius = 20.0f;
    const float roughness = 0.00f;
    const float roundness = 0.00f;
    const float seed = 1.0f;

    struct RockVertex outerPts[16];
    struct RockVertex innerPts[16];

    for (int i = 0; i < sides; ++i)
    {
        float angle = (float)i * 2.0f * (float)M_PI / (float)sides;
        float offset = sinf((float)i * 1.7f + seed) *
                       cosf((float)i * 2.3f - seed * 0.5f);

        float r_out = radius * (1.0f + roughness * offset);
        outerPts[i].x = cx + r_out * cosf(angle);
        outerPts[i].y = cy + r_out * sinf(angle);

        float r_in = (radius * 0.80f) * (1.0f + roughness * offset);
        innerPts[i].x = cx + r_in * cosf(angle);
        innerPts[i].y = cy + r_in * sinf(angle);
    }

    rr_draw_rounded_rock_polygon(renderer, outerPts, sides, roundness,
                                 0xff59606b, 0xff393e47, 0.25f);
    rr_draw_rounded_rock_polygon(renderer, innerPts, sides, roundness,
                                 0xff767f8c, 0, 0.0f);
}

static void rr_petal_chitin_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, 0xff5c3d1e);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -1.4021, -15.0352);
    rr_renderer_line_to(renderer, 5.1309, -12.2431);
    rr_renderer_bezier_curve_to(renderer, 6.4172, -11.6923, 7.5659, -10.9344, 8.577, -9.9695);
    rr_renderer_line_to(renderer, 14.5217, -4.2979);
    rr_renderer_bezier_curve_to(renderer, 15.5329, -3.333, 15.7328, -2.2238, 15.1216, -0.9702);
    rr_renderer_line_to(renderer, 11.8932, 5.6587);
    rr_renderer_bezier_curve_to(renderer, 11.282, 6.9123, 10.5026, 8.0519, 9.5551, 9.0776);
    rr_renderer_line_to(renderer, 4.3936, 14.6618);
    rr_renderer_bezier_curve_to(renderer, 3.4461, 15.6874, 2.3598, 15.8622, 1.1347, 15.186);
    rr_renderer_line_to(renderer, -5.6582, 11.4404);
    rr_renderer_bezier_curve_to(renderer, -6.8833, 10.7642, -8.0237, 9.9684, -9.0794, 9.0529);
    rr_renderer_line_to(renderer, -14.7185, 4.1638);
    rr_renderer_bezier_curve_to(renderer, -15.7742, 3.2483, -16.0359, 2.1467, -15.5036, 0.8589);
    rr_renderer_line_to(renderer, -12.2485, -7.016);
    rr_renderer_bezier_curve_to(renderer, -11.7162, -8.3037, -10.9184, -9.401, -9.855, -10.3076);
    rr_renderer_line_to(renderer, -4.9265, -14.5014);
    rr_renderer_bezier_curve_to(renderer, -3.8632, -15.4081, -2.6884, -15.586, -1.4021, -15.0352);
    rr_renderer_line_to(renderer, -1.4021, -15.0352);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffcaa056);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -1.2531, -11.4345);
    rr_renderer_line_to(renderer, 3.9963, -9.7364);
    rr_renderer_bezier_curve_to(renderer, 4.9655, -9.4224, 5.7748, -8.8754, 6.4242, -8.0954);
    rr_renderer_line_to(renderer, 10.3212, -3.4077);
    rr_renderer_bezier_curve_to(renderer, 10.9706, -2.6277, 11.119, -1.7622, 10.7663, -0.8112);
    rr_renderer_line_to(renderer, 8.8636, 4.3133);
    rr_renderer_bezier_curve_to(renderer, 8.5109, 5.2643, 7.9607, 6.0836, 7.2132, 6.7711);
    rr_renderer_line_to(renderer, 3.0374, 10.6155);
    rr_renderer_bezier_curve_to(renderer, 2.2898, 11.3031, 1.4506, 11.4411, 0.5197, 11.0296);
    rr_renderer_line_to(renderer, -4.7297, 8.7123);
    rr_renderer_bezier_curve_to(renderer, -5.6606, 8.3008, -6.491, 7.7411, -7.2207, 7.0333);
    rr_renderer_line_to(renderer, -11.3736, 3.0028);
    rr_renderer_bezier_curve_to(renderer, -12.1033, 2.2949, -12.2867, 1.4674, -11.9237, 0.5203);
    rr_renderer_line_to(renderer, -9.5741, -5.6224);
    rr_renderer_bezier_curve_to(renderer, -9.2112, -6.5695, -8.6266, -7.3527, -7.8205, -7.9719);
    rr_renderer_line_to(renderer, -3.9159, -10.9767);
    rr_renderer_bezier_curve_to(renderer, -3.1098, -11.5959, -2.2222, -11.7485, -1.2531, -11.4345);
    rr_renderer_line_to(renderer, -1.2531, -11.4345);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffdbbf8c);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -2.1331, -9.9616);
    rr_renderer_line_to(renderer, 1.1948, -8.9577);
    rr_renderer_bezier_curve_to(renderer, 1.8092, -8.772, 2.3222, -8.4486, 2.734, -7.9874);
    rr_renderer_line_to(renderer, 5.2045, -5.2159);
    rr_renderer_bezier_curve_to(renderer, 5.6162, -4.7548, 5.7103, -4.2431, 5.4867, -3.6808);
    rr_renderer_line_to(renderer, 4.2805, -0.651);
    rr_renderer_bezier_curve_to(renderer, 4.0568, -0.0888, 3.7081, 0.3956, 3.2341, 0.8021);
    rr_renderer_line_to(renderer, 0.5868, 3.075);
    rr_renderer_bezier_curve_to(renderer, 0.1129, 3.4816, -0.4191, 3.5632, -1.0093, 3.3199);
    rr_renderer_line_to(renderer, -4.3372, 1.9498);
    rr_renderer_bezier_curve_to(renderer, -4.9274, 1.7065, -5.4538, 1.3756, -5.9164, 0.9571);
    rr_renderer_line_to(renderer, -8.5492, -1.4259);
    rr_renderer_bezier_curve_to(renderer, -9.0118, -1.8444, -9.1281, -2.3336, -8.898, -2.8936);
    rr_renderer_line_to(renderer, -7.4084, -6.5253);
    rr_renderer_bezier_curve_to(renderer, -7.1783, -7.0853, -6.8077, -7.5484, -6.2967, -7.9145);
    rr_renderer_line_to(renderer, -3.8213, -9.691);
    rr_renderer_bezier_curve_to(renderer, -3.3103, -10.0571, -2.7475, -10.1473, -2.1331, -9.9616);
    rr_renderer_line_to(renderer, -2.1331, -9.9616);
    rr_renderer_fill(renderer);
}

static void rr_petal_rice_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, 0xffcdd1cc);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -7.9153, -11.427);
    rr_renderer_bezier_curve_to(renderer, -8.4683, -11.427, -8.9845, -11.338, -9.4641, -11.1598);
    rr_renderer_bezier_curve_to(renderer, -9.9436, -10.9816, -10.4101, -10.7678, -10.8637, -10.5183);
    rr_renderer_bezier_curve_to(renderer, -11.3173, -10.2688, -11.7256, -9.937, -12.0884, -9.5227);
    rr_renderer_bezier_curve_to(renderer, -12.4513, -9.1084, -12.7624, -8.6718, -13.0216, -8.213);
    rr_renderer_bezier_curve_to(renderer, -13.2808, -7.7541, -13.4536, -7.2597, -13.54, -6.7296);
    rr_renderer_bezier_curve_to(renderer, -13.6264, -6.1995, -13.6696, -5.6671, -13.6696, -5.1326);
    rr_renderer_bezier_curve_to(renderer, -13.6696, -4.598, -13.5832, -4.0835, -13.4104, -3.589);
    rr_renderer_bezier_curve_to(renderer, -13.2376, -3.0945, -13.0151, -2.6223, -12.7429, -2.1724);
    rr_renderer_bezier_curve_to(renderer, -12.4708, -1.7225, -12.1468, -1.3037, -11.7709, -0.9162);
    rr_renderer_bezier_curve_to(renderer, -11.3951, -0.5286, -10.9782, -0.2235, -10.5203, -0.0007);
    rr_renderer_bezier_curve_to(renderer, -10.0624, 0.222, -9.5915, 0.4225, -9.1077, 0.6006);
    rr_renderer_bezier_curve_to(renderer, -8.6238, 0.7788, -8.1551, 0.986, -7.7015, 1.2221);
    rr_renderer_bezier_curve_to(renderer, -7.2479, 1.4582, -6.8008, 1.7143, -6.3602, 1.9905);
    rr_renderer_bezier_curve_to(renderer, -5.9195, 2.2667, -5.481, 2.5496, -5.0447, 2.8391);
    rr_renderer_bezier_curve_to(renderer, -4.6084, 3.1287, -4.1786, 3.4383, -3.7552, 3.7679);
    rr_renderer_bezier_curve_to(renderer, -3.3318, 4.0976, -2.9258, 4.4629, -2.537, 4.8638);
    rr_renderer_bezier_curve_to(renderer, -2.1482, 5.2647, -1.7745, 5.6723, -1.4159, 6.0866);
    rr_renderer_bezier_curve_to(renderer, -1.0574, 6.5009, -0.7139, 6.9219, -0.3856, 7.3495);
    rr_renderer_bezier_curve_to(renderer, -0.0573, 7.7772, 0.2516, 8.216, 0.541, 8.6659);
    rr_renderer_bezier_curve_to(renderer, 0.8305, 9.1158, 1.1048, 9.568, 1.364, 10.0223);
    rr_renderer_bezier_curve_to(renderer, 1.6232, 10.4767, 1.9428, 10.9088, 2.323, 11.3186);
    rr_renderer_bezier_curve_to(renderer, 2.7032, 11.7285, 3.12, 12.0559, 3.5736, 12.3009);
    rr_renderer_bezier_curve_to(renderer, 4.0272, 12.5459, 4.5046, 12.7286, 5.0057, 12.8488);
    rr_renderer_bezier_curve_to(renderer, 5.5068, 12.9691, 6.0166, 13.0293, 6.535, 13.0293);
    rr_renderer_bezier_curve_to(renderer, 7.0534, 13.0293, 7.561, 12.9624, 8.0578, 12.8288);
    rr_renderer_bezier_curve_to(renderer, 8.5546, 12.6952, 9.0255, 12.4947, 9.4704, 12.2274);
    rr_renderer_bezier_curve_to(renderer, 9.9154, 11.9601, 10.3193, 11.6238, 10.6822, 11.2184);
    rr_renderer_bezier_curve_to(renderer, 11.045, 10.813, 11.3453, 10.3765, 11.5829, 9.9087);
    rr_renderer_bezier_curve_to(renderer, 11.8205, 9.441, 11.9911, 8.9443, 12.0948, 8.4186);
    rr_renderer_bezier_curve_to(renderer, 12.1985, 7.893, 12.2503, 7.3629, 12.2503, 6.8283);
    rr_renderer_bezier_curve_to(renderer, 12.2503, 6.2937, 12.1726, 5.777, 12.017, 5.2781);
    rr_renderer_bezier_curve_to(renderer, 11.8615, 4.7791, 11.665, 4.2958, 11.4274, 3.8281);
    rr_renderer_bezier_curve_to(renderer, 11.1898, 3.3603, 10.9219, 2.9037, 10.6238, 2.4583);
    rr_renderer_bezier_curve_to(renderer, 10.3258, 2.0128, 10.0277, 1.5718, 9.7296, 1.1352);
    rr_renderer_bezier_curve_to(renderer, 9.4315, 0.6986, 9.1291, 0.2599, 8.8224, -0.1812);
    rr_renderer_bezier_curve_to(renderer, 8.5157, -0.6222, 8.1852, -1.0521, 7.831, -1.4708);
    rr_renderer_bezier_curve_to(renderer, 7.4767, -1.8895, 7.1203, -2.3061, 6.7618, -2.7203);
    rr_renderer_bezier_curve_to(renderer, 6.4032, -3.1346, 6.0231, -3.5266, 5.6213, -3.8964);
    rr_renderer_bezier_curve_to(renderer, 5.2196, -4.2661, 4.8156, -4.6381, 4.4096, -5.0123);
    rr_renderer_bezier_curve_to(renderer, 4.0035, -5.3865, 3.5931, -5.7429, 3.1784, -6.0814);
    rr_renderer_bezier_curve_to(renderer, 2.7636, -6.42, 2.336, -6.7273, 1.8953, -7.0035);
    rr_renderer_bezier_curve_to(renderer, 1.4547, -7.2797, 1.0205, -7.5715, 0.5929, -7.8789);
    rr_renderer_bezier_curve_to(renderer, 0.1652, -8.1863, -0.2755, -8.4624, -0.7291, -8.7075);
    rr_renderer_bezier_curve_to(renderer, -1.1827, -8.9525, -1.6363, -9.1975, -2.0899, -9.4425);
    rr_renderer_bezier_curve_to(renderer, -2.5435, -9.6875, -3.01, -9.9013, -3.4895, -10.084);
    rr_renderer_bezier_curve_to(renderer, -3.969, -10.2666, -4.4421, -10.4648, -4.9086, -10.6787);
    rr_renderer_bezier_curve_to(renderer, -5.3752, -10.8925, -5.8547, -11.0707, -6.3472, -11.2132);
    rr_renderer_bezier_curve_to(renderer, -6.8397, -11.3558, -7.3624, -11.427, -7.9153, -11.427);
    rr_renderer_line_to(renderer, -7.9153, -11.427);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -7.5375, -9.4894);
    rr_renderer_bezier_curve_to(renderer, -7.9824, -9.5339, -8.4101, -9.4894, -8.8205, -9.3557);
    rr_renderer_bezier_curve_to(renderer, -9.2309, -9.2221, -9.6219, -9.0417, -9.9934, -8.8145);
    rr_renderer_bezier_curve_to(renderer, -10.3649, -8.5873, -10.6846, -8.2911, -10.9524, -7.9258);
    rr_renderer_bezier_curve_to(renderer, -11.2202, -7.5605, -11.4341, -7.1707, -11.5939, -6.7564);
    rr_renderer_bezier_curve_to(renderer, -11.7538, -6.3421, -11.8337, -5.8967, -11.8337, -5.42);
    rr_renderer_bezier_curve_to(renderer, -11.8337, -4.9434, -11.7689, -4.4934, -11.6393, -4.0702);
    rr_renderer_bezier_curve_to(renderer, -11.5097, -3.647, -11.298, -3.2572, -11.0042, -2.9009);
    rr_renderer_bezier_curve_to(renderer, -10.7105, -2.5445, -10.38, -2.2438, -10.0128, -1.9988);
    rr_renderer_bezier_curve_to(renderer, -9.6456, -1.7538, -9.2633, -1.5489, -8.8659, -1.384);
    rr_renderer_bezier_curve_to(renderer, -8.4684, -1.2192, -8.0731, -1.0477, -7.68, -0.8695);
    rr_renderer_bezier_curve_to(renderer, -7.2869, -0.6913, -6.8981, -0.502, -6.5136, -0.3016);
    rr_renderer_bezier_curve_to(renderer, -6.1292, -0.1011, -5.7468, 0.1061, -5.3667, 0.3199);
    rr_renderer_bezier_curve_to(renderer, -4.9865, 0.5337, -4.615, 0.7609, -4.2521, 1.0014);
    rr_renderer_bezier_curve_to(renderer, -3.8892, 1.242, -3.5307, 1.5004, -3.1764, 1.7766);
    rr_renderer_bezier_curve_to(renderer, -2.8222, 2.0528, -2.4744, 2.3445, -2.1332, 2.6519);
    rr_renderer_bezier_curve_to(renderer, -1.7919, 2.9593, -1.4571, 3.2823, -1.1288, 3.6208);
    rr_renderer_bezier_curve_to(renderer, -0.8005, 3.9594, -0.4721, 4.3002, -0.1438, 4.6432);
    rr_renderer_bezier_curve_to(renderer, 0.1845, 4.9862, 0.4826, 5.3381, 0.7504, 5.6989);
    rr_renderer_bezier_curve_to(renderer, 1.0183, 6.0598, 1.2775, 6.4273, 1.528, 6.8015);
    rr_renderer_bezier_curve_to(renderer, 1.7786, 7.1757, 2.0313, 7.5476, 2.2862, 7.9174);
    rr_renderer_bezier_curve_to(renderer, 2.541, 8.2871, 2.7786, 8.6658, 2.999, 9.0533);
    rr_renderer_bezier_curve_to(renderer, 3.2193, 9.4409, 3.4936, 9.7906, 3.8219, 10.1024);
    rr_renderer_bezier_curve_to(renderer, 4.1502, 10.4142, 4.5174, 10.6459, 4.9235, 10.7973);
    rr_renderer_bezier_curve_to(renderer, 5.3296, 10.9488, 5.7551, 11.0468, 6.2001, 11.0913);
    rr_renderer_bezier_curve_to(renderer, 6.645, 11.1359, 7.0813, 11.1092, 7.509, 11.0112);
    rr_renderer_bezier_curve_to(renderer, 7.9367, 10.9132, 8.3298, 10.735, 8.6884, 10.4766);
    rr_renderer_bezier_curve_to(renderer, 9.0469, 10.2182, 9.3623, 9.9153, 9.6345, 9.5678);
    rr_renderer_bezier_curve_to(renderer, 9.9066, 9.2204, 10.1118, 8.835, 10.2501, 8.4118);
    rr_renderer_bezier_curve_to(renderer, 10.3883, 7.9886, 10.4574, 7.5387, 10.4574, 7.0621);
    rr_renderer_bezier_curve_to(renderer, 10.4574, 6.5854, 10.384, 6.1377, 10.2371, 5.719);
    rr_renderer_bezier_curve_to(renderer, 10.0902, 5.3002, 9.898, 4.9015, 9.6604, 4.5229);
    rr_renderer_bezier_curve_to(renderer, 9.4228, 4.1442, 9.1938, 3.7634, 8.9735, 3.3803);
    rr_renderer_bezier_curve_to(renderer, 8.7532, 2.9972, 8.5177, 2.6207, 8.2672, 2.251);
    rr_renderer_bezier_curve_to(renderer, 8.0166, 1.8812, 7.7574, 1.5137, 7.4896, 1.1484);
    rr_renderer_bezier_curve_to(renderer, 7.2217, 0.7832, 6.9539, 0.4179, 6.6861, 0.0526);
    rr_renderer_bezier_curve_to(renderer, 6.4182, -0.3127, 6.1202, -0.6646, 5.7918, -1.0032);
    rr_renderer_bezier_curve_to(renderer, 5.4635, -1.3417, 5.1352, -1.6803, 4.8069, -2.0188);
    rr_renderer_bezier_curve_to(renderer, 4.4786, -2.3574, 4.1438, -2.6804, 3.8025, -2.9877);
    rr_renderer_bezier_curve_to(renderer, 3.4612, -3.2951, 3.1199, -3.6025, 2.7786, -3.9099);
    rr_renderer_bezier_curve_to(renderer, 2.4374, -4.2172, 2.0896, -4.509, 1.7354, -4.7852);
    rr_renderer_bezier_curve_to(renderer, 1.3811, -5.0614, 1.0204, -5.322, 0.6532, -5.567);
    rr_renderer_bezier_curve_to(renderer, 0.286, -5.812, -0.0812, -6.057, -0.4484, -6.302);
    rr_renderer_bezier_curve_to(renderer, -0.8156, -6.547, -1.1893, -6.7765, -1.5694, -6.9903);
    rr_renderer_bezier_curve_to(renderer, -1.9496, -7.2041, -2.3297, -7.4179, -2.7099, -7.6318);
    rr_renderer_bezier_curve_to(renderer, -3.09, -7.8456, -3.4745, -8.0416, -3.8633, -8.2198);
    rr_renderer_bezier_curve_to(renderer, -4.2521, -8.398, -4.6496, -8.5628, -5.0556, -8.7143);
    rr_renderer_bezier_curve_to(renderer, -5.4617, -8.8657, -5.8656, -9.0216, -6.2674, -9.182);
    rr_renderer_bezier_curve_to(renderer, -6.6691, -9.3424, -7.0925, -9.4448, -7.5375, -9.4894);
    rr_renderer_line_to(renderer, -7.5375, -9.4894);
    rr_renderer_fill(renderer);
}

static void rr_petal_corn_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_stroke(renderer, 0xffcfb914);
    rr_renderer_set_line_width(renderer, 4);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffffe419);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -13.9377, 13.6901);
    rr_renderer_bezier_curve_to(renderer, -13.9377, 13.6901, -20.1964, -2.6777, -20.3071, -8.5038);
    rr_renderer_bezier_curve_to(renderer, -20.4178, -14.3299, -17.4174, -13.2438, -14.4913, -15.4403);
    rr_renderer_bezier_curve_to(renderer, -11.5652, -17.6367, -9.447, -18.7596, -5.6767, -19.4859);
    rr_renderer_bezier_curve_to(renderer, -1.9064, -20.2123, 0.5927, -20.1845, 4.3602, -19.072);
    rr_renderer_bezier_curve_to(renderer, 8.1278, -17.9595, 10.3382, -16.6937, 13.1611, -13.9235);
    rr_renderer_bezier_curve_to(renderer, 15.9839, -11.1533, 17.2911, -8.9671, 18.4743, -5.2211);
    rr_renderer_bezier_curve_to(renderer, 19.6575, -1.4752, 19.7323, 1.0229, 19.0771, 4.8062);
    rr_renderer_bezier_curve_to(renderer, 18.4218, 8.5896, 17.3389, 10.7285, 15.198, 13.6954);
    rr_renderer_bezier_curve_to(renderer, 13.057, 16.6623, 14.1993, 19.6418, 8.3722, 19.6407);
    rr_renderer_bezier_curve_to(renderer, 2.545, 19.6397, -13.9377, 13.6901, -13.9377, 13.6901);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

static void rr_petal_shovel_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_stroke(renderer, 0xff654b18);
    rr_renderer_set_line_width(renderer, 2);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_fill(renderer, 0xff7d5b1e);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -10.7789, 8.3346);
    rr_renderer_bezier_curve_to(renderer, -10.8383, 8.2757, -10.7307, 8.108, -10.4562, 7.8315);
    rr_renderer_line_to(renderer, 5.1927, -7.9281);
    rr_renderer_bezier_curve_to(renderer, 5.4673, -8.2046, 5.5848, -8.3625, 5.5452, -8.4018);
    rr_renderer_line_to(renderer, 3.2893, -10.6418);
    rr_renderer_bezier_curve_to(renderer, 3.2497, -10.6811, 3.3195, -10.7217, 3.4985, -10.7635);
    rr_renderer_line_to(renderer, 13.7059, -13.1473);
    rr_renderer_bezier_curve_to(renderer, 13.885, -13.1891, 13.9542, -13.1203, 13.9137, -12.941);
    rr_renderer_line_to(renderer, 11.6019, -2.717);
    rr_renderer_bezier_curve_to(renderer, 11.5614, -2.5377, 11.5213, -2.4676, 11.4817, -2.5069);
    rr_renderer_line_to(renderer, 9.2258, -4.747);
    rr_renderer_bezier_curve_to(renderer, 9.1863, -4.7863, 9.0292, -4.6677, 8.7547, -4.3912);
    rr_renderer_line_to(renderer, -6.8942, 11.3684);
    rr_renderer_bezier_curve_to(renderer, -7.1688, 11.6449, -7.3357, 11.7537, -7.3951, 11.6947);
    rr_renderer_line_to(renderer, -10.7789, 8.3346);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xff454545);
    rr_renderer_set_line_width(renderer, 3);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_fill(renderer, 0xff555555);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 7.467, -6.7727);
    rr_renderer_bezier_curve_to(renderer, 7.467, -6.7727, 1.5913, -9.8055, 0.8671, -11.6885);
    rr_renderer_bezier_curve_to(renderer, 0.1428, -13.5715, 2.3331, -14.4458, 3.8458, -16.1876);
    rr_renderer_bezier_curve_to(renderer, 5.3585, -17.9294, 6.417, -18.9788, 8.4305, -20.3974);
    rr_renderer_bezier_curve_to(renderer, 10.444, -21.8159, 11.7592, -22.5595, 13.9134, -23.2805);
    rr_renderer_bezier_curve_to(renderer, 16.0675, -24.0015, 17.3567, -24.2123, 19.2011, -24.0024);
    rr_renderer_bezier_curve_to(renderer, 21.0454, -23.7926, 22.0045, -23.3768, 23.135, -22.2311);
    rr_renderer_bezier_curve_to(renderer, 24.2654, -21.0854, 24.6681, -20.1207, 24.8532, -18.2737);
    rr_renderer_bezier_curve_to(renderer, 25.0382, -16.4267, 24.81, -15.1404, 24.0601, -12.9962);
    rr_renderer_bezier_curve_to(renderer, 23.3101, -10.852, 22.549, -9.5469, 21.1034, -7.5527);
    rr_renderer_bezier_curve_to(renderer, 19.6579, -5.5584, 18.5943, -4.5141, 16.8323, -3.025);
    rr_renderer_bezier_curve_to(renderer, 15.0703, -1.536, 14.1666, 0.6423, 12.2935, -0.1072);
    rr_renderer_bezier_curve_to(renderer, 10.4205, -0.8567, 7.467, -6.7727, 7.467, -6.7727);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xff454545);
    rr_renderer_set_line_width(renderer, 1.5);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_fill(renderer, 0xff555555);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -12.3933, 6.7139);
    rr_renderer_bezier_curve_to(renderer, -11.7065, 6.0358, -10.7433, 6.3245, -9.5034, 7.58);
    rr_renderer_line_to(renderer, -7.0238, 10.0911);
    rr_renderer_bezier_curve_to(renderer, -5.784, 11.3467, -5.5075, 12.3135, -6.1942, 12.9916);
    rr_renderer_line_to(renderer, -7.5677, 14.3479);
    rr_renderer_bezier_curve_to(renderer, -8.2545, 15.0261, -9.2178, 14.7373, -10.4576, 13.4818);
    rr_renderer_line_to(renderer, -12.9372, 10.9707);
    rr_renderer_bezier_curve_to(renderer, -14.177, 9.7152, -14.4535, 8.7483, -13.7668, 8.0702);
    rr_renderer_line_to(renderer, -12.3933, 6.7139);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

static void rr_petal_crown_paint(struct rr_renderer *renderer, uint32_t stroke,
                                 uint32_t fill, uint8_t hell)
{
    if (hell)
    {
        rr_renderer_set_stroke(renderer, 0xffb21a19);
    }
    else
    {
        rr_renderer_set_stroke(renderer, stroke);
    }
    rr_renderer_set_line_width(renderer, 2);
    rr_renderer_set_line_join(renderer, 1);
    if (hell)
    {
        rr_renderer_set_fill(renderer, 0xffdf1f20);
    }
    else
    {
        rr_renderer_set_fill(renderer, fill);
    }
    rr_renderer_begin_path(renderer);
    if (hell)
    {
        rr_renderer_move_to(renderer, -29.4397, -17.3751);
        rr_renderer_bezier_curve_to(renderer, -29.6136, -18.853, -30.0285, -18.5087, -29.0644, -17.3751);
    }
    else
    {
        rr_renderer_move_to(renderer, -25.5058, -3.5739);
        rr_renderer_bezier_curve_to(renderer, -25.6797, -5.0519, -25.2845, -5.224, -24.3204, -4.0904);
    }
    rr_renderer_line_to(renderer, -17.5718, 3.8453);
    rr_renderer_bezier_curve_to(renderer, -16.6077, 4.979, -16.5208, 5.718, -17.311, 6.0623);
    rr_renderer_line_to(renderer, -22.8428, 8.4725);
    rr_renderer_bezier_curve_to(renderer, -23.633, 8.8169, -24.1151, 8.25, -24.2889, 6.772);
    if (hell)
    {
        rr_renderer_line_to(renderer, -29.4397, -17.3751);
    }
    else
    {
        rr_renderer_line_to(renderer, -25.5058, -3.5739);
    }
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    if (hell)
    {
        rr_renderer_set_stroke(renderer, 0xffb21a19);
    }
    else
    {
        rr_renderer_set_stroke(renderer, stroke);
    }
    rr_renderer_set_line_width(renderer, 2);
    rr_renderer_set_line_join(renderer, 1);
    if (hell)
    {
        rr_renderer_set_fill(renderer, 0xffdf1f20);
    }
    else
    {
        rr_renderer_set_fill(renderer, fill);
    }
    rr_renderer_begin_path(renderer);
    if (hell)
    {
        rr_renderer_move_to(renderer, 32.9822, -18.8202);
        rr_renderer_bezier_curve_to(renderer, 33.9462, -19.9539, 33.1532, -19.9792, 32.9794, -18.5012);
    }
    else
    {
        rr_renderer_move_to(renderer, 25.5608, -5.6638);
        rr_renderer_bezier_curve_to(renderer, 26.5248, -6.7976, 26.92, -6.6254, 26.7462, -5.1474);
    }
    rr_renderer_line_to(renderer, 25.53, 5.1986);
    rr_renderer_bezier_curve_to(renderer, 25.3562, 6.6766, 24.8742, 7.2435, 24.0839, 6.8992);
    rr_renderer_line_to(renderer, 18.552, 4.4892);
    rr_renderer_bezier_curve_to(renderer, 17.7617, 4.145, 17.8486, 3.406, 18.8126, 2.2722);
    if (hell)
    {
        rr_renderer_line_to(renderer, 32.9822, -18.8202);
    }
    else
    {
        rr_renderer_line_to(renderer, 25.5608, -5.6638);
    }
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    if (hell)
    {
        rr_renderer_set_stroke(renderer, 0xffb21a19);
    }
    else
    {
        rr_renderer_set_stroke(renderer, stroke);
    }
    rr_renderer_set_line_width(renderer, 2);
    rr_renderer_set_line_join(renderer, 1);
    if (hell)
    {
        rr_renderer_set_fill(renderer, 0xffdf1f20);
    }
    else
    {
        rr_renderer_set_fill(renderer, fill);
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -16.9721, -3.5376);
    rr_renderer_bezier_curve_to(renderer, -17.1595, -3.3848, -13.288, -0.1455, -13.2646, 0.0664);
    rr_renderer_line_to(renderer, -16.0772, 0.1951);
    rr_renderer_bezier_curve_to(renderer, -16.0538, 0.407, -19.8629, -2.9932, -18.5503, 1.825);
    rr_renderer_line_to(renderer, -18.5503, 1.825);
    rr_renderer_bezier_curve_to(renderer, -17.2378, 6.6431, -16.4528, 9.0522, -16.1951, 9.0522);
    rr_renderer_line_to(renderer, -16.1951, 9.0522);
    rr_renderer_bezier_curve_to(renderer, -15.9375, 9.0522, -15.211, 8.8395, -14.0156, 8.4143);
    rr_renderer_line_to(renderer, -14.0156, 8.4143);
    rr_renderer_bezier_curve_to(renderer, -12.8202, 7.989, -11.7184, 7.6704, -10.7103, 7.4585);
    rr_renderer_line_to(renderer, -10.7103, 7.4585);
    rr_renderer_bezier_curve_to(renderer, -9.7023, 7.2466, -8.6245, 7.0649, -7.4769, 6.9135);
    rr_renderer_line_to(renderer, -7.4769, 6.9135);
    rr_renderer_bezier_curve_to(renderer, -6.3294, 6.7621, -5.052, 6.641, -3.6447, 6.5502);
    rr_renderer_line_to(renderer, -3.6447, 6.5502);
    rr_renderer_bezier_curve_to(renderer, -2.2375, 6.4594, -0.8542, 6.414, 0.5052, 6.414);
    rr_renderer_line_to(renderer, 0.5052, 6.414);
    rr_renderer_bezier_curve_to(renderer, 1.8646, 6.414, 3.5284, 6.4896, 5.4966, 6.641);
    rr_renderer_line_to(renderer, 5.4966, 6.641);
    rr_renderer_bezier_curve_to(renderer, 7.4649, 6.7924, 9.1287, 6.9892, 10.488, 7.2314);
    rr_renderer_line_to(renderer, 10.488, 7.2314);
    rr_renderer_bezier_curve_to(renderer, 11.8474, 7.4736, 12.9491, 7.7159, 13.7933, 7.9581);
    rr_renderer_line_to(renderer, 13.7933, 7.9581);
    rr_renderer_bezier_curve_to(renderer, 14.6374, 8.2003, 15.3405, 8.4432, 15.9026, 8.6868);
    rr_renderer_line_to(renderer, 15.9026, 8.6868);
    rr_renderer_bezier_curve_to(renderer, 16.4646, 8.9304, 16.8276, 9.0522, 16.9916, 9.0522);
    rr_renderer_line_to(renderer, 16.9916, 9.0522);
    rr_renderer_bezier_curve_to(renderer, 17.1555, 9.0522, 17.9054, 6.5977, 19.2414, 1.6887);
    rr_renderer_line_to(renderer, 19.2414, 1.6887);
    rr_renderer_bezier_curve_to(renderer, 20.5773, -3.2202, 14.8614, 1.0885, 14.8614, 0.9674);
    rr_renderer_line_to(renderer, 14.8614, -0.4485);
    rr_renderer_bezier_curve_to(renderer, 14.8614, -0.5696, 16.7108, -0.167, 16.5234, -0.3197);
    rr_renderer_line_to(renderer, 16.012, -1.3495);
    rr_renderer_bezier_curve_to(renderer, 15.8247, -1.5022, 19.5352, -4.7836, 17.2391, -1.3582);
    rr_renderer_line_to(renderer, 17.2391, -1.3582);
    rr_renderer_bezier_curve_to(renderer, 14.9429, 2.0672, 13.689, 3.901, 13.4771, 4.1432);
    rr_renderer_line_to(renderer, 13.4771, 4.1432);
    rr_renderer_bezier_curve_to(renderer, 13.2653, 4.3854, 12.9018, 2.0369, 12.3866, -2.9023);
    rr_renderer_line_to(renderer, 12.3866, -2.9023);
    rr_renderer_bezier_curve_to(renderer, 11.8713, -7.8416, 11.5903, -10.3869, 11.5435, -10.5383);
    rr_renderer_line_to(renderer, 11.5435, -10.5383);
    rr_renderer_bezier_curve_to(renderer, 11.4966, -10.6896, 11.3093, -10.7956, 10.9814, -10.8562);
    rr_renderer_line_to(renderer, 10.9814, -10.8562);
    rr_renderer_bezier_curve_to(renderer, 10.6536, -10.9167, 9.5752, -8.6749, 7.7464, -4.1306);
    rr_renderer_line_to(renderer, 7.7464, -4.1306);
    rr_renderer_bezier_curve_to(renderer, 5.9176, 0.4137, 4.9681, 2.7312, 4.8978, 2.822);
    rr_renderer_line_to(renderer, 4.8978, 2.822);
    rr_renderer_bezier_curve_to(renderer, 4.8276, 2.9129, 4.6754, 2.5344, 4.4412, 1.6867);
    rr_renderer_line_to(renderer, 4.4412, 1.6867);
    rr_renderer_bezier_curve_to(renderer, 4.207, 0.8389, 3.5507, -1.9183, 2.4724, -6.5851);
    rr_renderer_line_to(renderer, 2.4724, -6.5851);
    rr_renderer_bezier_curve_to(renderer, 1.394, -11.2518, 0.6792, -13.5852, 0.328, -13.5852);
    rr_renderer_line_to(renderer, 0.328, -13.5852);
    rr_renderer_bezier_curve_to(renderer, -0.0233, -13.5852, -0.7967, -10.9945, -1.9921, -5.813);
    rr_renderer_line_to(renderer, -1.9921, -5.813);
    rr_renderer_bezier_curve_to(renderer, -3.1875, -0.6316, -3.8438, 2.1257, -3.9609, 2.4587);
    rr_renderer_line_to(renderer, -3.9609, 2.4587);
    rr_renderer_bezier_curve_to(renderer, -4.078, 2.7918, -5.0861, 0.6407, -6.9851, -3.9944);
    rr_renderer_line_to(renderer, -6.9851, -3.9944);
    rr_renderer_bezier_curve_to(renderer, -8.8842, -8.6295, -9.9977, -10.9167, -10.3255, -10.8562);
    rr_renderer_line_to(renderer, -10.3255, -10.8562);
    rr_renderer_bezier_curve_to(renderer, -10.6534, -10.7956, -10.8759, -10.3566, -10.993, -9.5391);
    rr_renderer_line_to(renderer, -10.993, -9.5391);
    rr_renderer_bezier_curve_to(renderer, -11.1101, -8.7217, -11.3794, -6.1915, -11.8009, -1.9486);
    rr_renderer_line_to(renderer, -11.8009, -1.9486);
    rr_renderer_bezier_curve_to(renderer, -12.2224, 2.2943, -12.4566, 4.4308, -12.5035, 4.4611);
    rr_renderer_line_to(renderer, -12.5035, 4.4611);
    rr_renderer_bezier_curve_to(renderer, -12.5503, 4.4914, -13.816, 2.6727, -16.3005, -0.9949);
    rr_renderer_line_to(renderer, -16.3005, -0.9949);
    rr_renderer_bezier_curve_to(renderer, -18.7851, -4.6625, -12.8215, 2.6166, -13.0089, 2.7694);
    rr_renderer_line_to(renderer, -16.9721, -3.5376);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    if (hell)
    {
        rr_renderer_set_stroke(renderer, 0xffb21a19);
    }
    else
    {
        rr_renderer_set_stroke(renderer, stroke);
    }
    rr_renderer_set_line_width(renderer, 2.5);
    rr_renderer_set_line_join(renderer, 1);
    if (hell)
    {
        rr_renderer_set_fill(renderer, 0xffdf1f20);
    }
    else
    {
        rr_renderer_set_fill(renderer, fill);
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -33.2827, -4.8679);
    rr_renderer_bezier_curve_to(renderer, -33.5861, -4.6689, -33.7188, -4.4312, -33.6809, -4.155);
    rr_renderer_line_to(renderer, -33.6809, -4.155);
    rr_renderer_bezier_curve_to(renderer, -33.643, -3.8788, -32.5613, -0.6013, -30.4358, 5.6775);
    rr_renderer_line_to(renderer, -30.4358, 5.6775);
    rr_renderer_bezier_curve_to(renderer, -28.3104, 11.9564, -27.0391, 15.0958, -26.622, 15.0958);
    rr_renderer_line_to(renderer, -26.622, 15.0958);
    rr_renderer_bezier_curve_to(renderer, -26.2048, 15.0958, -25.0283, 14.8188, -23.0925, 14.2646);
    rr_renderer_line_to(renderer, -23.0925, 14.2646);
    rr_renderer_bezier_curve_to(renderer, -21.1567, 13.7104, -19.3726, 13.2952, -17.7401, 13.019);
    rr_renderer_line_to(renderer, -17.7401, 13.019);
    rr_renderer_bezier_curve_to(renderer, -16.1077, 12.7428, -14.3624, 12.5061, -12.5041, 12.3088);
    rr_renderer_line_to(renderer, -12.5041, 12.3088);
    rr_renderer_bezier_curve_to(renderer, -10.6459, 12.1115, -8.5773, 11.9537, -6.2985, 11.8354);
    rr_renderer_line_to(renderer, -6.2985, 11.8354);
    rr_renderer_bezier_curve_to(renderer, -4.0196, 11.717, -1.7795, 11.6578, 0.4217, 11.6578);
    rr_renderer_line_to(renderer, 0.4217, 11.6578);
    rr_renderer_bezier_curve_to(renderer, 2.623, 11.6578, 5.3173, 11.7564, 8.5046, 11.9537);
    rr_renderer_line_to(renderer, 8.5046, 11.9537);
    rr_renderer_bezier_curve_to(renderer, 11.6919, 12.151, 14.3862, 12.4075, 16.5875, 12.7231);
    rr_renderer_line_to(renderer, 16.5875, 12.7231);
    rr_renderer_bezier_curve_to(renderer, 18.7887, 13.0388, 20.5729, 13.3544, 21.9398, 13.67);
    rr_renderer_line_to(renderer, 21.9398, 13.67);
    rr_renderer_bezier_curve_to(renderer, 23.3068, 13.9857, 24.4454, 14.3022, 25.3555, 14.6197);
    rr_renderer_line_to(renderer, 25.3555, 14.6197);
    rr_renderer_bezier_curve_to(renderer, 26.2657, 14.9371, 26.8535, 15.0958, 27.119, 15.0958);
    rr_renderer_line_to(renderer, 27.119, 15.0958);
    rr_renderer_bezier_curve_to(renderer, 27.3844, 15.0958, 28.5988, 11.8972, 30.7622, 5.5);
    rr_renderer_line_to(renderer, 30.7622, 5.5);
    rr_renderer_bezier_curve_to(renderer, 32.9256, -0.8972, 34.0072, -4.1748, 34.0072, -4.3326);
    rr_renderer_line_to(renderer, 34.0072, -4.3326);
    rr_renderer_bezier_curve_to(renderer, 34.0072, -4.4904, 33.8555, -4.6689, 33.5522, -4.8679);
    rr_renderer_line_to(renderer, 33.5522, -4.8679);
    rr_renderer_bezier_curve_to(renderer, 33.2488, -5.067, 31.238, -2.9346, 27.5197, 1.5293);
    rr_renderer_line_to(renderer, 27.5197, 1.5293);
    rr_renderer_bezier_curve_to(renderer, 23.8015, 5.9932, 21.7709, 8.383, 21.4279, 8.6986);
    rr_renderer_line_to(renderer, 21.4279, 8.6986);
    rr_renderer_bezier_curve_to(renderer, 21.0848, 9.0143, 20.4962, 5.9537, 19.6618, -0.483);
    rr_renderer_line_to(renderer, 19.6618, -0.483);
    if (hell)
    {
        rr_renderer_bezier_curve_to(renderer, 18.8275, -6.9196, 19.1541, -10.116, 19.0783, -10.3133);
        rr_renderer_line_to(renderer, 19.0783, -10.5129);
        rr_renderer_bezier_curve_to(renderer, 19.0024, -10.7102, 35.2578, -30.7726, 34.7269, -30.8515);
        rr_renderer_line_to(renderer, 13.5825, -15.3389);
        rr_renderer_bezier_curve_to(renderer, 13.0516, -15.4178, 15.1093, -8.0056, 12.1478, -2.0836);
    }
    else
    {
        rr_renderer_bezier_curve_to(renderer, 18.8275, -6.9196, 18.3724, -10.2366, 18.2966, -10.4339);
        rr_renderer_line_to(renderer, 18.2966, -10.4339);
        rr_renderer_bezier_curve_to(renderer, 18.2208, -10.6312, 17.9174, -10.7693, 17.3864, -10.8482);
        rr_renderer_line_to(renderer, 17.3864, -10.8482);
        rr_renderer_bezier_curve_to(renderer, 16.8555, -10.9271, 15.1093, -8.0056, 12.1478, -2.0836);
    }
    rr_renderer_line_to(renderer, 12.1478, -2.0836);
    rr_renderer_bezier_curve_to(renderer, 9.1864, 3.8384, 7.6487, 6.8585, 7.535, 6.9769);
    rr_renderer_line_to(renderer, 7.535, 6.9769);
    rr_renderer_bezier_curve_to(renderer, 7.4212, 7.0953, 7.1747, 6.6021, 6.7955, 5.4973);
    rr_renderer_line_to(renderer, 6.7955, 5.4973);
    rr_renderer_bezier_curve_to(renderer, 6.4162, 4.3925, 5.3535, 0.7994, 3.6073, -5.2822);
    rr_renderer_line_to(renderer, 3.6073, -5.2822);
    rr_renderer_bezier_curve_to(renderer, 1.8611, -11.3638, 0.7036, -14.4046, 0.1347, -14.4046);
    rr_renderer_line_to(renderer, 0.1347, -14.4046);
    rr_renderer_bezier_curve_to(renderer, -0.4341, -14.4046, -1.6865, -11.0284, -3.6223, -4.2761);
    rr_renderer_line_to(renderer, -3.6223, -4.2761);
    rr_renderer_bezier_curve_to(renderer, -5.5581, 2.4762, -6.6208, 6.0694, -6.8104, 6.5034);
    rr_renderer_line_to(renderer, -6.8104, 6.5034);
    rr_renderer_bezier_curve_to(renderer, -7, 6.9374, -8.6325, 4.1343, -11.7077, -1.9061);
    rr_renderer_line_to(renderer, -11.7077, -1.9061);
    if (hell)
    {
        rr_renderer_bezier_curve_to(renderer, -14.783, -7.9464, -11.3756, -15.1002, -11.9065, -15.0213);
        rr_renderer_line_to(renderer, -33.4834, -30.749);
        rr_renderer_bezier_curve_to(renderer, -34.0143, -30.67, -18.0082, -10.1972, -18.1978, -9.1319);
    }
    else
    {
        rr_renderer_bezier_curve_to(renderer, -14.783, -7.9464, -16.586, -10.9271, -17.117, -10.8482);
        rr_renderer_line_to(renderer, -17.117, -10.8482);
        rr_renderer_bezier_curve_to(renderer, -17.6479, -10.7693, -18.0082, -10.1972, -18.1978, -9.1319);
    }
    rr_renderer_line_to(renderer, -18.1978, -9.1319);
    rr_renderer_bezier_curve_to(renderer, -18.3874, -8.0665, -18.8235, -4.7693, -19.5061, 0.7599);
    rr_renderer_line_to(renderer, -19.5061, 0.7599);
    rr_renderer_bezier_curve_to(renderer, -20.1888, 6.2891, -20.568, 9.0734, -20.6438, 9.1129);
    rr_renderer_line_to(renderer, -20.6438, 9.1129);
    rr_renderer_bezier_curve_to(renderer, -20.7197, 9.1524, -22.7693, 6.7823, -26.7926, 2.0028);
    rr_renderer_line_to(renderer, -26.7926, 2.0028);
    rr_renderer_bezier_curve_to(renderer, -30.8159, -2.7768, -32.9793, -5.067, -33.2827, -4.8679);
    rr_renderer_line_to(renderer, -33.2827, -4.8679);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -24.2144, 6.8711);
    rr_renderer_bezier_curve_to(renderer, -23.2361, 6.8711, -22.4431, 7.693, -22.4431, 8.7068);
    rr_renderer_bezier_curve_to(renderer, -22.4431, 9.7207, -23.2361, 10.5426, -24.2144, 10.5426);
    rr_renderer_bezier_curve_to(renderer, -25.1928, 10.5426, -25.9858, 9.7207, -25.9858, 8.7068);
    rr_renderer_bezier_curve_to(renderer, -25.9858, 7.693, -25.1928, 6.8711, -24.2144, 6.8711);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.2052, -9.2152);
    rr_renderer_bezier_curve_to(renderer, 0.278, -9.3679, 0.3508, -9.3679, 0.4236, -9.2152);
    rr_renderer_line_to(renderer, 2.3892, -5.0928);
    rr_renderer_bezier_curve_to(renderer, 2.462, -4.9401, 2.462, -4.7875, 2.3892, -4.6348);
    rr_renderer_line_to(renderer, 0.4236, -0.5124);
    rr_renderer_bezier_curve_to(renderer, 0.3508, -0.3597, 0.278, -0.3597, 0.2052, -0.5124);
    rr_renderer_line_to(renderer, -1.7604, -4.6348);
    rr_renderer_bezier_curve_to(renderer, -1.8332, -4.7875, -1.8332, -4.9401, -1.7604, -5.0928);
    rr_renderer_line_to(renderer, 0.2052, -9.2152);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -15.875, -4.9846);
    rr_renderer_bezier_curve_to(renderer, -15.83, -5.1477, -15.7583, -5.1604, -15.66, -5.0227);
    rr_renderer_line_to(renderer, -13.0062, -1.3059);
    rr_renderer_bezier_curve_to(renderer, -12.9079, -1.1682, -12.8813, -1.0179, -12.9263, -0.8548);
    rr_renderer_line_to(renderer, -14.1436, 3.547);
    rr_renderer_bezier_curve_to(renderer, -14.1887, 3.71, -14.2604, 3.7227, -14.3587, 3.585);
    rr_renderer_line_to(renderer, -17.0125, -0.1318);
    rr_renderer_bezier_curve_to(renderer, -17.1108, -0.2695, -17.1374, -0.4198, -17.0923, -0.5828);
    rr_renderer_line_to(renderer, -15.875, -4.9846);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 16.2427, -4.9994);
    rr_renderer_bezier_curve_to(renderer, 16.3403, -5.1375, 16.412, -5.1252, 16.4579, -4.9624);
    rr_renderer_line_to(renderer, 17.6969, -0.5666);
    rr_renderer_bezier_curve_to(renderer, 17.7428, -0.4038, 17.7169, -0.2534, 17.6193, -0.1152);
    rr_renderer_line_to(renderer, 14.9838, 3.6146);
    rr_renderer_bezier_curve_to(renderer, 14.8862, 3.7528, 14.8144, 3.7404, 14.7685, 3.5776);
    rr_renderer_line_to(renderer, 13.5296, -0.8181);
    rr_renderer_bezier_curve_to(renderer, 13.4837, -0.9809, 13.5096, -1.1314, 13.6072, -1.2695);
    rr_renderer_line_to(renderer, 16.2427, -4.9994);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.3579, 3.6223);
    rr_renderer_bezier_curve_to(renderer, 1.3362, 3.6223, 2.1292, 4.4442, 2.1292, 5.458);
    rr_renderer_bezier_curve_to(renderer, 2.1292, 6.4719, 1.3362, 7.2938, 0.3579, 7.2938);
    rr_renderer_bezier_curve_to(renderer, -0.6205, 7.2938, -1.4135, 6.4719, -1.4135, 5.458);
    rr_renderer_bezier_curve_to(renderer, -1.4135, 4.4442, -0.6205, 3.6223, 0.3579, 3.6223);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 25.245, 6.4048);
    rr_renderer_bezier_curve_to(renderer, 26.2234, 6.4048, 27.0164, 7.2267, 27.0164, 8.2406);
    rr_renderer_bezier_curve_to(renderer, 27.0164, 9.2544, 26.2234, 10.0763, 25.245, 10.0763);
    rr_renderer_bezier_curve_to(renderer, 24.2667, 10.0763, 23.4737, 9.2544, 23.4737, 8.2406);
    rr_renderer_bezier_curve_to(renderer, 23.4737, 7.2267, 24.2667, 6.4048, 25.245, 6.4048);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

void rr_petal_crown_draw(struct rr_renderer *renderer)
{
    rr_petal_crown_paint(renderer, 0xffcdb004, 0xffffdc06, 0);
}


void rr_petal_crownhell_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_stroke(renderer, 0xffb21a19);
    rr_renderer_set_line_width(renderer, 2);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffdf1f20);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -29.4397, -17.3751);
    rr_renderer_bezier_curve_to(renderer, -29.6136, -18.853, -30.0285, -18.5087, -29.0644, -17.3751);
    rr_renderer_line_to(renderer, -17.5718, 3.8453);
    rr_renderer_bezier_curve_to(renderer, -16.6077, 4.979, -16.5208, 5.718, -17.311, 6.0623);
    rr_renderer_line_to(renderer, -22.8428, 8.4725);
    rr_renderer_bezier_curve_to(renderer, -23.633, 8.8169, -24.1151, 8.25, -24.2889, 6.772);
    rr_renderer_line_to(renderer, -29.4397, -17.3751);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffb21a19);
    rr_renderer_set_line_width(renderer, 2);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffdf1f20);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 32.9822, -18.8202);
    rr_renderer_bezier_curve_to(renderer, 33.9462, -19.9539, 33.1532, -19.9792, 32.9794, -18.5012);
    rr_renderer_line_to(renderer, 25.53, 5.1986);
    rr_renderer_bezier_curve_to(renderer, 25.3562, 6.6766, 24.8742, 7.2435, 24.0839, 6.8992);
    rr_renderer_line_to(renderer, 18.552, 4.4892);
    rr_renderer_bezier_curve_to(renderer, 17.7617, 4.145, 17.8486, 3.406, 18.8126, 2.2722);
    rr_renderer_line_to(renderer, 32.9822, -18.8202);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffb21a19);
    rr_renderer_set_line_width(renderer, 2);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffdf1f20);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -16.9721, -3.5376);
    rr_renderer_bezier_curve_to(renderer, -17.1595, -3.3848, -13.288, -0.1455, -13.2646, 0.0664);
    rr_renderer_line_to(renderer, -16.0772, 0.1951);
    rr_renderer_bezier_curve_to(renderer, -16.0538, 0.407, -19.8629, -2.9932, -18.5503, 1.825);
    rr_renderer_line_to(renderer, -18.5503, 1.825);
    rr_renderer_bezier_curve_to(renderer, -17.2378, 6.6431, -16.4528, 9.0522, -16.1951, 9.0522);
    rr_renderer_line_to(renderer, -16.1951, 9.0522);
    rr_renderer_bezier_curve_to(renderer, -15.9375, 9.0522, -15.211, 8.8395, -14.0156, 8.4143);
    rr_renderer_line_to(renderer, -14.0156, 8.4143);
    rr_renderer_bezier_curve_to(renderer, -12.8202, 7.989, -11.7184, 7.6704, -10.7103, 7.4585);
    rr_renderer_line_to(renderer, -10.7103, 7.4585);
    rr_renderer_bezier_curve_to(renderer, -9.7023, 7.2466, -8.6245, 7.0649, -7.4769, 6.9135);
    rr_renderer_line_to(renderer, -7.4769, 6.9135);
    rr_renderer_bezier_curve_to(renderer, -6.3294, 6.7621, -5.052, 6.641, -3.6447, 6.5502);
    rr_renderer_line_to(renderer, -3.6447, 6.5502);
    rr_renderer_bezier_curve_to(renderer, -2.2375, 6.4594, -0.8542, 6.414, 0.5052, 6.414);
    rr_renderer_line_to(renderer, 0.5052, 6.414);
    rr_renderer_bezier_curve_to(renderer, 1.8646, 6.414, 3.5284, 6.4896, 5.4966, 6.641);
    rr_renderer_line_to(renderer, 5.4966, 6.641);
    rr_renderer_bezier_curve_to(renderer, 7.4649, 6.7924, 9.1287, 6.9892, 10.488, 7.2314);
    rr_renderer_line_to(renderer, 10.488, 7.2314);
    rr_renderer_bezier_curve_to(renderer, 11.8474, 7.4736, 12.9491, 7.7159, 13.7933, 7.9581);
    rr_renderer_line_to(renderer, 13.7933, 7.9581);
    rr_renderer_bezier_curve_to(renderer, 14.6374, 8.2003, 15.3405, 8.4432, 15.9026, 8.6868);
    rr_renderer_line_to(renderer, 15.9026, 8.6868);
    rr_renderer_bezier_curve_to(renderer, 16.4646, 8.9304, 16.8276, 9.0522, 16.9916, 9.0522);
    rr_renderer_line_to(renderer, 16.9916, 9.0522);
    rr_renderer_bezier_curve_to(renderer, 17.1555, 9.0522, 17.9054, 6.5977, 19.2414, 1.6887);
    rr_renderer_line_to(renderer, 19.2414, 1.6887);
    rr_renderer_bezier_curve_to(renderer, 20.5773, -3.2202, 14.8614, 1.0885, 14.8614, 0.9674);
    rr_renderer_line_to(renderer, 14.8614, -0.4485);
    rr_renderer_bezier_curve_to(renderer, 14.8614, -0.5696, 16.7108, -0.167, 16.5234, -0.3197);
    rr_renderer_line_to(renderer, 16.012, -1.3495);
    rr_renderer_bezier_curve_to(renderer, 15.8247, -1.5022, 19.5352, -4.7836, 17.2391, -1.3582);
    rr_renderer_line_to(renderer, 17.2391, -1.3582);
    rr_renderer_bezier_curve_to(renderer, 14.9429, 2.0672, 13.689, 3.901, 13.4771, 4.1432);
    rr_renderer_line_to(renderer, 13.4771, 4.1432);
    rr_renderer_bezier_curve_to(renderer, 13.2653, 4.3854, 12.9018, 2.0369, 12.3866, -2.9023);
    rr_renderer_line_to(renderer, 12.3866, -2.9023);
    rr_renderer_bezier_curve_to(renderer, 11.8713, -7.8416, 11.5903, -10.3869, 11.5435, -10.5383);
    rr_renderer_line_to(renderer, 11.5435, -10.5383);
    rr_renderer_bezier_curve_to(renderer, 11.4966, -10.6896, 11.3093, -10.7956, 10.9814, -10.8562);
    rr_renderer_line_to(renderer, 10.9814, -10.8562);
    rr_renderer_bezier_curve_to(renderer, 10.6536, -10.9167, 9.5752, -8.6749, 7.7464, -4.1306);
    rr_renderer_line_to(renderer, 7.7464, -4.1306);
    rr_renderer_bezier_curve_to(renderer, 5.9176, 0.4137, 4.9681, 2.7312, 4.8978, 2.822);
    rr_renderer_line_to(renderer, 4.8978, 2.822);
    rr_renderer_bezier_curve_to(renderer, 4.8276, 2.9129, 4.6754, 2.5344, 4.4412, 1.6867);
    rr_renderer_line_to(renderer, 4.4412, 1.6867);
    rr_renderer_bezier_curve_to(renderer, 4.207, 0.8389, 3.5507, -1.9183, 2.4724, -6.5851);
    rr_renderer_line_to(renderer, 2.4724, -6.5851);
    rr_renderer_bezier_curve_to(renderer, 1.394, -11.2518, 0.6792, -13.5852, 0.328, -13.5852);
    rr_renderer_line_to(renderer, 0.328, -13.5852);
    rr_renderer_bezier_curve_to(renderer, -0.0233, -13.5852, -0.7967, -10.9945, -1.9921, -5.813);
    rr_renderer_line_to(renderer, -1.9921, -5.813);
    rr_renderer_bezier_curve_to(renderer, -3.1875, -0.6316, -3.8438, 2.1257, -3.9609, 2.4587);
    rr_renderer_line_to(renderer, -3.9609, 2.4587);
    rr_renderer_bezier_curve_to(renderer, -4.078, 2.7918, -5.0861, 0.6407, -6.9851, -3.9944);
    rr_renderer_line_to(renderer, -6.9851, -3.9944);
    rr_renderer_bezier_curve_to(renderer, -8.8842, -8.6295, -9.9977, -10.9167, -10.3255, -10.8562);
    rr_renderer_line_to(renderer, -10.3255, -10.8562);
    rr_renderer_bezier_curve_to(renderer, -10.6534, -10.7956, -10.8759, -10.3566, -10.993, -9.5391);
    rr_renderer_line_to(renderer, -10.993, -9.5391);
    rr_renderer_bezier_curve_to(renderer, -11.1101, -8.7217, -11.3794, -6.1915, -11.8009, -1.9486);
    rr_renderer_line_to(renderer, -11.8009, -1.9486);
    rr_renderer_bezier_curve_to(renderer, -12.2224, 2.2943, -12.4566, 4.4308, -12.5035, 4.4611);
    rr_renderer_line_to(renderer, -12.5035, 4.4611);
    rr_renderer_bezier_curve_to(renderer, -12.5503, 4.4914, -13.816, 2.6727, -16.3005, -0.9949);
    rr_renderer_line_to(renderer, -16.3005, -0.9949);
    rr_renderer_bezier_curve_to(renderer, -18.7851, -4.6625, -12.8215, 2.6166, -13.0089, 2.7694);
    rr_renderer_line_to(renderer, -16.9721, -3.5376);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffb21a19);
    rr_renderer_set_line_width(renderer, 2.5);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffdf1f20);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -33.2827, -4.8679);
    rr_renderer_bezier_curve_to(renderer, -33.5861, -4.6689, -33.7188, -4.4312, -33.6809, -4.155);
    rr_renderer_line_to(renderer, -33.6809, -4.155);
    rr_renderer_bezier_curve_to(renderer, -33.643, -3.8788, -32.5613, -0.6013, -30.4358, 5.6775);
    rr_renderer_line_to(renderer, -30.4358, 5.6775);
    rr_renderer_bezier_curve_to(renderer, -28.3104, 11.9564, -27.0391, 15.0958, -26.622, 15.0958);
    rr_renderer_line_to(renderer, -26.622, 15.0958);
    rr_renderer_bezier_curve_to(renderer, -26.2048, 15.0958, -25.0283, 14.8188, -23.0925, 14.2646);
    rr_renderer_line_to(renderer, -23.0925, 14.2646);
    rr_renderer_bezier_curve_to(renderer, -21.1567, 13.7104, -19.3726, 13.2952, -17.7401, 13.019);
    rr_renderer_line_to(renderer, -17.7401, 13.019);
    rr_renderer_bezier_curve_to(renderer, -16.1077, 12.7428, -14.3624, 12.5061, -12.5041, 12.3088);
    rr_renderer_line_to(renderer, -12.5041, 12.3088);
    rr_renderer_bezier_curve_to(renderer, -10.6459, 12.1115, -8.5773, 11.9537, -6.2985, 11.8354);
    rr_renderer_line_to(renderer, -6.2985, 11.8354);
    rr_renderer_bezier_curve_to(renderer, -4.0196, 11.717, -1.7795, 11.6578, 0.4217, 11.6578);
    rr_renderer_line_to(renderer, 0.4217, 11.6578);
    rr_renderer_bezier_curve_to(renderer, 2.623, 11.6578, 5.3173, 11.7564, 8.5046, 11.9537);
    rr_renderer_line_to(renderer, 8.5046, 11.9537);
    rr_renderer_bezier_curve_to(renderer, 11.6919, 12.151, 14.3862, 12.4075, 16.5875, 12.7231);
    rr_renderer_line_to(renderer, 16.5875, 12.7231);
    rr_renderer_bezier_curve_to(renderer, 18.7887, 13.0388, 20.5729, 13.3544, 21.9398, 13.67);
    rr_renderer_line_to(renderer, 21.9398, 13.67);
    rr_renderer_bezier_curve_to(renderer, 23.3068, 13.9857, 24.4454, 14.3022, 25.3555, 14.6197);
    rr_renderer_line_to(renderer, 25.3555, 14.6197);
    rr_renderer_bezier_curve_to(renderer, 26.2657, 14.9371, 26.8535, 15.0958, 27.119, 15.0958);
    rr_renderer_line_to(renderer, 27.119, 15.0958);
    rr_renderer_bezier_curve_to(renderer, 27.3844, 15.0958, 28.5988, 11.8972, 30.7622, 5.5);
    rr_renderer_line_to(renderer, 30.7622, 5.5);
    rr_renderer_bezier_curve_to(renderer, 32.9256, -0.8972, 34.0072, -4.1748, 34.0072, -4.3326);
    rr_renderer_line_to(renderer, 34.0072, -4.3326);
    rr_renderer_bezier_curve_to(renderer, 34.0072, -4.4904, 33.8555, -4.6689, 33.5522, -4.8679);
    rr_renderer_line_to(renderer, 33.5522, -4.8679);
    rr_renderer_bezier_curve_to(renderer, 33.2488, -5.067, 31.238, -2.9346, 27.5197, 1.5293);
    rr_renderer_line_to(renderer, 27.5197, 1.5293);
    rr_renderer_bezier_curve_to(renderer, 23.8015, 5.9932, 21.7709, 8.383, 21.4279, 8.6986);
    rr_renderer_line_to(renderer, 21.4279, 8.6986);
    rr_renderer_bezier_curve_to(renderer, 21.0848, 9.0143, 20.4962, 5.9537, 19.6618, -0.483);
    rr_renderer_line_to(renderer, 19.6618, -0.483);
    rr_renderer_bezier_curve_to(renderer, 18.8275, -6.9196, 19.1541, -10.116, 19.0783, -10.3133);
    rr_renderer_line_to(renderer, 19.0783, -10.5129);
    rr_renderer_bezier_curve_to(renderer, 19.0024, -10.7102, 35.2578, -30.7726, 34.7269, -30.8515);
    rr_renderer_line_to(renderer, 13.5825, -15.3389);
    rr_renderer_bezier_curve_to(renderer, 13.0516, -15.4178, 15.1093, -8.0056, 12.1478, -2.0836);
    rr_renderer_line_to(renderer, 12.1478, -2.0836);
    rr_renderer_bezier_curve_to(renderer, 9.1864, 3.8384, 7.6487, 6.8585, 7.535, 6.9769);
    rr_renderer_line_to(renderer, 7.535, 6.9769);
    rr_renderer_bezier_curve_to(renderer, 7.4212, 7.0953, 7.1747, 6.6021, 6.7955, 5.4973);
    rr_renderer_line_to(renderer, 6.7955, 5.4973);
    rr_renderer_bezier_curve_to(renderer, 6.4162, 4.3925, 5.3535, 0.7994, 3.6073, -5.2822);
    rr_renderer_line_to(renderer, 3.6073, -5.2822);
    rr_renderer_bezier_curve_to(renderer, 1.8611, -11.3638, 0.7036, -14.4046, 0.1347, -14.4046);
    rr_renderer_line_to(renderer, 0.1347, -14.4046);
    rr_renderer_bezier_curve_to(renderer, -0.4341, -14.4046, -1.6865, -11.0284, -3.6223, -4.2761);
    rr_renderer_line_to(renderer, -3.6223, -4.2761);
    rr_renderer_bezier_curve_to(renderer, -5.5581, 2.4762, -6.6208, 6.0694, -6.8104, 6.5034);
    rr_renderer_line_to(renderer, -6.8104, 6.5034);
    rr_renderer_bezier_curve_to(renderer, -7, 6.9374, -8.6325, 4.1343, -11.7077, -1.9061);
    rr_renderer_line_to(renderer, -11.7077, -1.9061);
    rr_renderer_bezier_curve_to(renderer, -14.783, -7.9464, -11.3756, -15.1002, -11.9065, -15.0213);
    rr_renderer_line_to(renderer, -33.4834, -30.749);
    rr_renderer_bezier_curve_to(renderer, -34.0143, -30.67, -18.0082, -10.1972, -18.1978, -9.1319);
    rr_renderer_line_to(renderer, -18.1978, -9.1319);
    rr_renderer_bezier_curve_to(renderer, -18.3874, -8.0665, -18.8235, -4.7693, -19.5061, 0.7599);
    rr_renderer_line_to(renderer, -19.5061, 0.7599);
    rr_renderer_bezier_curve_to(renderer, -20.1888, 6.2891, -20.568, 9.0734, -20.6438, 9.1129);
    rr_renderer_line_to(renderer, -20.6438, 9.1129);
    rr_renderer_bezier_curve_to(renderer, -20.7197, 9.1524, -22.7693, 6.7823, -26.7926, 2.0028);
    rr_renderer_line_to(renderer, -26.7926, 2.0028);
    rr_renderer_bezier_curve_to(renderer, -30.8159, -2.7768, -32.9793, -5.067, -33.2827, -4.8679);
    rr_renderer_line_to(renderer, -33.2827, -4.8679);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -24.2144, 6.8711);
    rr_renderer_bezier_curve_to(renderer, -23.2361, 6.8711, -22.4431, 7.693, -22.4431, 8.7068);
    rr_renderer_bezier_curve_to(renderer, -22.4431, 9.7207, -23.2361, 10.5426, -24.2144, 10.5426);
    rr_renderer_bezier_curve_to(renderer, -25.1928, 10.5426, -25.9858, 9.7207, -25.9858, 8.7068);
    rr_renderer_bezier_curve_to(renderer, -25.9858, 7.693, -25.1928, 6.8711, -24.2144, 6.8711);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.2052, -9.2152);
    rr_renderer_bezier_curve_to(renderer, 0.278, -9.3679, 0.3508, -9.3679, 0.4236, -9.2152);
    rr_renderer_line_to(renderer, 2.3892, -5.0928);
    rr_renderer_bezier_curve_to(renderer, 2.462, -4.9401, 2.462, -4.7875, 2.3892, -4.6348);
    rr_renderer_line_to(renderer, 0.4236, -0.5124);
    rr_renderer_bezier_curve_to(renderer, 0.3508, -0.3597, 0.278, -0.3597, 0.2052, -0.5124);
    rr_renderer_line_to(renderer, -1.7604, -4.6348);
    rr_renderer_bezier_curve_to(renderer, -1.8332, -4.7875, -1.8332, -4.9401, -1.7604, -5.0928);
    rr_renderer_line_to(renderer, 0.2052, -9.2152);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -15.875, -4.9846);
    rr_renderer_bezier_curve_to(renderer, -15.83, -5.1477, -15.7583, -5.1604, -15.66, -5.0227);
    rr_renderer_line_to(renderer, -13.0062, -1.3059);
    rr_renderer_bezier_curve_to(renderer, -12.9079, -1.1682, -12.8813, -1.0179, -12.9263, -0.8548);
    rr_renderer_line_to(renderer, -14.1436, 3.547);
    rr_renderer_bezier_curve_to(renderer, -14.1887, 3.71, -14.2604, 3.7227, -14.3587, 3.585);
    rr_renderer_line_to(renderer, -17.0125, -0.1318);
    rr_renderer_bezier_curve_to(renderer, -17.1108, -0.2695, -17.1374, -0.4198, -17.0923, -0.5828);
    rr_renderer_line_to(renderer, -15.875, -4.9846);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 16.2427, -4.9994);
    rr_renderer_bezier_curve_to(renderer, 16.3403, -5.1375, 16.412, -5.1252, 16.4579, -4.9624);
    rr_renderer_line_to(renderer, 17.6969, -0.5666);
    rr_renderer_bezier_curve_to(renderer, 17.7428, -0.4038, 17.7169, -0.2534, 17.6193, -0.1152);
    rr_renderer_line_to(renderer, 14.9838, 3.6146);
    rr_renderer_bezier_curve_to(renderer, 14.8862, 3.7528, 14.8144, 3.7404, 14.7685, 3.5776);
    rr_renderer_line_to(renderer, 13.5296, -0.8181);
    rr_renderer_bezier_curve_to(renderer, 13.4837, -0.9809, 13.5096, -1.1314, 13.6072, -1.2695);
    rr_renderer_line_to(renderer, 16.2427, -4.9994);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.3579, 3.6223);
    rr_renderer_bezier_curve_to(renderer, 1.3362, 3.6223, 2.1292, 4.4442, 2.1292, 5.458);
    rr_renderer_bezier_curve_to(renderer, 2.1292, 6.4719, 1.3362, 7.2938, 0.3579, 7.2938);
    rr_renderer_bezier_curve_to(renderer, -0.6205, 7.2938, -1.4135, 6.4719, -1.4135, 5.458);
    rr_renderer_bezier_curve_to(renderer, -1.4135, 4.4442, -0.6205, 3.6223, 0.3579, 3.6223);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xffcd0100);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, 0xfffd0200);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 25.245, 6.4048);
    rr_renderer_bezier_curve_to(renderer, 26.2234, 6.4048, 27.0164, 7.2267, 27.0164, 8.2406);
    rr_renderer_bezier_curve_to(renderer, 27.0164, 9.2544, 26.2234, 10.0763, 25.245, 10.0763);
    rr_renderer_bezier_curve_to(renderer, 24.2667, 10.0763, 23.4737, 9.2544, 23.4737, 8.2406);
    rr_renderer_bezier_curve_to(renderer, 23.4737, 7.2267, 24.2667, 6.4048, 25.245, 6.4048);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}


void rr_petal_totem_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_stroke(renderer, 0xff886d34);
    rr_renderer_set_line_width(renderer, 1.5);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffa88642);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.7161, -23.3106);
    rr_renderer_line_to(renderer, -1.3095, -23.1951);
    rr_renderer_line_to(renderer, -2.0216, -22.7329);
    rr_renderer_line_to(renderer, -8.1928, -16.9566);
    rr_renderer_line_to(renderer, -8.5488, -16.2635);
    rr_renderer_line_to(renderer, -8.6675, -7.0214);
    rr_renderer_line_to(renderer, -8.1928, -5.9816);
    rr_renderer_line_to(renderer, -6.8873, -4.7108);
    rr_renderer_line_to(renderer, -7.9554, -3.44);
    rr_renderer_line_to(renderer, -13.0586, -3.9021);
    rr_renderer_line_to(renderer, -16.1442, -4.0177);
    rr_renderer_line_to(renderer, -16.6189, -3.9021);
    rr_renderer_line_to(renderer, -17.2123, -3.3245);
    rr_renderer_line_to(renderer, -17.4496, -2.8624);
    rr_renderer_line_to(renderer, -17.4496, -1.9382);
    rr_renderer_line_to(renderer, -14.6014, 2.9139);
    rr_renderer_line_to(renderer, -14.008, 3.4916);
    rr_renderer_line_to(renderer, -13.1772, 3.8381);
    rr_renderer_line_to(renderer, -12.5838, 3.8381);
    rr_renderer_line_to(renderer, -7.5994, 5.2245);
    rr_renderer_line_to(renderer, -7.4807, 8.5747);
    rr_renderer_line_to(renderer, -4.0391, 16.4305);
    rr_renderer_line_to(renderer, -3.0897, 17.4703);
    rr_renderer_line_to(renderer, -1.9029, 18.0479);
    rr_renderer_line_to(renderer, 0.352, 18.1634);
    rr_renderer_line_to(renderer, 1.7761, 17.7013);
    rr_renderer_line_to(renderer, 3.2002, 16.315);
    rr_renderer_line_to(renderer, 6.5232, 8.5747);
    rr_renderer_line_to(renderer, 6.6419, 5.2245);
    rr_renderer_line_to(renderer, 7.4726, 4.8779);
    rr_renderer_line_to(renderer, 12.2197, 3.8381);
    rr_renderer_line_to(renderer, 13.0504, 3.4916);
    rr_renderer_line_to(renderer, 13.7625, 2.7984);
    rr_renderer_line_to(renderer, 16.4921, -1.7071);
    rr_renderer_line_to(renderer, 16.4921, -2.9779);
    rr_renderer_line_to(renderer, 16.2547, -3.44);
    rr_renderer_line_to(renderer, 15.424, -4.0177);
    rr_renderer_line_to(renderer, 12.2197, -3.9021);
    rr_renderer_line_to(renderer, 7.9473, -3.44);
    rr_renderer_line_to(renderer, 6.9979, -3.44);
    rr_renderer_line_to(renderer, 5.9298, -4.7108);
    rr_renderer_line_to(renderer, 7.2353, -5.8661);
    rr_renderer_line_to(renderer, 7.8286, -7.4835);
    rr_renderer_line_to(renderer, 7.5913, -16.379);
    rr_renderer_line_to(renderer, 6.8792, -17.4187);
    rr_renderer_line_to(renderer, 1.064, -22.7329);
    rr_renderer_line_to(renderer, 0.2333, -23.1951);
    rr_renderer_line_to(renderer, -0.7161, -23.3106);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 4.5087, -12.7922);
    rr_renderer_bezier_curve_to(renderer, 3.518, -12.9676, 2.8575, -12.7922, 2.5273, -12.266);
    rr_renderer_line_to(renderer, 2.5273, -12.266);
    rr_renderer_bezier_curve_to(renderer, 2.1971, -11.7398, 2.0526, -11.3671, 2.0939, -11.1478);
    rr_renderer_line_to(renderer, 2.0939, -11.1478);
    rr_renderer_bezier_curve_to(renderer, 2.1351, -10.9286, 2.713, -10.6655, 3.8276, -10.3585);
    rr_renderer_line_to(renderer, 3.8276, -10.3585);
    rr_renderer_bezier_curve_to(renderer, 4.9421, -10.0515, 5.4375, -10.1392, 5.3136, -10.6216);
    rr_renderer_line_to(renderer, 5.3136, -10.6216);
    rr_renderer_bezier_curve_to(renderer, 5.1898, -11.104, 5.2723, -11.5425, 5.5613, -11.9371);
    rr_renderer_line_to(renderer, 5.5613, -11.9371);
    rr_renderer_bezier_curve_to(renderer, 5.8502, -12.3318, 5.4994, -12.6168, 4.5087, -12.7922);
    rr_renderer_line_to(renderer, 4.5087, -12.7922);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -4.8531, -5.0426);
    rr_renderer_bezier_curve_to(renderer, -6.794, -5.0426, -7.6432, -4.8578, -7.4006, -4.4881);
    rr_renderer_line_to(renderer, -6.3088, -2.8247);
    rr_renderer_bezier_curve_to(renderer, -6.0662, -2.4551, -5.2035, -2.26, -3.7209, -2.2394);
    rr_renderer_line_to(renderer, 2.9511, -2.147);
    rr_renderer_bezier_curve_to(renderer, 4.4338, -2.1265, 5.283, -2.3113, 5.4986, -2.7015);
    rr_renderer_line_to(renderer, 6.4691, -4.4573);
    rr_renderer_bezier_curve_to(renderer, 6.6848, -4.8475, 5.8221, -5.0426, 3.8812, -5.0426);
    rr_renderer_line_to(renderer, -4.8531, -5.0426);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 7.7746, -3.674);
    rr_renderer_line_to(renderer, 4.333, -2.8408);
    rr_renderer_line_to(renderer, 4.0956, -0.7579);
    rr_renderer_line_to(renderer, 7.5373, -1.5911);
    rr_renderer_line_to(renderer, 7.7746, -3.674);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.7223, -6.1035);
    rr_renderer_bezier_curve_to(renderer, -0.4401, -6.4636, -0.1579, -6.4636, 0.1243, -6.1035);
    rr_renderer_line_to(renderer, 1.3943, -4.483);
    rr_renderer_bezier_curve_to(renderer, 1.6765, -4.1229, 1.6765, -3.7628, 1.3943, -3.4027);
    rr_renderer_line_to(renderer, 0.1243, -1.7821);
    rr_renderer_bezier_curve_to(renderer, -0.1579, -1.422, -0.4401, -1.422, -0.7223, -1.7821);
    rr_renderer_line_to(renderer, -1.9923, -3.4027);
    rr_renderer_bezier_curve_to(renderer, -2.2745, -3.7628, -2.2745, -4.1229, -1.9923, -4.483);
    rr_renderer_line_to(renderer, -0.7223, -6.1035);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -12.2863, 1.3269);
    rr_renderer_bezier_curve_to(renderer, -12.554, 1.3407, -12.768, 1.2401, -12.9284, 1.0253);
    rr_renderer_line_to(renderer, -16.4553, -3.7024);
    rr_renderer_bezier_curve_to(renderer, -16.6156, -3.9172, -16.4818, -3.9242, -16.0537, -3.7231);
    rr_renderer_line_to(renderer, -6.6363, 0.7003);
    rr_renderer_bezier_curve_to(renderer, -6.2082, 0.9014, -6.1281, 1.0088, -6.3958, 1.0226);
    rr_renderer_line_to(renderer, -12.2863, 1.3269);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.7662, -19.9169);
    rr_renderer_bezier_curve_to(renderer, -0.484, -20.2771, -0.2018, -20.2771, 0.0804, -19.9169);
    rr_renderer_line_to(renderer, 1.3504, -18.2964);
    rr_renderer_bezier_curve_to(renderer, 1.6326, -17.9363, 1.6326, -17.5762, 1.3504, -17.2161);
    rr_renderer_line_to(renderer, 0.0804, -15.5955);
    rr_renderer_bezier_curve_to(renderer, -0.2018, -15.2354, -0.484, -15.2354, -0.7662, -15.5955);
    rr_renderer_line_to(renderer, -2.0362, -17.2161);
    rr_renderer_bezier_curve_to(renderer, -2.3184, -17.5762, -2.3184, -17.9363, -2.0362, -18.2964);
    rr_renderer_line_to(renderer, -0.7662, -19.9169);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -4.9501, -12.718);
    rr_renderer_bezier_curve_to(renderer, -3.9594, -12.8934, -3.2989, -12.718, -2.9687, -12.1918);
    rr_renderer_line_to(renderer, -2.9687, -12.1918);
    rr_renderer_bezier_curve_to(renderer, -2.6384, -11.6655, -2.494, -11.2928, -2.5352, -11.0736);
    rr_renderer_line_to(renderer, -2.5352, -11.0736);
    rr_renderer_bezier_curve_to(renderer, -2.5765, -10.8543, -3.1544, -10.5912, -4.269, -10.2842);
    rr_renderer_line_to(renderer, -4.269, -10.2842);
    rr_renderer_bezier_curve_to(renderer, -5.3835, -9.9773, -5.8788, -10.065, -5.755, -10.5473);
    rr_renderer_line_to(renderer, -5.755, -10.5473);
    rr_renderer_bezier_curve_to(renderer, -5.6312, -11.0297, -5.7137, -11.4682, -6.0027, -11.8629);
    rr_renderer_line_to(renderer, -6.0027, -11.8629);
    rr_renderer_bezier_curve_to(renderer, -6.2916, -12.2575, -5.9408, -12.5426, -4.9501, -12.718);
    rr_renderer_line_to(renderer, -4.9501, -12.718);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -5.0086, 9.6141);
    rr_renderer_bezier_curve_to(renderer, -7.005, 9.6141, -7.4322, 9.6239, -7.1826, 9.9936);
    rr_renderer_line_to(renderer, -6.5059, 11.832);
    rr_renderer_bezier_curve_to(renderer, -6.2564, 12.2016, -5.3691, 12.3967, -3.844, 12.4172);
    rr_renderer_line_to(renderer, 3.0187, 12.5097);
    rr_renderer_bezier_curve_to(renderer, 4.5438, 12.5302, 5.4172, 12.3454, 5.6391, 11.9552);
    rr_renderer_line_to(renderer, 6.1486, 9.9359);
    rr_renderer_bezier_curve_to(renderer, 6.3705, 9.5457, 5.9718, 9.6141, 3.9754, 9.6141);
    rr_renderer_line_to(renderer, -5.0086, 9.6141);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff00b644);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.6555, -5.6958);
    rr_renderer_bezier_curve_to(renderer, -0.4216, -5.9838, -0.1878, -5.9838, 0.046, -5.6958);
    rr_renderer_line_to(renderer, 1.0983, -4.3996);
    rr_renderer_bezier_curve_to(renderer, 1.3322, -4.1115, 1.3322, -3.8235, 1.0983, -3.5354);
    rr_renderer_line_to(renderer, 0.046, -2.2392);
    rr_renderer_bezier_curve_to(renderer, -0.1878, -1.9511, -0.4216, -1.9511, -0.6555, -2.2392);
    rr_renderer_line_to(renderer, -1.7078, -3.5354);
    rr_renderer_bezier_curve_to(renderer, -1.9416, -3.8235, -1.9416, -4.1115, -1.7078, -4.3996);
    rr_renderer_line_to(renderer, -0.6555, -5.6958);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff40db79);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.0901, -5.1543);
    rr_renderer_bezier_curve_to(renderer, 0.1207, -5.3626, 0.3316, -5.3626, 0.5425, -5.1543);
    rr_renderer_line_to(renderer, 1.4913, -4.2169);
    rr_renderer_bezier_curve_to(renderer, 1.7022, -4.0086, 1.7022, -3.8004, 1.4913, -3.5921);
    rr_renderer_line_to(renderer, 0.5425, -2.6547);
    rr_renderer_bezier_curve_to(renderer, 0.3316, -2.4464, 0.1207, -2.4464, -0.0901, -2.6547);
    rr_renderer_line_to(renderer, -1.039, -3.5921);
    rr_renderer_bezier_curve_to(renderer, -1.2499, -3.8004, -1.2499, -4.0086, -1.039, -4.2169);
    rr_renderer_line_to(renderer, -0.0901, -5.1543);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 12.2385, 1.3501);
    rr_renderer_bezier_curve_to(renderer, 12.0635, 1.5532, 11.8429, 1.6385, 11.5768, 1.6059);
    rr_renderer_line_to(renderer, 5.7222, 0.8894);
    rr_renderer_bezier_curve_to(renderer, 5.4561, 0.8569, 5.5436, 0.7553, 5.9847, 0.5848);
    rr_renderer_line_to(renderer, 15.689, -3.1675);
    rr_renderer_bezier_curve_to(renderer, 16.1301, -3.338, 16.2632, -3.3218, 16.0882, -3.1186);
    rr_renderer_line_to(renderer, 12.2385, 1.3501);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -1.2759, 2.8737);
    rr_renderer_bezier_curve_to(renderer, -1.005, 2.6821, -0.2989, 10.603, 0.1928, 2.9496);
    rr_renderer_line_to(renderer, 5.9879, 0.523);
    rr_renderer_bezier_curve_to(renderer, 6.2587, 0.7146, 6.3425, 0.9654, 6.239, 1.2753);
    rr_renderer_line_to(renderer, 3.9627, 8.0951);
    rr_renderer_bezier_curve_to(renderer, 3.8592, 8.4051, 3.64, 8.5601, 3.3052, 8.5601);
    rr_renderer_line_to(renderer, -4.0611, 8.5601);
    rr_renderer_bezier_curve_to(renderer, -4.3959, 8.5601, -4.6151, 8.4051, -4.7186, 8.0951);
    rr_renderer_line_to(renderer, -6.9949, 1.2753);
    rr_renderer_bezier_curve_to(renderer, -7.0983, 0.9654, -7.0146, 0.7146, -6.7437, 0.523);
    rr_renderer_line_to(renderer, -1.2759, 2.8737);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.8044, 13.4856);
    rr_renderer_bezier_curve_to(renderer, -0.4613, 15.5477, -0.2856, 16.5787, -0.2774, 16.5787);
    rr_renderer_line_to(renderer, -0.2774, 16.5787);
    rr_renderer_bezier_curve_to(renderer, -0.2693, 16.5787, -0.1077, 15.5477, 0.2073, 13.4856);
    rr_renderer_line_to(renderer, 0.2073, 13.4856);
    rr_renderer_bezier_curve_to(renderer, 0.5224, 11.4236, 0.7185, 10.5837, 0.7956, 10.9658);
    rr_renderer_line_to(renderer, 0.7956, 10.9658);
    rr_renderer_bezier_curve_to(renderer, 0.8728, 11.3479, 1.1957, 12.5134, 1.7642, 14.4623);
    rr_renderer_line_to(renderer, 1.7642, 14.4623);
    rr_renderer_bezier_curve_to(renderer, 2.3328, 16.4111, 2.6036, 17.4524, 2.5766, 17.5862);
    rr_renderer_line_to(renderer, 2.5766, 17.5862);
    rr_renderer_bezier_curve_to(renderer, 2.5496, 17.7199, 2.0651, 17.5738, 1.1232, 17.1477);
    rr_renderer_line_to(renderer, 1.1232, 17.1477);
    rr_renderer_bezier_curve_to(renderer, 0.1813, 16.7216, -0.3333, 16.5051, -0.4204, 16.4981);
    rr_renderer_line_to(renderer, -0.4204, 16.4981);
    rr_renderer_bezier_curve_to(renderer, -0.5076, 16.4911, -0.9885, 16.7041, -1.8632, 17.1372);
    rr_renderer_line_to(renderer, -1.8632, 17.1372);
    rr_renderer_bezier_curve_to(renderer, -2.7379, 17.5703, -3.1888, 17.7199, -3.2158, 17.5862);
    rr_renderer_line_to(renderer, -3.2158, 17.5862);
    rr_renderer_bezier_curve_to(renderer, -3.2428, 17.4524, -2.9721, 16.4111, -2.4035, 14.4623);
    rr_renderer_line_to(renderer, -2.4035, 14.4623);
    rr_renderer_bezier_curve_to(renderer, -1.8349, 12.5134, -1.5121, 11.3479, -1.4349, 10.9658);
    rr_renderer_line_to(renderer, -1.4349, 10.9658);
    rr_renderer_bezier_curve_to(renderer, -1.3577, 10.5837, -1.1475, 11.4236, -0.8044, 13.4856);
    rr_renderer_line_to(renderer, -0.8044, 13.4856);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.4838, -1.7166);
    rr_renderer_bezier_curve_to(renderer, -0.3759, -1.8189, -0.268, -1.8189, -0.1601, -1.7166);
    rr_renderer_line_to(renderer, 1.6745, 0.022);
    rr_renderer_bezier_curve_to(renderer, 1.7824, 0.1242, 1.9366, 0.2172, 2.137, 0.3009);
    rr_renderer_line_to(renderer, 5.5441, 1.7234);
    rr_renderer_bezier_curve_to(renderer, 5.7445, 1.807, 5.6905, 1.8396, 5.3822, 1.821);
    rr_renderer_line_to(renderer, 0.1406, 1.5049);
    rr_renderer_bezier_curve_to(renderer, -0.1678, 1.4863, -0.4761, 1.4863, -0.7844, 1.5049);
    rr_renderer_line_to(renderer, -6.0261, 1.821);
    rr_renderer_bezier_curve_to(renderer, -6.3344, 1.8396, -6.3884, 1.807, -6.188, 1.7234);
    rr_renderer_line_to(renderer, -2.7809, 0.3009);
    rr_renderer_bezier_curve_to(renderer, -2.5805, 0.2172, -2.4263, 0.1242, -2.3184, 0.022);
    rr_renderer_line_to(renderer, -0.4838, -1.7166);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff48e6d2);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.6224, -19.3074);
    rr_renderer_bezier_curve_to(renderer, -0.4115, -19.568, -0.2007, -19.568, 0.0102, -19.3074);
    rr_renderer_line_to(renderer, 0.9591, -18.1347);
    rr_renderer_bezier_curve_to(renderer, 1.1699, -17.8741, 1.1699, -17.6135, 0.9591, -17.3529);
    rr_renderer_line_to(renderer, 0.0102, -16.1802);
    rr_renderer_bezier_curve_to(renderer, -0.2007, -15.9196, -0.4115, -15.9196, -0.6224, -16.1802);
    rr_renderer_line_to(renderer, -1.5713, -17.3529);
    rr_renderer_bezier_curve_to(renderer, -1.7821, -17.6135, -1.7821, -17.8741, -1.5713, -18.1347);
    rr_renderer_line_to(renderer, -0.6224, -19.3074);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff9cf3e1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.0434, -18.6943);
    rr_renderer_bezier_curve_to(renderer, 0.1674, -18.9025, 0.3783, -18.9025, 0.5892, -18.6943);
    rr_renderer_line_to(renderer, 1.538, -17.7569);
    rr_renderer_bezier_curve_to(renderer, 1.7489, -17.5486, 1.7489, -17.3403, 1.538, -17.1321);
    rr_renderer_line_to(renderer, 0.5892, -16.1947);
    rr_renderer_bezier_curve_to(renderer, 0.3783, -15.9864, 0.1674, -15.9864, -0.0434, -16.1947);
    rr_renderer_line_to(renderer, -0.9923, -17.1321);
    rr_renderer_bezier_curve_to(renderer, -1.2032, -17.3403, -1.2032, -17.5486, -0.9923, -17.7569);
    rr_renderer_line_to(renderer, -0.0434, -18.6943);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.5985, 0.1043);
    rr_renderer_bezier_curve_to(renderer, -0.4906, -0.1816, -0.3827, -0.1816, -0.2748, 0.1043);
    rr_renderer_line_to(renderer, 1.5598, 4.9651);
    rr_renderer_bezier_curve_to(renderer, 1.6677, 5.251, 1.8219, 5.511, 2.0223, 5.7449);
    rr_renderer_line_to(renderer, 5.4294, 9.7219);
    rr_renderer_bezier_curve_to(renderer, 5.6298, 9.9559, 5.5758, 10.0468, 5.2675, 9.9948);
    rr_renderer_line_to(renderer, 0.0258, 9.1111);
    rr_renderer_bezier_curve_to(renderer, -0.2825, 9.0591, -0.5908, 9.0591, -0.8992, 9.1111);
    rr_renderer_line_to(renderer, -6.1408, 9.9948);
    rr_renderer_bezier_curve_to(renderer, -6.4491, 10.0468, -6.5031, 9.9559, -6.3027, 9.7219);
    rr_renderer_line_to(renderer, -2.8956, 5.7449);
    rr_renderer_bezier_curve_to(renderer, -2.6952, 5.511, -2.541, 5.251, -2.4331, 4.9651);
    rr_renderer_line_to(renderer, -0.5985, 0.1043);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.5237, -5.9321);
    rr_renderer_bezier_curve_to(renderer, 0.0804, -5.5148, -0.3635, -5.514, -0.8081, -5.9299);
    rr_renderer_line_to(renderer, -2.8089, -7.8012);
    rr_renderer_bezier_curve_to(renderer, -3.2535, -8.217, -3.0319, -8.4257, -2.1441, -8.4272);
    rr_renderer_line_to(renderer, 1.8512, -8.4339);
    rr_renderer_bezier_curve_to(renderer, 2.739, -8.4354, 2.9614, -8.2275, 2.5181, -7.8101);
    rr_renderer_line_to(renderer, 0.5237, -5.9321);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffc0021e);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.3859, 2.3882);
    rr_renderer_bezier_curve_to(renderer, -0.3327, 2.2896, -0.2796, 2.2896, -0.2264, 2.3882);
    rr_renderer_line_to(renderer, 0.6775, 4.0646);
    rr_renderer_bezier_curve_to(renderer, 0.7307, 4.1632, 0.8059, 4.2395, 0.9031, 4.2934);
    rr_renderer_line_to(renderer, 2.5559, 5.2102);
    rr_renderer_bezier_curve_to(renderer, 2.6531, 5.2642, 2.6531, 5.3181, 2.5559, 5.372);
    rr_renderer_line_to(renderer, 0.9031, 6.2889);
    rr_renderer_bezier_curve_to(renderer, 0.8059, 6.3428, 0.7307, 6.4191, 0.6775, 6.5177);
    rr_renderer_line_to(renderer, -0.2264, 8.1941);
    rr_renderer_bezier_curve_to(renderer, -0.2796, 8.2927, -0.3327, 8.2927, -0.3859, 8.1941);
    rr_renderer_line_to(renderer, -1.2898, 6.5177);
    rr_renderer_bezier_curve_to(renderer, -1.343, 6.4191, -1.4182, 6.3428, -1.5154, 6.2889);
    rr_renderer_line_to(renderer, -3.1682, 5.372);
    rr_renderer_bezier_curve_to(renderer, -3.2654, 5.3181, -3.2654, 5.2642, -3.1682, 5.2102);
    rr_renderer_line_to(renderer, -1.5154, 4.2934);
    rr_renderer_bezier_curve_to(renderer, -1.4182, 4.2395, -1.343, 4.1632, -1.2898, 4.0646);
    rr_renderer_line_to(renderer, -0.3859, 2.3882);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffca4557);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.393, 3.4605);
    rr_renderer_bezier_curve_to(renderer, -0.3588, 3.3976, -0.3246, 3.3976, -0.2904, 3.4605);
    rr_renderer_line_to(renderer, 0.2911, 4.5299);
    rr_renderer_bezier_curve_to(renderer, 0.3253, 4.5929, 0.3737, 4.6415, 0.4362, 4.6759);
    rr_renderer_line_to(renderer, 1.4994, 5.2608);
    rr_renderer_bezier_curve_to(renderer, 1.5619, 5.2952, 1.5619, 5.3296, 1.4994, 5.364);
    rr_renderer_line_to(renderer, 0.4362, 5.9489);
    rr_renderer_bezier_curve_to(renderer, 0.3737, 5.9834, 0.3253, 6.032, 0.2911, 6.0949);
    rr_renderer_line_to(renderer, -0.2904, 7.1644);
    rr_renderer_bezier_curve_to(renderer, -0.3246, 7.2273, -0.3588, 7.2273, -0.393, 7.1644);
    rr_renderer_line_to(renderer, -0.9744, 6.0949);
    rr_renderer_bezier_curve_to(renderer, -1.0086, 6.032, -1.057, 5.9834, -1.1196, 5.9489);
    rr_renderer_line_to(renderer, -2.1827, 5.364);
    rr_renderer_bezier_curve_to(renderer, -2.2453, 5.3296, -2.2453, 5.2952, -2.1827, 5.2608);
    rr_renderer_line_to(renderer, -1.1196, 4.6759);
    rr_renderer_bezier_curve_to(renderer, -1.057, 4.6415, -1.0086, 4.5929, -0.9744, 4.5299);
    rr_renderer_line_to(renderer, -0.393, 3.4605);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -8.3338, -3.3743);
    rr_renderer_bezier_curve_to(renderer, -8.6052, -2.5354, -7.7659, -0.2107, -6.9648, 1.1076);
    rr_renderer_bezier_curve_to(renderer, -6.1637, 2.4259, -4.1495, 3.9943, -3.5273, 4.5353);
    rr_renderer_bezier_curve_to(renderer, -2.9051, 5.0763, -3.001, 5.0558, -3.2318, 4.3537);
    rr_renderer_bezier_curve_to(renderer, -3.4625, 3.6516, -4.5613, 1.7025, -4.912, 0.3226);
    rr_renderer_bezier_curve_to(renderer, -5.2627, -1.0574, -4.7657, -3.3097, -5.336, -3.9258);
    rr_renderer_bezier_curve_to(renderer, -5.9063, -4.542, -8.0623, -4.2132, -8.3338, -3.3743);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 7.6912, -3.295);
    rr_renderer_bezier_curve_to(renderer, 7.9626, -2.4561, 7.1233, -0.1314, 6.3222, 1.1869);
    rr_renderer_bezier_curve_to(renderer, 5.5211, 2.5052, 3.5069, 4.0736, 2.8847, 4.6146);
    rr_renderer_bezier_curve_to(renderer, 2.2625, 5.1556, 2.3584, 5.1351, 2.5892, 4.433);
    rr_renderer_bezier_curve_to(renderer, 2.8199, 3.7309, 3.9187, 1.7818, 4.2694, 0.4019);
    rr_renderer_bezier_curve_to(renderer, 4.6201, -0.9781, 4.1231, -3.2304, 4.6934, -3.8465);
    rr_renderer_bezier_curve_to(renderer, 5.2637, -4.4627, 7.4197, -4.1339, 7.6912, -3.295);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.065, 14.727);
    rr_renderer_bezier_curve_to(renderer, 0.1258, 14.6895, 0.3165, 14.6895, 0.5072, 14.727);
    rr_renderer_line_to(renderer, 0.5072, 14.727);
    rr_renderer_bezier_curve_to(renderer, 0.6979, 14.7644, 0.8741, 14.8365, 1.0357, 14.9432);
    rr_renderer_line_to(renderer, 1.0357, 14.9432);
    rr_renderer_bezier_curve_to(renderer, 1.1974, 15.05, 1.3322, 15.1832, 1.4403, 15.3429);
    rr_renderer_line_to(renderer, 1.4403, 15.3429);
    rr_renderer_bezier_curve_to(renderer, 1.5483, 15.5026, 1.6213, 15.6766, 1.6592, 15.865);
    rr_renderer_line_to(renderer, 1.6592, 15.865);
    rr_renderer_bezier_curve_to(renderer, 1.6971, 16.0534, 1.6971, 16.2417, 1.6592, 16.4301);
    rr_renderer_line_to(renderer, 1.6592, 16.4301);
    rr_renderer_bezier_curve_to(renderer, 1.6213, 16.6185, 1.5483, 16.7925, 1.4403, 16.9523);
    rr_renderer_line_to(renderer, 1.4403, 16.9523);
    rr_renderer_bezier_curve_to(renderer, 1.3322, 17.112, 1.1974, 17.2452, 1.0357, 17.3519);
    rr_renderer_line_to(renderer, 1.0357, 17.3519);
    rr_renderer_bezier_curve_to(renderer, 0.8741, 17.4586, 0.6979, 17.5307, 0.5072, 17.5681);
    rr_renderer_line_to(renderer, 0.5072, 17.5681);
    rr_renderer_bezier_curve_to(renderer, 0.3165, 17.6056, 0.1258, 17.6056, -0.065, 17.5681);
    rr_renderer_line_to(renderer, -0.065, 17.5681);
    rr_renderer_bezier_curve_to(renderer, -0.2557, 17.5307, -0.4318, 17.4586, -0.5935, 17.3519);
    rr_renderer_line_to(renderer, -0.5935, 17.3519);
    rr_renderer_bezier_curve_to(renderer, -0.7552, 17.2452, -0.89, 17.112, -0.9981, 16.9523);
    rr_renderer_line_to(renderer, -0.9981, 16.9523);
    rr_renderer_bezier_curve_to(renderer, -1.1061, 16.7925, -1.1791, 16.6185, -1.217, 16.4301);
    rr_renderer_line_to(renderer, -1.217, 16.4301);
    rr_renderer_bezier_curve_to(renderer, -1.2549, 16.2417, -1.2549, 16.0534, -1.217, 15.865);
    rr_renderer_line_to(renderer, -1.217, 15.865);
    rr_renderer_bezier_curve_to(renderer, -1.1791, 15.6766, -1.1061, 15.5026, -0.9981, 15.3429);
    rr_renderer_line_to(renderer, -0.9981, 15.3429);
    rr_renderer_bezier_curve_to(renderer, -0.89, 15.1832, -0.7552, 15.05, -0.5935, 14.9432);
    rr_renderer_line_to(renderer, -0.5935, 14.9432);
    rr_renderer_bezier_curve_to(renderer, -0.4318, 14.8365, -0.2557, 14.7644, -0.065, 14.727);
    rr_renderer_line_to(renderer, -0.065, 14.727);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -9.5254, 3.1247);
    rr_renderer_bezier_curve_to(renderer, -9.7931, 3.1385, -10.0071, 3.038, -10.1675, 2.8231);
    rr_renderer_line_to(renderer, -13.6944, -1.9045);
    rr_renderer_bezier_curve_to(renderer, -13.8547, -2.1194, -13.7209, -2.1263, -13.2928, -1.9252);
    rr_renderer_line_to(renderer, -3.8754, 2.4982);
    rr_renderer_bezier_curve_to(renderer, -3.4473, 2.6992, -3.3672, 2.8067, -3.6349, 2.8205);
    rr_renderer_line_to(renderer, -9.5254, 3.1247);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff886d34);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 8.9228, 2.9719);
    rr_renderer_bezier_curve_to(renderer, 8.7478, 3.175, 8.5273, 3.2603, 8.2612, 3.2278);
    rr_renderer_line_to(renderer, 2.4066, 2.5113);
    rr_renderer_bezier_curve_to(renderer, 2.1404, 2.4787, 2.2279, 2.3772, 2.669, 2.2066);
    rr_renderer_line_to(renderer, 12.3734, -1.5456);
    rr_renderer_bezier_curve_to(renderer, 12.8145, -1.7162, 12.9476, -1.6999, 12.7726, -1.4968);
    rr_renderer_line_to(renderer, 8.9228, 2.9719);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffadadad);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -1.8097, -14.8467);
    rr_renderer_bezier_curve_to(renderer, -2.0953, -15.0601, -2.8854, -14.6733, -3.4432, -14.7533);
    rr_renderer_bezier_curve_to(renderer, -4.001, -14.8333, -4.6013, -15.275, -5.1565, -15.3269);
    rr_renderer_bezier_curve_to(renderer, -5.7116, -15.3788, -6.1598, -15.3222, -6.7741, -15.0647);
    rr_renderer_bezier_curve_to(renderer, -7.3884, -14.8071, -8.5229, -14.0486, -8.8425, -13.7817);
    rr_renderer_bezier_curve_to(renderer, -9.1621, -13.5148, -9.1461, -13.4617, -8.6917, -13.4633);
    rr_renderer_bezier_curve_to(renderer, -8.2372, -13.4648, -6.9308, -13.8409, -6.1161, -13.791);
    rr_renderer_bezier_curve_to(renderer, -5.3013, -13.7412, -4.4843, -13.2703, -3.8034, -13.1642);
    rr_renderer_bezier_curve_to(renderer, -3.1225, -13.0581, -2.3766, -13.1028, -2.0309, -13.1542);
    rr_renderer_bezier_curve_to(renderer, -1.6852, -13.2056, -1.7661, -13.1906, -1.7293, -13.4726);
    rr_renderer_bezier_curve_to(renderer, -1.6924, -13.7547, -1.524, -14.6333, -1.8097, -14.8467);
    rr_renderer_line_to(renderer, -1.8097, -14.8467);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffadadad);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.9887, -14.8799);
    rr_renderer_bezier_curve_to(renderer, 1.2743, -15.0934, 2.0644, -14.7065, 2.6222, -14.7865);
    rr_renderer_bezier_curve_to(renderer, 3.18, -14.8665, 3.7803, -15.3082, 4.3355, -15.3601);
    rr_renderer_bezier_curve_to(renderer, 4.8906, -15.412, 5.3387, -15.3554, 5.9531, -15.0979);
    rr_renderer_bezier_curve_to(renderer, 6.5674, -14.8403, 7.7019, -14.0818, 8.0215, -13.8149);
    rr_renderer_bezier_curve_to(renderer, 8.3411, -13.548, 8.325, -13.4949, 7.8706, -13.4965);
    rr_renderer_bezier_curve_to(renderer, 7.4162, -13.4981, 6.1097, -13.8741, 5.295, -13.8242);
    rr_renderer_bezier_curve_to(renderer, 4.4803, -13.7744, 3.6633, -13.3036, 2.9824, -13.1974);
    rr_renderer_bezier_curve_to(renderer, 2.3015, -13.0913, 1.5556, -13.1361, 1.2099, -13.1875);
    rr_renderer_bezier_curve_to(renderer, 0.8642, -13.2389, 0.9451, -13.2238, 0.9083, -13.5058);
    rr_renderer_bezier_curve_to(renderer, 0.8714, -13.7879, 0.703, -14.6665, 0.9887, -14.8799);
    rr_renderer_line_to(renderer, 0.9887, -14.8799);
    rr_renderer_fill(renderer);
}


static void rr_stick_draw(struct rr_renderer *renderer)
{
    rr_renderer_scale(renderer, 0.2f);
    rr_renderer_set_fill(renderer, 0xff654a1a);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -49.9396, 30.6202);
    rr_renderer_bezier_curve_to(renderer, -40.3708, 16.3457, -25.4870, 9.9840, -10.8178, 0.1822);
    rr_renderer_bezier_curve_to(renderer, 13.3980, -42.5608, -0.7490, -34.4026, 19.1822, -48.6982);
    rr_renderer_bezier_curve_to(renderer, 21.7822, -48.6982, 24.3822, -48.6982, 26.9822, -48.6982);
    rr_renderer_bezier_curve_to(renderer, 29.6780, -46.7942, 32.6715, -44.6799, 35.3822, -42.7654);
    rr_renderer_bezier_curve_to(renderer, 39.4612, -26.8375, 34.5994, -23.4694, 26.6056, -5.9798);
    rr_renderer_bezier_curve_to(renderer, 35.9019, -6.2985, 39.7395, -5.3940, 47.3822, -0.1666);
    rr_renderer_bezier_curve_to(renderer, 48.2687, 1.6956, 49.1552, 3.5579, 50.0417, 5.4202);
    rr_renderer_bezier_curve_to(renderer, 48.2904, 15.7743, 48.8512, 16.2041, 40.7822, 22.9432);
    rr_renderer_bezier_curve_to(renderer, 29.1909, 24.8369, 17.1497, 25.1155, 5.3822, 25.7295);
    rr_renderer_bezier_curve_to(renderer, -7.4095, 33.6933, -20.7424, 41.6506, -33.6178, 48.8798);
    rr_renderer_bezier_curve_to(renderer, -36.2178, 48.4343, -38.8178, 47.9887, -41.4178, 47.5431);
    rr_renderer_bezier_curve_to(renderer, -48.5271, 41.0764, -48.3481, 40.2203, -49.9396, 30.6202);
    rr_renderer_line_to(renderer, -49.9396, 30.6202);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xff7c5b1e);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -39.6178, 38.6887);
    rr_renderer_bezier_curve_to(renderer, -43.7781, 27.2389, -37.3132, 29.4868, -27.0178, 21.1515);
    rr_renderer_bezier_curve_to(renderer, -19.3716, 16.1042, -11.7313, 11.0607, -4.0955, 6.0202);
    rr_renderer_bezier_curve_to(renderer, 26.9178, -48.8122, 2.7634, -32.3026, 24.5822, -40.2982);
    rr_renderer_bezier_curve_to(renderer, 26.0667, -38.5014, 28.1207, -36.0151, 29.6369, -34.1798);
    rr_renderer_bezier_curve_to(renderer, 24.3963, -21.5571, 17.7562, -8.6521, 12.2104, 3.6202);
    rr_renderer_bezier_curve_to(renderer, 22.7916, 3.3316, 34.7453, -0.9682, 41.6417, 7.8202);
    rr_renderer_bezier_curve_to(renderer, 41.1552, 9.6742, 40.6687, 11.5282, 40.1822, 13.3822);
    rr_renderer_bezier_curve_to(renderer, 28.0928, 15.8735, 15.1030, 16.5792, 2.3822, 17.3295);
    rr_renderer_bezier_curve_to(renderer, -43.3372, 42.8204, -19.1155, 41.6124, -39.6178, 38.6887);
    rr_renderer_line_to(renderer, -39.6178, 38.6887);
    rr_renderer_fill(renderer);
}

void rr_renderer_draw_crown_petal(struct rr_renderer *renderer, uint8_t is_hell)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_scale(renderer, 1.0f);
    if (is_hell)
        rr_petal_crownhell_draw(renderer);
    else
        rr_petal_crown_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

static void draw_candy_lollipop(struct rr_renderer *renderer, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, sc);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Que keo (Stick)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 18.0f);
    rr_renderer_line_to(renderer, 0.0f, 62.0f);
    rr_renderer_set_stroke(renderer, 0xff9e8e7b);
    rr_renderer_set_line_width(renderer, 14.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xfffffdf7);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_stroke(renderer);

    // Dau keo tron
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, -12.0f, 35.0f);
    rr_renderer_set_fill(renderer, 0xffff5983);
    rr_renderer_fill(renderer);

    // Xoan oc vang
    rr_renderer_begin_path(renderer);
    for (float a = 0.0f; a <= 3.5f * (float)M_PI; a += 0.15f)
    {
        float r = a * 3.15f;
        float px = cosf(a) * r;
        float py = -12.0f + sinf(a) * r;
        if (a == 0.0f)
            rr_renderer_move_to(renderer, px, py);
        else
            rr_renderer_line_to(renderer, px, py);
    }
    rr_renderer_set_stroke(renderer, 0xffffe14a);
    rr_renderer_set_line_width(renderer, 8.0f);
    rr_renderer_stroke(renderer);

    // Vien dau keo
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, -12.0f, 35.0f);
    rr_renderer_set_stroke(renderer, 0xffad2b4d);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_stroke(renderer);

    // No tim o co que keo
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 0.0f, 26.0f);
        rr_renderer_line_to(renderer, dir * 16.0f, 19.0f);
        rr_renderer_line_to(renderer, dir * 14.0f, 33.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, 0xff9b4dff);
        rr_renderer_set_stroke(renderer, 0xff5e24a8);
        rr_renderer_set_line_width(renderer, 4.8f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);
    }

    rr_renderer_context_state_free(renderer, &cs);
}

static void draw_candy_corn(struct rr_renderer *renderer, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, sc);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Than cam (#FA8136)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -50.0f);
    rr_renderer_bezier_curve_to(renderer, 20.0f, -24.0f, 41.0f, 16.0f, 35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, 29.0f, 48.0f, -29.0f, 48.0f, -35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, -41.0f, 16.0f, -20.0f, -24.0f, 0.0f, -50.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xfffa8136);
    rr_renderer_fill(renderer);

    // Dinh chop trang (#FFF8EB)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -50.0f);
    rr_renderer_bezier_curve_to(renderer, 12.0f, -35.0f, 21.0f, -22.0f, 25.0f, -16.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, -10.0f, -25.0f, -16.0f);
    rr_renderer_bezier_curve_to(renderer, -21.0f, -22.0f, -12.0f, -35.0f, 0.0f, -50.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xfffff8eb);
    rr_renderer_set_stroke(renderer, 0xffba5c21);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Day vang (#FFE14A)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -31.0f, 15.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, 22.0f, 31.0f, 15.0f);
    rr_renderer_bezier_curve_to(renderer, 35.0f, 25.0f, 35.0f, 35.0f, 35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, 29.0f, 48.0f, -29.0f, 48.0f, -35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, -35.0f, 35.0f, -35.0f, 25.0f, -31.0f, 15.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xffffe14a);
    rr_renderer_set_stroke(renderer, 0xffba5c21);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Vien dam ngoai cung
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -50.0f);
    rr_renderer_bezier_curve_to(renderer, 20.0f, -24.0f, 41.0f, 16.0f, 35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, 29.0f, 48.0f, -29.0f, 48.0f, -35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, -41.0f, 16.0f, -20.0f, -24.0f, 0.0f, -50.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_stroke(renderer, 0xff9e4514);
    rr_renderer_set_line_width(renderer, 7.5f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cs);
}

static void draw_wrapped_candy(struct rr_renderer *renderer, float x, float y, float rot, float sc,
                               uint32_t bodyCol, uint32_t bodyStroke,
                               uint32_t wrapCol, uint32_t wrapStroke, uint32_t stripeCol)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, sc);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Hai tai giay goi keo 2 ben
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, dir * 22.0f, 0.0f);
        rr_renderer_line_to(renderer, dir * 48.0f, -21.0f);
        rr_renderer_quadratic_curve_to(renderer, dir * 54.0f, -7.0f, dir * 46.0f, 0.0f);
        rr_renderer_quadratic_curve_to(renderer, dir * 54.0f, 7.0f, dir * 48.0f, 21.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, wrapCol);
        rr_renderer_set_stroke(renderer, wrapStroke);
        rr_renderer_set_line_width(renderer, 6.8f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        // Gan giay xoan
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, dir * 29.0f, 0.0f);
        rr_renderer_line_to(renderer, dir * 42.0f, 0.0f);
        rr_renderer_set_stroke(renderer, wrapStroke);
        rr_renderer_set_line_width(renderer, 4.2f);
        rr_renderer_stroke(renderer);
    }

    // Than keo hinh oval
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 30.0f, 22.0f);
    rr_renderer_set_fill(renderer, bodyCol);
    rr_renderer_fill(renderer);

    // Soc trang tri tren than keo
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -12.0f, -18.0f);
    rr_renderer_quadratic_curve_to(renderer, -4.0f, 0.0f, -12.0f, 18.0f);
    rr_renderer_set_stroke(renderer, wrapCol);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 12.0f, -18.0f);
    rr_renderer_quadratic_curve_to(renderer, 20.0f, 0.0f, 12.0f, 18.0f);
    rr_renderer_set_stroke(renderer, wrapCol);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -21.0f);
    rr_renderer_quadratic_curve_to(renderer, 6.0f, 0.0f, 0.0f, 21.0f);
    rr_renderer_set_stroke(renderer, stripeCol);
    rr_renderer_set_line_width(renderer, 5.5f);
    rr_renderer_stroke(renderer);

    // Vien than keo
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 30.0f, 22.0f);
    rr_renderer_set_stroke(renderer, bodyStroke);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cs);
}

struct rr_renderer_spritesheet candy_sprites;

static void draw_candy_sprite_0(struct rr_renderer *renderer)
{
    draw_candy_lollipop(renderer, 0.0f, -2.0f, 0.2f, 0.22f);
}

static void draw_candy_sprite_1(struct rr_renderer *renderer)
{
    draw_candy_corn(renderer, 0.0f, 0.0f, 0.0f, 0.22f);
}

static void draw_candy_sprite_2(struct rr_renderer *renderer)
{
    draw_wrapped_candy(renderer, 0.0f, 0.0f, 0.25f, 0.23f,
                       0xfffa8136, 0xff9e3e14, 0xff9b4dff, 0xff5e24a8, 0xffffe14a);
}

uint8_t g_candy_h_variant = 0;

static void rr_petal_candy_h_draw(struct rr_renderer *renderer)
{
    render_sprite_from_cache(renderer, &candy_sprites, g_candy_h_variant % 3);
}

static void rr_petal_scythe_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_scale(renderer, 0.14f);
    rr_renderer_translate(renderer, -15.0f, -16.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Than can cheo dai (Chuoi can dai them 30%: tu (-44, -48) toi (-5, 100))
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -44.0f, -48.0f);
    rr_renderer_line_to(renderer, -5.0f, 100.0f);
    rr_renderer_set_stroke(renderer, 0xff333333);
    rr_renderer_set_line_width(renderer, 15.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xff444444);
    rr_renderer_set_line_width(renderer, 8.0f);
    rr_renderer_stroke(renderer);

    // Tay cam phu ben trai can
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -27.0f, 16.0f);
    rr_renderer_line_to(renderer, -45.0f, 22.0f);
    rr_renderer_set_stroke(renderer, 0xff333333);
    rr_renderer_set_line_width(renderer, 12.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xff444444);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_stroke(renderer);

    // 2. Luoi hai moc dai cong sau
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -36.0f, -47.0f);
    rr_renderer_bezier_curve_to(renderer, 12.0f, -68.0f, 68.0f, -36.0f, 74.0f, 26.0f);
    rr_renderer_bezier_curve_to(renderer, 56.0f, -8.0f, 22.0f, -36.0f, -16.0f, -27.0f);
    rr_renderer_line_to(renderer, -20.0f, -19.0f);
    rr_renderer_line_to(renderer, -26.0f, -27.0f);
    rr_renderer_line_to(renderer, -32.0f, -20.0f);
    rr_renderer_line_to(renderer, -38.0f, -29.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xffececec);
    rr_renderer_fill(renderer);

    // Song lung luoi hai
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -36.0f, -47.0f);
    rr_renderer_bezier_curve_to(renderer, 12.0f, -68.0f, 68.0f, -36.0f, 74.0f, 26.0f);
    rr_renderer_bezier_curve_to(renderer, 48.0f, -22.0f, 10.0f, -45.0f, -36.0f, -47.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xffd2d2d2);
    rr_renderer_fill(renderer);

    // Vien luoi hai
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -36.0f, -47.0f);
    rr_renderer_bezier_curve_to(renderer, 12.0f, -68.0f, 68.0f, -36.0f, 74.0f, 26.0f);
    rr_renderer_bezier_curve_to(renderer, 56.0f, -8.0f, 22.0f, -36.0f, -16.0f, -27.0f);
    rr_renderer_line_to(renderer, -20.0f, -19.0f);
    rr_renderer_line_to(renderer, -26.0f, -27.0f);
    rr_renderer_line_to(renderer, -32.0f, -20.0f);
    rr_renderer_line_to(renderer, -38.0f, -29.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_stroke(renderer, 0xff9c9c9c);
    rr_renderer_set_line_width(renderer, 5.6f);
    rr_renderer_stroke(renderer);

    // 3. Khau noi khien luc giac (-42, -38)
    struct rr_renderer_context_state col_s;
    rr_renderer_context_state_init(renderer, &col_s);
    rr_renderer_translate(renderer, -42.0f, -38.0f);
    rr_renderer_rotate(renderer, -0.25f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -16.0f);
    rr_renderer_line_to(renderer, 13.0f, -7.0f);
    rr_renderer_line_to(renderer, 13.0f, 9.0f);
    rr_renderer_line_to(renderer, 0.0f, 17.0f);
    rr_renderer_line_to(renderer, -13.0f, 9.0f);
    rr_renderer_line_to(renderer, -13.0f, -7.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xffdcdcdc);
    rr_renderer_set_stroke(renderer, 0xff9c9c9c);
    rr_renderer_set_line_width(renderer, 5.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Bieu tuong thoi nho giua khien
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -7.0f);
    rr_renderer_line_to(renderer, 5.5f, 0.0f);
    rr_renderer_line_to(renderer, 0.0f, 7.0f);
    rr_renderer_line_to(renderer, -5.5f, 0.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xff9c9c9c);
    rr_renderer_fill(renderer);
    rr_renderer_context_state_free(renderer, &col_s);

    rr_renderer_context_state_free(renderer, &cstate);
}

static uint32_t rr_darken_color(uint32_t color, float factor)
{
    uint32_t a = (color >> 24) & 0xff;
    uint32_t r = (uint32_t)(((color >> 16) & 0xff) * factor);
    uint32_t g = (uint32_t)(((color >> 8) & 0xff) * factor);
    uint32_t b = (uint32_t)((color & 0xff) * factor);
    return (a << 24) | (r << 16) | (g << 8) | b;
}

static void rr_petal_mimic_draw(struct rr_renderer *renderer, uint8_t rarity)
{
    struct rr_renderer_context_state st0;
    rr_renderer_context_state_init(renderer, &st0);
    rr_renderer_scale(renderer, 0.28f);
    rr_renderer_translate(renderer, 1.5f, 13.5f);

    (void)rarity;
    uint32_t fill_col = 0xffffffff;
    uint32_t stroke_col = 0xff444444;

    rr_renderer_set_fill(renderer, fill_col);
    rr_renderer_set_stroke(renderer, stroke_col);
    rr_renderer_set_line_width(renderer, 3.5f);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_cap(renderer, 1);

    // Question mark hook matching HTML
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -24.2f, -48.3f);
    rr_renderer_bezier_curve_to(renderer, -14.0f, -57.2f, 12.5f, -57.5f, 21.0f, -45.5f);
    rr_renderer_bezier_curve_to(renderer, 27.0f, -37.0f, 24.5f, -24.0f, 14.5f, -15.5f);
    rr_renderer_bezier_curve_to(renderer, 7.5f, -9.5f, 4.2f, -5.5f, 4.2f, 2.6f);
    rr_renderer_line_to(renderer, -11.4f, 2.6f);
    rr_renderer_bezier_curve_to(renderer, -11.4f, -7.5f, -8.5f, -14.0f, -0.5f, -21.5f);
    rr_renderer_bezier_curve_to(renderer, 5.0f, -26.5f, 6.8f, -32.0f, 4.5f, -36.5f);
    rr_renderer_bezier_curve_to(renderer, 1.8f, -41.5f, -9.5f, -42.0f, -19.6f, -36.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Question mark dot
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, -3.2f, 19.8f, 10.8f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &st0);
}

static void rr_petal_lentil_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st0;
    rr_renderer_context_state_init(renderer, &st0);
    rr_renderer_rotate(renderer, -0.58f);
    rr_renderer_set_fill(renderer, 0xfff5c942);
    rr_renderer_set_stroke(renderer, 0xffc7a236);
    rr_renderer_set_line_width(renderer, 3.8f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 12.6f, 11.34f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_context_state_free(renderer, &st0);
}

static void rr_petal_soul_splitter_draw(struct rr_renderer *renderer, uint8_t rarity)
{
    struct rr_renderer_context_state st0;
    rr_renderer_context_state_init(renderer, &st0);
    rr_renderer_translate(renderer, 0.0f, -2.0f);
    rr_renderer_rotate(renderer, -0.2967f);
    rr_renderer_scale(renderer, 0.45f);

    float R = 25.0f;
    float angTop = -M_PI * 0.5f;
    float angBot = 1.37f;

    uint8_t is_three = (rarity >= rr_rarity_id_hyper);

    if (!is_three)
    {
        // 2 pieces (Common -> Super/Ancient)
        float v1x = -3.8f, v1y = -9.8f;
        float v2x = 9.8f, v2y = 12.1f;
        float dx1 = -3.06f, dy1 = 1.03f;
        float dx2 = 3.06f, dy2 = -1.03f;

        // Piece 1: Left piece (with left eye and mouth)
        {
            struct rr_renderer_context_state st1;
            rr_renderer_context_state_init(renderer, &st1);
            rr_renderer_translate(renderer, dx1, dy1);
            rr_renderer_set_fill(renderer, 0xffffe862);
            rr_renderer_set_stroke(renderer, 0xffcebb50);
            rr_renderer_set_line_width(renderer, 3.5f);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);

            rr_renderer_begin_path(renderer);
            rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angBot, angTop, 0);
            rr_renderer_line_to(renderer, v1x, v1y);
            rr_renderer_line_to(renderer, v2x, v2y);
            rr_renderer_close_path(renderer);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            // Left eye
            rr_renderer_set_fill(renderer, 0xff21221f);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, -7.12f, -5.10f, 3.12f, 6.65f);
            rr_renderer_fill(renderer);
            // Pupil
            rr_renderer_set_fill(renderer, 0xffefefef);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -7.22f, -4.45f, 2.5f);
            rr_renderer_fill(renderer);

            // Sad mouth
            rr_renderer_set_stroke(renderer, 0xff21221f);
            rr_renderer_set_line_width(renderer, 1.85f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -6.2f, 10.0f);
            rr_renderer_quadratic_curve_to(renderer, 0.0f, 5.6f, 6.4f, 10.0f);
            rr_renderer_stroke(renderer);

            rr_renderer_context_state_free(renderer, &st1);
        }

        // Piece 2: Right piece (with right eye)
        {
            struct rr_renderer_context_state st2;
            rr_renderer_context_state_init(renderer, &st2);
            rr_renderer_translate(renderer, dx2, dy2);
            rr_renderer_set_fill(renderer, 0xffffe862);
            rr_renderer_set_stroke(renderer, 0xffcebb50);
            rr_renderer_set_line_width(renderer, 3.5f);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);

            rr_renderer_begin_path(renderer);
            rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angTop, angBot, 0);
            rr_renderer_line_to(renderer, v2x, v2y);
            rr_renderer_line_to(renderer, v1x, v1y);
            rr_renderer_close_path(renderer);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            // Right eye
            rr_renderer_set_fill(renderer, 0xff21221f);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 7.12f, -5.10f, 3.12f, 6.65f);
            rr_renderer_fill(renderer);
            // Pupil
            rr_renderer_set_fill(renderer, 0xffefefef);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 7.02f, -4.45f, 2.5f);
            rr_renderer_fill(renderer);

            rr_renderer_context_state_free(renderer, &st2);
        }
    }
    else
    {
        // 3 pieces (Hyper / Omega / Eternal / Unique)
        float angLeft = 2.76f;
        float v1x = -3.8f, v1y = -9.8f;
        float vMidX = 2.6f, vMidY = 0.6f;
        float vLeftMidX = -10.5f, vLeftMidY = 3.8f;
        float v2x = 9.8f, v2y = 12.1f;

        // Piece 1: Top-Left (Left eye)
        {
            struct rr_renderer_context_state st1;
            rr_renderer_context_state_init(renderer, &st1);
            rr_renderer_translate(renderer, -3.4f, -1.5f);
            rr_renderer_set_fill(renderer, 0xffffe862);
            rr_renderer_set_stroke(renderer, 0xffcebb50);
            rr_renderer_set_line_width(renderer, 3.5f);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);

            rr_renderer_begin_path(renderer);
            rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angLeft, angTop, 0);
            rr_renderer_line_to(renderer, v1x, v1y);
            rr_renderer_line_to(renderer, vMidX, vMidY);
            rr_renderer_line_to(renderer, vLeftMidX, vLeftMidY);
            rr_renderer_close_path(renderer);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            rr_renderer_set_fill(renderer, 0xff21221f);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, -7.12f, -5.10f, 3.12f, 6.65f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffefefef);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -7.22f, -4.45f, 2.5f);
            rr_renderer_fill(renderer);

            rr_renderer_context_state_free(renderer, &st1);
        }

        // Piece 2: Top-Right (Right eye)
        {
            struct rr_renderer_context_state st2;
            rr_renderer_context_state_init(renderer, &st2);
            rr_renderer_translate(renderer, 3.5f, -1.5f);
            rr_renderer_set_fill(renderer, 0xffffe862);
            rr_renderer_set_stroke(renderer, 0xffcebb50);
            rr_renderer_set_line_width(renderer, 3.5f);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);

            rr_renderer_begin_path(renderer);
            rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angTop, angBot, 0);
            rr_renderer_line_to(renderer, v2x, v2y);
            rr_renderer_line_to(renderer, vMidX, vMidY);
            rr_renderer_line_to(renderer, v1x, v1y);
            rr_renderer_close_path(renderer);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            rr_renderer_set_fill(renderer, 0xff21221f);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 7.12f, -5.10f, 3.12f, 6.65f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffefefef);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 7.02f, -4.45f, 2.5f);
            rr_renderer_fill(renderer);

            rr_renderer_context_state_free(renderer, &st2);
        }

        // Piece 3: Bottom (Mouth)
        {
            struct rr_renderer_context_state st3;
            rr_renderer_context_state_init(renderer, &st3);
            rr_renderer_translate(renderer, -0.4f, 3.9f);
            rr_renderer_set_fill(renderer, 0xffffe862);
            rr_renderer_set_stroke(renderer, 0xffcebb50);
            rr_renderer_set_line_width(renderer, 3.5f);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);

            rr_renderer_begin_path(renderer);
            rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angBot, angLeft, 0);
            rr_renderer_line_to(renderer, vLeftMidX, vLeftMidY);
            rr_renderer_line_to(renderer, vMidX, vMidY);
            rr_renderer_line_to(renderer, v2x, v2y);
            rr_renderer_close_path(renderer);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            rr_renderer_set_stroke(renderer, 0xff21221f);
            rr_renderer_set_line_width(renderer, 1.85f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -6.2f, 10.0f);
            rr_renderer_quadratic_curve_to(renderer, 0.0f, 5.6f, 6.4f, 10.0f);
            rr_renderer_stroke(renderer);

            rr_renderer_context_state_free(renderer, &st3);
        }
    }

    rr_renderer_context_state_free(renderer, &st0);
}

static void rr_draw_star_polygon(struct rr_renderer *renderer, int points, float rOut, float rIn, float rotOffset)
{
    rr_renderer_begin_path(renderer);
    int total = points * 2;
    for (int i = 0; i < total; i++)
    {
        float r = (i % 2 == 0) ? rOut : rIn;
        float a = rotOffset + (float)(i * M_PI) / (float)points;
        float x = cosf(a) * r;
        float y = sinf(a) * r;
        if (i == 0)
            rr_renderer_move_to(renderer, x, y);
        else
            rr_renderer_line_to(renderer, x, y);
    }
    rr_renderer_close_path(renderer);
}

static void rr_draw_regular_polygon(struct rr_renderer *renderer, int n, float r, float rotOffset)
{
    rr_renderer_begin_path(renderer);
    for (int i = 0; i < n; i++)
    {
        float a = rotOffset + (float)i * 2.0f * (float)M_PI / (float)n;
        float x = cosf(a) * r;
        float y = sinf(a) * r;
        if (i == 0)
            rr_renderer_move_to(renderer, x, y);
        else
            rr_renderer_line_to(renderer, x, y);
    }
    rr_renderer_close_path(renderer);
}

void rr_petal_snowflake_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_scale(renderer, 0.28f);

    // Pass 1: Outer crystal (#5FB1BF)
    rr_renderer_set_fill(renderer, 0xff5FB1BF);
    rr_draw_star_polygon(renderer, 4, 44.0f, 16.0f, (float)M_PI * 0.25f);
    rr_renderer_fill(renderer);
    for (int i = 0; i < 4; i++)
    {
        struct rr_renderer_context_state st_arm;
        rr_renderer_context_state_init(renderer, &st_arm);
        rr_renderer_rotate(renderer, (float)i * (float)M_PI * 0.5f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 10.0f, -11.0f);
        rr_renderer_line_to(renderer, 29.0f, -21.0f);
        rr_renderer_line_to(renderer, 25.0f, -10.0f);
        rr_renderer_line_to(renderer, 58.0f, 0.0f);
        rr_renderer_line_to(renderer, 25.0f, 10.0f);
        rr_renderer_line_to(renderer, 29.0f, 21.0f);
        rr_renderer_line_to(renderer, 10.0f, 11.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &st_arm);
    }

    // Pass 2: Inner crystal (#8AD3E3)
    rr_renderer_set_fill(renderer, 0xff8AD3E3);
    rr_draw_star_polygon(renderer, 4, 44.0f * 0.74f, 16.0f * 0.74f, (float)M_PI * 0.25f);
    rr_renderer_fill(renderer);
    for (int i = 0; i < 4; i++)
    {
        struct rr_renderer_context_state st_arm;
        rr_renderer_context_state_init(renderer, &st_arm);
        rr_renderer_rotate(renderer, (float)i * (float)M_PI * 0.5f);
        rr_renderer_scale(renderer, 0.74f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 10.0f, -11.0f);
        rr_renderer_line_to(renderer, 29.0f, -21.0f);
        rr_renderer_line_to(renderer, 25.0f, -10.0f);
        rr_renderer_line_to(renderer, 58.0f, 0.0f);
        rr_renderer_line_to(renderer, 25.0f, 10.0f);
        rr_renderer_line_to(renderer, 29.0f, 21.0f);
        rr_renderer_line_to(renderer, 10.0f, 11.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &st_arm);
    }

    // Pass 3: White highlights & core (#FFFFFF)
    rr_renderer_set_fill(renderer, 0xffffffff);
    for (int i = 0; i < 4; i++)
    {
        struct rr_renderer_context_state st_arm;
        rr_renderer_context_state_init(renderer, &st_arm);
        rr_renderer_rotate(renderer, (float)i * (float)M_PI * 0.5f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 15.0f, 0.0f);
        rr_renderer_line_to(renderer, 28.0f, -4.0f);
        rr_renderer_line_to(renderer, 41.0f, 0.0f);
        rr_renderer_line_to(renderer, 28.0f, 4.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &st_arm);
    }
    rr_draw_star_polygon(renderer, 4, 16.0f, 7.0f, 0.0f);
    rr_renderer_fill(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

void rr_petal_boulder_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_scale(renderer, 0.28f);

    // 4 spikes
    for (int i = 0; i < 4; i++)
    {
        struct rr_renderer_context_state st_spk;
        rr_renderer_context_state_init(renderer, &st_spk);
        rr_renderer_rotate(renderer, (float)M_PI * 0.25f + (float)i * (float)M_PI * 0.5f);

        rr_renderer_set_fill(renderer, 0xff755C3C);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 20.0f, -15.0f);
        rr_renderer_line_to(renderer, 57.0f, 0.0f);
        rr_renderer_line_to(renderer, 20.0f, 15.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        rr_renderer_set_fill(renderer, 0xffC29D6B);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 22.0f, -9.5f);
        rr_renderer_line_to(renderer, 48.0f, 0.0f);
        rr_renderer_line_to(renderer, 22.0f, 9.5f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        rr_renderer_context_state_free(renderer, &st_spk);
    }

    // Concentric octagons
    rr_renderer_set_fill(renderer, 0xff755C3C);
    rr_draw_regular_polygon(renderer, 8, 38.0f, (float)M_PI / 8.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_fill(renderer, 0xff9A7C55);
    rr_draw_regular_polygon(renderer, 8, 31.0f, (float)M_PI / 8.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_fill(renderer, 0xffC29D6B);
    rr_draw_regular_polygon(renderer, 8, 17.0f, (float)M_PI / 8.0f);
    rr_renderer_fill(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

void rr_petal_elemental_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_scale(renderer, 0.28f);

    static const uint32_t rainbow_colors[6] = {
        0xffFF6B6B, // Red
        0xffFFA94D, // Orange
        0xffFFE65D, // Yellow
        0xff7EEF6D, // Green
        0xff4DD9E8, // Cyan
        0xff9E78FF  // Violet
    };

    // Layer 1: Pure White (#FFFFFF) outer border
    rr_renderer_set_fill(renderer, 0xffffffff);
    for (int i = 0; i < 6; i++)
    {
        float baseAngle = -(float)M_PI * 0.5f + ((float)i * (float)M_PI * 2.0f) / 6.0f;
        float stepAngle = ((float)M_PI * 2.0f) / 24.0f;

        float a0 = baseAngle - stepAngle;
        float aPeak1 = baseAngle;
        float aMidValley = baseAngle + stepAngle;
        float aPeak2 = baseAngle + stepAngle * 2.0f;
        float a1 = baseAngle + stepAngle * 3.0f;

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 0.0f, 0.0f);
        rr_renderer_line_to(renderer, cosf(a0) * 27.0f, sinf(a0) * 27.0f);
        rr_renderer_line_to(renderer, cosf(aPeak1) * 57.0f, sinf(aPeak1) * 57.0f);
        rr_renderer_line_to(renderer, cosf(aMidValley) * 27.0f, sinf(aMidValley) * 27.0f);
        rr_renderer_line_to(renderer, cosf(aPeak2) * 46.0f, sinf(aPeak2) * 46.0f);
        rr_renderer_line_to(renderer, cosf(a1) * 27.0f, sinf(a1) * 27.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);
    }

    // Layer 2: 6 Rainbow segments
    for (int i = 0; i < 6; i++)
    {
        rr_renderer_set_fill(renderer, rainbow_colors[i]);
        float baseAngle = -(float)M_PI * 0.5f + ((float)i * (float)M_PI * 2.0f) / 6.0f;
        float stepAngle = ((float)M_PI * 2.0f) / 24.0f;

        float a0 = baseAngle - stepAngle;
        float aPeak1 = baseAngle;
        float aMidValley = baseAngle + stepAngle;
        float aPeak2 = baseAngle + stepAngle * 2.0f;
        float a1 = baseAngle + stepAngle * 3.0f;

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 0.0f, 0.0f);
        rr_renderer_line_to(renderer, cosf(a0) * 20.0f, sinf(a0) * 20.0f);
        rr_renderer_line_to(renderer, cosf(aPeak1) * 44.0f, sinf(aPeak1) * 44.0f);
        rr_renderer_line_to(renderer, cosf(aMidValley) * 20.0f, sinf(aMidValley) * 20.0f);
        rr_renderer_line_to(renderer, cosf(aPeak2) * 34.0f, sinf(aPeak2) * 34.0f);
        rr_renderer_line_to(renderer, cosf(a1) * 20.0f, sinf(a1) * 20.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);
    }

    // Layer 3: Center White 6-point star
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_draw_star_polygon(renderer, 6, 15.5f, 7.5f, -(float)M_PI * 0.5f);
    rr_renderer_fill(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

void rr_petal_dragon_egg_draw(struct rr_renderer *renderer, uint8_t egg_id, uint8_t rarity)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);

    uint32_t shell_color = 0xffd0c395;
    uint32_t stroke_color = 0xff695133;
    uint32_t inner_glow = 0xfffff0b8;

    switch (egg_id)
    {
    case rr_petal_id_ice_dragon_egg:
        shell_color = 0xff81CDCA;
        stroke_color = 0xff3B7874;
        inner_glow = 0xffA3DADA;
        break;
    case rr_petal_id_fire_dragon_egg:
        shell_color = 0xff542E2A;
        stroke_color = 0xff261312;
        inner_glow = 0xffFF6B6B;
        break;
    case rr_petal_id_lightning_dragon_egg:
        shell_color = 0xff20C4B8;
        stroke_color = 0xff178F86;
        inner_glow = 0xffffffff;
        break;
    case rr_petal_id_earth_dragon_egg:
        shell_color = 0xff9A7C55;
        stroke_color = 0xff695133;
        inner_glow = 0xffC29D6B;
        break;
    case rr_petal_id_rainbow_dragon_egg:
        shell_color = 0xffFFE65D;
        stroke_color = 0xffffffff; // PURE WHITE BORDER
        inner_glow = 0xff4DD9E8;
        break;
    default:
        break;
    }

    rr_renderer_set_fill(renderer, shell_color);
    rr_renderer_set_stroke(renderer, stroke_color);
    rr_renderer_set_line_width(renderer, 2.2f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -13.0f);
    rr_renderer_bezier_curve_to(renderer, 8.5f, -13.0f, 10.5f, -2.0f, 10.5f, 4.0f);
    rr_renderer_bezier_curve_to(renderer, 10.5f, 10.5f, 6.0f, 13.0f, 0.0f, 13.0f);
    rr_renderer_bezier_curve_to(renderer, -6.0f, 13.0f, -10.5f, 10.5f, -10.5f, 4.0f);
    rr_renderer_bezier_curve_to(renderer, -10.5f, -2.0f, -8.5f, -13.0f, 0.0f, -13.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_set_fill(renderer, inner_glow);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, -2.5f, -2.0f, 3.2f);
    rr_renderer_arc(renderer, 3.5f, 4.5f, 2.4f);
    rr_renderer_arc(renderer, 2.0f, -6.5f, 1.8f);
    rr_renderer_fill(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

void rr_petal_prehistoric_egg_draw(struct rr_renderer *renderer, uint8_t egg_id, uint8_t rarity)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);

    uint32_t shell_color = 0xffd0c395;
    uint32_t stroke_color = 0xff695133;
    uint32_t pattern_color = 0xfffff0b8;
    uint32_t accent_color = 0xffffffff;

    switch (egg_id)
    {
    case rr_petal_id_mosasaurus_egg:
        shell_color = 0xff2e6db4;   // Ocean Azure
        stroke_color = 0xff204e84;  // Deep Marine Navy
        pattern_color = 0xff4388d2; // Hydro Wave Tint
        accent_color = 0xfff6cf46;  // Amber Fin Glow
        break;
    case rr_petal_id_elasmosaurus_egg:
        shell_color = 0xff5860ae;   // Royal Indigo
        stroke_color = 0xff3e4485;  // Deep Indigo
        pattern_color = 0xff737cc5; // Soft Violet Belly Wave
        accent_color = 0xffa79647;  // Ancient Golden Spot
        break;
    case rr_petal_id_shonisaurus_egg:
        shell_color = 0xff6f907b;   // Leviathan Seafoam Sage
        stroke_color = 0xff54704a;  // Moss Green Shell Border
        pattern_color = 0xffa1bfac; // Pale Seafoam Markings
        accent_color = 0xff42583b;  // Deep Armored Scute Speckles
        break;
    case rr_petal_id_tarbosaurus_egg:
        shell_color = 0xffc4493d;   // Terracotta Crimson
        stroke_color = 0xff9b372e;  // Deep Crimson Rim
        pattern_color = 0xffb04036; // Apex Tiger Pattern
        accent_color = 0xfff97316;  // Hell Creek Magma Fleck
        break;
    default:
        break;
    }

    // Outer Egg Silhouette
    rr_renderer_set_fill(renderer, shell_color);
    rr_renderer_set_stroke(renderer, stroke_color);
    rr_renderer_set_line_width(renderer, 2.4f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -14.0f);
    rr_renderer_bezier_curve_to(renderer, 9.0f, -14.0f, 11.0f, -2.0f, 11.0f, 5.0f);
    rr_renderer_bezier_curve_to(renderer, 11.0f, 11.5f, 6.5f, 14.0f, 0.0f, 14.0f);
    rr_renderer_bezier_curve_to(renderer, -6.5f, 14.0f, -11.0f, 11.5f, -11.0f, 5.0f);
    rr_renderer_bezier_curve_to(renderer, -11.0f, -2.0f, -9.0f, -14.0f, 0.0f, -14.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Characteristic Patterns per Mob type:
    if (egg_id == rr_petal_id_mosasaurus_egg)
    {
        // Ocean currents / hydrodynamic waves
        rr_renderer_set_fill(renderer, pattern_color);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -7.0f, 2.0f);
        rr_renderer_bezier_curve_to(renderer, -3.0f, -4.0f, 3.0f, 6.0f, 7.0f, 1.0f);
        rr_renderer_bezier_curve_to(renderer, 7.5f, 5.5f, 4.0f, 8.5f, 0.0f, 9.0f);
        rr_renderer_bezier_curve_to(renderer, -4.0f, 8.5f, -7.0f, 5.5f, -7.0f, 2.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        // Hydro amber spots
        rr_renderer_set_fill(renderer, accent_color);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, -3.0f, -5.0f, 1.8f);
        rr_renderer_arc(renderer, 3.5f, -2.0f, 2.2f);
        rr_renderer_fill(renderer);
    }
    else if (egg_id == rr_petal_id_elasmosaurus_egg)
    {
        // Serpentine belly arc
        rr_renderer_set_fill(renderer, pattern_color);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 3.0f, 5.5f, 8.0f);
        rr_renderer_fill(renderer);

        // Golden amber spots
        rr_renderer_set_fill(renderer, accent_color);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, -2.5f, -4.0f, 2.0f);
        rr_renderer_arc(renderer, 2.5f, 1.0f, 2.5f);
        rr_renderer_arc(renderer, -1.5f, 7.0f, 1.6f);
        rr_renderer_fill(renderer);
    }
    else if (egg_id == rr_petal_id_shonisaurus_egg)
    {
        // Giant sea titan dermal plate patterns
        rr_renderer_set_fill(renderer, pattern_color);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 2.0f, 7.0f, 9.5f);
        rr_renderer_fill(renderer);

        rr_renderer_set_fill(renderer, accent_color);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0.0f, -6.0f, 2.2f);
        rr_renderer_arc(renderer, -4.0f, 0.0f, 2.0f);
        rr_renderer_arc(renderer, 4.0f, 0.0f, 2.0f);
        rr_renderer_arc(renderer, 0.0f, 6.0f, 2.5f);
        rr_renderer_fill(renderer);
    }
    else if (egg_id == rr_petal_id_tarbosaurus_egg)
    {
        // Apex predator jagged slash stripes
        rr_renderer_set_fill(renderer, pattern_color);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -8.0f, -5.0f);
        rr_renderer_line_to(renderer, -1.0f, -7.0f);
        rr_renderer_line_to(renderer, -4.0f, -2.0f);
        rr_renderer_close_path(renderer);

        rr_renderer_move_to(renderer, 8.0f, -1.0f);
        rr_renderer_line_to(renderer, 0.0f, 1.0f);
        rr_renderer_line_to(renderer, 6.0f, 4.0f);
        rr_renderer_close_path(renderer);

        rr_renderer_move_to(renderer, -7.0f, 5.0f);
        rr_renderer_line_to(renderer, 1.0f, 7.0f);
        rr_renderer_line_to(renderer, -3.0f, 10.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        // Core magma speck
        rr_renderer_set_fill(renderer, accent_color);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 2.0f, -3.5f, 2.0f);
        rr_renderer_arc(renderer, -2.0f, 2.5f, 1.7f);
        rr_renderer_fill(renderer);
    }

    rr_renderer_context_state_free(renderer, &st);
}

void rr_renderer_draw_petal(struct rr_renderer *renderer, uint8_t id,
                            uint8_t flags, uint8_t rarity)
{
    if (flags & 1)
    {
        if (id == rr_petal_id_candy_h)
        {
            render_sprite_from_cache(renderer, &candy_sprites, g_candy_h_variant % 3);
            return;
        }
        rr_renderer_scale(renderer, 50 / IMAGE_SIZE);
        rr_renderer_draw_clipped_image(
            renderer, &petal_cache, IMAGE_SIZE / 2 + IMAGE_SIZE * id,
            IMAGE_SIZE / 2, IMAGE_SIZE, IMAGE_SIZE, 0, 0);
        rr_renderer_scale(renderer, IMAGE_SIZE / 50);
    }
    else
    {
        switch (id)
        {
        case rr_petal_id_none:
            break;
        case rr_petal_id_basic:
            rr_renderer_set_stroke(renderer, 0xffcfcfcf);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_set_line_width(renderer, 3.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.0f, 0.0f, 10.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_pellet:
            rr_renderer_set_stroke(renderer, 0xffcfcfcf);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_set_line_width(renderer, 3.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.0f, 0.0f, 7.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_fossil:
            rr_renderer_scale(renderer, 0.2);
            rr_renderer_set_fill(renderer, 0xff95896a);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -51.08, -54.77);
            rr_renderer_line_to(renderer, 13.74, -69.95);
            rr_renderer_line_to(renderer, 72.00, -25.23);
            rr_renderer_line_to(renderer, 66.26, 33.85);
            rr_renderer_line_to(renderer, 19.49, 69.95);
            rr_renderer_line_to(renderer, -42.26, 56.50);
            rr_renderer_line_to(renderer, -72.00, 6.36);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffa49776);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -32.09, 42.41);
            rr_renderer_line_to(renderer, -55.97, 5.87);
            rr_renderer_line_to(renderer, -40.75, -41.54);
            rr_renderer_line_to(renderer, 11.02, -54.16);
            rr_renderer_line_to(renderer, 57.56, -18.49);
            rr_renderer_line_to(renderer, 51.47, 28.05);
            rr_renderer_line_to(renderer, 14.93, 54.15);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff9a8d6d);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -38.27, -7.08);
            rr_renderer_line_to(renderer, -19.24, 10.28);
            rr_renderer_line_to(renderer, -8.56, 34.66);
            rr_renderer_line_to(renderer, 19.49, 33.99);
            rr_renderer_line_to(renderer, 38.18, 8.28);
            rr_renderer_line_to(renderer, 31.17, -23.44);
            rr_renderer_line_to(renderer, 3.46, -37.46);
            rr_renderer_line_to(renderer, -24.25, -29.78);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 8.77, -10.99);
            rr_renderer_bezier_curve_to(renderer, 16.89, -8.95, 22.59, -1.65,
                                        22.59, 6.73);
            rr_renderer_line_to(renderer, 13.45, 6.73);
            rr_renderer_bezier_curve_to(renderer, 13.45, 2.54, 10.60, -1.11,
                                        6.54, -2.13);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 22.59, 6.73);
            rr_renderer_bezier_curve_to(renderer, 22.59, 14.64, 16.77, 21.36,
                                        8.93, 22.48);
            rr_renderer_line_to(renderer, 7.63, 13.40);
            rr_renderer_bezier_curve_to(renderer, 10.95, 12.92, 13.41, 10.08,
                                        13.41, 6.73);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -10.35, -6.86);
            rr_renderer_bezier_curve_to(renderer, -4.90, -11.07, 2.17, -12.58,
                                        8.87, -10.98);
            rr_renderer_line_to(renderer, 6.73, -2.05);
            rr_renderer_bezier_curve_to(renderer, 2.73, -3.01, -1.49, -2.11,
                                        -4.75, 0.41);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -21.80, 11.22);
            rr_renderer_bezier_curve_to(renderer, -20.07, 3.98, -15.93, -2.45,
                                        -10.05, -7.02);
            rr_renderer_line_to(renderer, -4.43, 0.23);
            rr_renderer_bezier_curve_to(renderer, -8.66, 3.51, -11.64, 8.14,
                                        -12.89, 13.35);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 3.56, 17.93);
            rr_renderer_bezier_curve_to(renderer, 3.56, 15.42, 5.59, 13.38,
                                        8.10, 13.38);
            rr_renderer_bezier_curve_to(renderer, 9.31, 13.38, 10.47, 13.86,
                                        11.32, 14.71);
            rr_renderer_bezier_curve_to(renderer, 12.17, 15.56, 12.65, 16.72,
                                        12.65, 17.93);
            rr_renderer_bezier_curve_to(renderer, 12.65, 20.44, 10.61, 22.47,
                                        8.10, 22.47);
            rr_renderer_bezier_curve_to(renderer, 5.59, 22.47, 3.56, 20.44,
                                        3.56, 17.93);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -12.76, 35.16);
            rr_renderer_bezier_curve_to(renderer, -20.42, 29.74, -23.98, 20.18,
                                        -21.72, 11.07);
            rr_renderer_line_to(renderer, -12.81, 13.28);
            rr_renderer_bezier_curve_to(renderer, -14.16, 18.72, -12.04, 24.43,
                                        -7.46, 27.67);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 24.80, 35.10);
            rr_renderer_bezier_curve_to(renderer, 13.52, 43.02, -1.51, 43.02,
                                        -12.79, 35.11);
            rr_renderer_line_to(renderer, -7.53, 27.60);
            rr_renderer_bezier_curve_to(renderer, 0.59, 33.30, 11.41, 33.30,
                                        19.54, 27.60);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -41.90, -10.06);
            rr_renderer_bezier_curve_to(renderer, -37.14, -28.29, -20.98,
                                        -41.24, -2.15, -41.92);
            rr_renderer_bezier_curve_to(renderer, 16.68, -42.61, 33.73, -30.85,
                                        39.79, -13.01);
            rr_renderer_bezier_curve_to(renderer, 45.86, 4.83, 39.50, 24.53,
                                        24.16, 35.47);
            rr_renderer_line_to(renderer, 18.83, 27.99);
            rr_renderer_bezier_curve_to(renderer, 30.87, 19.41, 35.85, 3.94,
                                        31.09, -10.06);
            rr_renderer_bezier_curve_to(renderer, 26.33, -24.06, 12.96, -33.28,
                                        -1.82, -32.74);
            rr_renderer_bezier_curve_to(renderer, -16.60, -32.21, -29.27,
                                        -22.04, -33.01, -7.73);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -17.42, 13.73);
            rr_renderer_bezier_curve_to(renderer, -29.24, 13.71, -39.48, 5.52,
                                        -42.08, -6.01);
            rr_renderer_line_to(renderer, -32.93, -8.08);
            rr_renderer_bezier_curve_to(renderer, -31.29, -0.82, -24.85, 4.34,
                                        -17.41, 4.35);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff84785c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -42.48, -8.00);
            rr_renderer_bezier_curve_to(renderer, -42.48, -10.51, -40.44,
                                        -12.54, -37.93, -12.54);
            rr_renderer_bezier_curve_to(renderer, -36.73, -12.54, -35.57,
                                        -12.07, -34.72, -11.21);
            rr_renderer_bezier_curve_to(renderer, -33.87, -10.36, -33.39, -9.20,
                                        -33.39, -8.00);
            rr_renderer_bezier_curve_to(renderer, -33.39, -5.49, -35.42, -3.45,
                                        -37.93, -3.45);
            rr_renderer_bezier_curve_to(renderer, -40.44, -3.45, -42.48, -5.49,
                                        -42.48, -8.00);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.2);
            break;
        case rr_petal_id_stinger:
            rr_renderer_set_fill(renderer, 0xff333333);
            rr_renderer_set_stroke(renderer, 0xff292929);
            rr_renderer_set_line_width(renderer, 3.0f);
            rr_renderer_set_line_join(renderer, 1.0f);
            rr_renderer_set_line_cap(renderer, 1.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 7.00, 0.00);
            rr_renderer_line_to(renderer, -3.50, 6.06);
            rr_renderer_line_to(renderer, -3.50, -6.06);
            rr_renderer_line_to(renderer, 7.00, 0.00);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_berry:
            rr_renderer_set_stroke(renderer, 0xffb8250b);
            rr_renderer_set_fill(renderer, 0xffe62e0e);
            rr_renderer_set_line_width(renderer, 3.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.0f, 0.0f, 7.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_shell:
            rr_renderer_scale(renderer, 0.15f);
            rr_renderer_set_fill(renderer, 0xffd2c6a7);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -64.46, -11.54);
            rr_renderer_line_to(renderer, -32.45, 17.66);
            rr_renderer_line_to(renderer, -14.48, 58.65);
            rr_renderer_line_to(renderer, 32.69, 57.52);
            rr_renderer_line_to(renderer, 64.14, 14.29);
            rr_renderer_line_to(renderer, 52.35, -39.05);
            rr_renderer_line_to(renderer, 5.73, -62.64);
            rr_renderer_line_to(renderer, -40.88, -49.72);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 14.67, -18.12);
            rr_renderer_bezier_curve_to(renderer, 28.33, -14.69, 37.91, -2.41,
                                        37.91, 11.68);
            rr_renderer_line_to(renderer, 22.55, 11.68);
            rr_renderer_bezier_curve_to(renderer, 22.55, 4.63, 17.76, -1.51,
                                        10.93, -3.22);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 37.91, 11.68);
            rr_renderer_bezier_curve_to(renderer, 37.91, 24.99, 28.12, 36.28,
                                        14.94, 38.17);
            rr_renderer_line_to(renderer, 12.75, 22.89);
            rr_renderer_bezier_curve_to(renderer, 18.34, 22.09, 22.48, 17.31,
                                        22.48, 11.68);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -17.49, -11.18);
            rr_renderer_bezier_curve_to(renderer, -8.31, -18.25, 3.57, -20.80,
                                        14.84, -18.10);
            rr_renderer_line_to(renderer, 11.25, -3.09);
            rr_renderer_bezier_curve_to(renderer, 4.51, -4.70, -2.58, -3.18,
                                        -8.07, 1.05);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -36.75, 19.23);
            rr_renderer_bezier_curve_to(renderer, -33.84, 7.06, -26.87, -3.76,
                                        -16.98, -11.44);
            rr_renderer_line_to(renderer, -7.52, 0.74);
            rr_renderer_bezier_curve_to(renderer, -14.64, 6.27, -19.66, 14.05,
                                        -21.75, 22.81);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 5.91, 30.51);
            rr_renderer_bezier_curve_to(renderer, 5.91, 26.29, 9.33, 22.87,
                                        13.55, 22.87);
            rr_renderer_bezier_curve_to(renderer, 15.58, 22.87, 17.53, 23.67,
                                        18.96, 25.10);
            rr_renderer_bezier_curve_to(renderer, 20.39, 26.54, 21.20, 28.48,
                                        21.20, 30.51);
            rr_renderer_bezier_curve_to(renderer, 21.20, 34.73, 17.78, 38.15,
                                        13.55, 38.15);
            rr_renderer_bezier_curve_to(renderer, 9.33, 38.15, 5.91, 34.73,
                                        5.91, 30.51);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -21.54, 59.49);
            rr_renderer_bezier_curve_to(renderer, -34.43, 50.38, -40.41, 34.30,
                                        -36.62, 18.99);
            rr_renderer_line_to(renderer, -21.63, 22.70);
            rr_renderer_bezier_curve_to(renderer, -23.90, 31.84, -20.32, 41.45,
                                        -12.63, 46.89);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 41.64, 59.40);
            rr_renderer_bezier_curve_to(renderer, 22.66, 72.71, -2.62, 72.72,
                                        -21.60, 59.40);
            rr_renderer_line_to(renderer, -12.74, 46.78);
            rr_renderer_bezier_curve_to(renderer, 0.92, 56.36, 19.12, 56.36,
                                        32.78, 46.78);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -70.55, -16.55);
            rr_renderer_bezier_curve_to(renderer, -62.55, -47.21, -35.37,
                                        -69.00, -3.70, -70.14);
            rr_renderer_bezier_curve_to(renderer, 27.98, -71.29, 56.66, -51.52,
                                        66.86, -21.52);
            rr_renderer_bezier_curve_to(renderer, 77.06, 8.49, 66.36, 41.63,
                                        40.55, 60.02);
            rr_renderer_line_to(renderer, 31.58, 47.44);
            rr_renderer_bezier_curve_to(renderer, 51.84, 33.01, 60.23, 7.00,
                                        52.23, -16.54);
            rr_renderer_bezier_curve_to(renderer, 44.22, -40.09, 21.72, -55.60,
                                        -3.14, -54.70);
            rr_renderer_bezier_curve_to(renderer, -27.99, -53.80, -49.32,
                                        -36.71, -55.60, -12.65);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -29.38, 23.46);
            rr_renderer_bezier_curve_to(renderer, -49.26, 23.42, -66.48, 9.64,
                                        -70.86, -9.75);
            rr_renderer_line_to(renderer, -55.47, -13.22);
            rr_renderer_bezier_curve_to(renderer, -52.72, -1.01, -41.88, 7.67,
                                        -29.35, 7.69);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffaa9e80);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -71.53, -13.09);
            rr_renderer_bezier_curve_to(renderer, -71.53, -17.31, -68.11,
                                        -20.73, -63.89, -20.73);
            rr_renderer_bezier_curve_to(renderer, -61.86, -20.73, -59.91,
                                        -19.93, -58.48, -18.49);
            rr_renderer_bezier_curve_to(renderer, -57.05, -17.06, -56.24,
                                        -15.12, -56.24, -13.09);
            rr_renderer_bezier_curve_to(renderer, -56.24, -8.87, -59.66, -5.45,
                                        -63.89, -5.45);
            rr_renderer_bezier_curve_to(renderer, -68.11, -5.45, -71.53, -8.87,
                                        -71.53, -13.09);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.15f);
            break;
        case rr_petal_id_peas:
            rr_renderer_set_stroke(renderer, 0xff709d45);
            rr_renderer_set_fill(renderer, 0xff8ac255);
            rr_renderer_set_line_width(renderer, 3.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.0f, 0.0f, 7.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_leaf:
            rr_renderer_scale(renderer, 0.2);
            rr_renderer_rotate(renderer, M_PI * 3 / 4);
            rr_renderer_set_fill(renderer, 0xff2e8513);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -42.50, 42.73);
            rr_renderer_bezier_curve_to(renderer, -66.06, 19.17, -66.06, -19.02,
                                        -42.50, -42.58);
            rr_renderer_bezier_curve_to(renderer, -31.19, -53.89, -15.85,
                                        -60.24, 0.15, -60.24);
            rr_renderer_bezier_curve_to(renderer, 16.15, -60.24, 31.49, -53.89,
                                        42.80, -42.58);
            rr_renderer_bezier_curve_to(renderer, 66.36, -19.02, 66.36, 19.17,
                                        42.80, 42.73);
            rr_renderer_bezier_curve_to(renderer, 19.25, 66.28, -18.94, 66.28,
                                        -42.50, 42.73);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff2e8513);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -59.02, -30.14);
            rr_renderer_bezier_curve_to(renderer, -67.01, -38.14, -67.01,
                                        -51.09, -59.02, -59.09);
            rr_renderer_bezier_curve_to(renderer, -55.18, -62.93, -49.97,
                                        -65.08, -44.55, -65.08);
            rr_renderer_bezier_curve_to(renderer, -39.12, -65.08, -33.91,
                                        -62.93, -30.07, -59.09);
            rr_renderer_bezier_curve_to(renderer, -22.08, -51.09, -22.08,
                                        -38.14, -30.07, -30.14);
            rr_renderer_bezier_curve_to(renderer, -38.07, -22.15, -51.03,
                                        -22.15, -59.02, -30.14);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff2e8513);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 4.38, -59.34);
            rr_renderer_line_to(renderer, -41.83, -64.86);
            rr_renderer_line_to(renderer, -29.53, -48.03);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3db11c);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0.06, 42.80);
            rr_renderer_bezier_curve_to(renderer, -23.49, 42.80, -42.58, 23.71,
                                        -42.58, 0.16);
            rr_renderer_quadratic_curve_to(renderer, -42.58, -23.57, -47.40,
                                           -47.29);
            rr_renderer_quadratic_curve_to(renderer, -23.67, -42.47, 0.06,
                                           -42.47);
            rr_renderer_bezier_curve_to(renderer, 23.61, -42.47, 42.69, -23.39,
                                        42.69, 0.16);
            rr_renderer_bezier_curve_to(renderer, 42.69, 23.71, 23.61, 42.80,
                                        0.06, 42.80);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff2e8513);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -17.00, -3.60);
            rr_renderer_bezier_curve_to(renderer, -20.72, -7.33, -20.72, -13.36,
                                        -17.00, -17.08);
            rr_renderer_bezier_curve_to(renderer, -15.22, -18.87, -12.79,
                                        -19.87, -10.27, -19.87);
            rr_renderer_bezier_curve_to(renderer, -7.74, -19.87, -5.32, -18.87,
                                        -3.53, -17.08);
            rr_renderer_line_to(renderer, 59.09, 45.54);
            rr_renderer_bezier_curve_to(renderer, 62.81, 49.26, 62.81, 55.29,
                                        59.09, 59.02);
            rr_renderer_bezier_curve_to(renderer, 55.37, 62.74, 49.34, 62.74,
                                        45.62, 59.02);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff2e8513);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -59.44, 4.49);
            rr_renderer_line_to(renderer, -64.96, -41.73);
            rr_renderer_line_to(renderer, -48.13, -29.42);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.2);
            break;
        case rr_petal_id_egg:
            rr_renderer_set_stroke(renderer, 0xffb08a48);
            rr_renderer_set_fill(renderer, 0xffddad5a);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0, 0, 12);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_spinosaurus_egg:
            rr_renderer_set_stroke(renderer, 0xff59733c);
            rr_renderer_set_fill(renderer, 0xff6d8d49);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 0, 0, 11, 14);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_set_fill(renderer, 0xffbf7a36);
            rr_renderer_set_stroke(renderer, 0xff99622b);
            rr_renderer_set_line_width(renderer, 1.5f);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 0, 0, 4, 9);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_beetle_egg:
            // Trung beetle mau MAC DINH (vo #d0c395 + long do #fff0b8 nhu anh
            // reference 416x414, khop 99.17%). RARITY the hien bang:
            //   - KICH THUOC: moi bac to hon ~14% (common 17 -> supernova ~43)
            //   - VIEN LINE quanh trung mau RARITY
            {
                float egg_scale = 17.0f / 117.0f * (1.0f + rarity * 0.14f);
                rr_renderer_scale(renderer, egg_scale);
                rr_renderer_translate(renderer, -207.5f, -169.8f);

                rr_renderer_set_fill(renderer, 0xffd0c395); // vo trung (mau mac dinh)
                rr_renderer_set_stroke(renderer, RR_RARITY_COLORS[rarity]);
                rr_renderer_set_line_width(renderer, 5.5f);
                rr_renderer_begin_path(renderer);
                rr_renderer_ellipse(renderer, 207.5f, 169.8f, 89.0f, 117.0f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);

                rr_renderer_set_fill(renderer, 0xfffff0b8); // long do (mau mac dinh)
                rr_renderer_begin_path(renderer);
                rr_renderer_ellipse(renderer, 207.5f, 169.8f, 67.7f, 95.5f);
                rr_renderer_fill(renderer);
            }
            break;
case rr_petal_id_honeybee_egg:
             rr_renderer_set_stroke(renderer, 0xffb08a48);
             rr_renderer_set_fill(renderer, 0xffddad5a);
             rr_renderer_set_line_width(renderer, 3);
             rr_renderer_begin_path(renderer);
             rr_renderer_arc(renderer, 0, 0, 12);
             rr_renderer_fill(renderer);
             rr_renderer_stroke(renderer);
             break;
         case rr_petal_id_magnet:
            rr_renderer_scale(renderer, 0.5);
            rr_renderer_translate(renderer, -20.00, 0.00);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_stroke(renderer, 0xff363685);
            rr_renderer_set_line_width(renderer, 28);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 39.50, 18.00);
            rr_renderer_quadratic_curve_to(renderer, 0.00, 30.00, 0.00, 0.00);
            rr_renderer_stroke(renderer);
            rr_renderer_set_stroke(renderer, 0xff4343a4);
            rr_renderer_set_line_width(renderer, 16.8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 40.00, 18.00);
            rr_renderer_quadratic_curve_to(renderer, 0.00, 30.00, 0.00, 0.00);
            rr_renderer_stroke(renderer);
            rr_renderer_set_stroke(renderer, 0xff853636);
            rr_renderer_set_line_width(renderer, 28);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 39.50, -18.00);
            rr_renderer_quadratic_curve_to(renderer, 0.00, -30.00, 0.00, 0.00);
            rr_renderer_stroke(renderer);
            rr_renderer_set_stroke(renderer, 0xffa44343);
            rr_renderer_set_line_width(renderer, 16.8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 40.00, -18.00);
            rr_renderer_quadratic_curve_to(renderer, 0.00, -30.00, 0.00, 0.00);
            rr_renderer_stroke(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_set_stroke(renderer, 0xff363685);
            rr_renderer_set_line_width(renderer, 28);
            rr_renderer_move_to(renderer, 39.50, 18.00);
            rr_renderer_quadratic_curve_to(renderer, 0.00, 30.00, 0.00, 0.00);
            rr_renderer_stroke(renderer);
            rr_renderer_set_stroke(renderer, 0xff4343a4);
            rr_renderer_set_line_width(renderer, 16.8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 40.00, 18.00);
            rr_renderer_quadratic_curve_to(renderer, 0.00, 30.00, 0.00, 0.00);
            rr_renderer_stroke(renderer);
            rr_renderer_set_line_cap(renderer, 0);
            rr_renderer_set_stroke(renderer, 0xff853636);
            rr_renderer_set_line_width(renderer, 28);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 39.50, -18.00);
            rr_renderer_quadratic_curve_to(renderer, 0.00, -30.00, 0.00, 0.00);
            rr_renderer_stroke(renderer);
            rr_renderer_set_stroke(renderer, 0xffa44343);
            rr_renderer_set_line_width(renderer, 16.8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 40.00, -18.00);
            rr_renderer_quadratic_curve_to(renderer, 0.00, -30.00, 0.00, 0.00);
            rr_renderer_stroke(renderer);
            rr_renderer_scale(renderer, 1 / 0.5);
            break;
        case rr_petal_id_uranium:
            rr_renderer_set_fill(renderer, 0xff63bf2e);
            rr_renderer_set_stroke(renderer, 0xff509b25);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -7.00, -5.00);
            rr_renderer_line_to(renderer, -1.00, -9.00);
            rr_renderer_line_to(renderer, 7.00, -6.00);
            rr_renderer_line_to(renderer, 9.00, 3.00);
            rr_renderer_line_to(renderer, 2.00, 9.00);
            rr_renderer_line_to(renderer, -5.00, 6.00);
            rr_renderer_line_to(renderer, -8.00, 2.00);
            rr_renderer_line_to(renderer, -7.00, -5.00);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_feather:
            rr_renderer_scale(renderer, 0.1);
            rr_renderer_set_fill(renderer, 0xffcccccc);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -42.33, 139.47);
            rr_renderer_bezier_curve_to(renderer, -56.51, 129.03, -69.45,
                                        114.44, -77.90, 101.65);
            rr_renderer_bezier_curve_to(renderer, -86.35, 88.87, -91.18, 72.53,
                                        -93.03, 62.77);
            rr_renderer_bezier_curve_to(renderer, -94.88, 53.01, -88.68, 51.02,
                                        -89.00, 43.11);
            rr_renderer_bezier_curve_to(renderer, -89.33, 35.19, -94.17, 24.62,
                                        -94.99, 15.27);
            rr_renderer_bezier_curve_to(renderer, -95.82, 5.92, -95.50, -5.64,
                                        -93.96, -12.99);
            rr_renderer_bezier_curve_to(renderer, -92.41, -20.33, -87.61,
                                        -22.66, -85.72, -28.81);
            rr_renderer_bezier_curve_to(renderer, -83.82, -34.95, -84.83,
                                        -41.96, -82.60, -49.86);
            rr_renderer_bezier_curve_to(renderer, -80.37, -57.76, -75.83,
                                        -69.96, -72.35, -76.22);
            rr_renderer_bezier_curve_to(renderer, -68.87, -82.48, -66.51,
                                        -80.84, -61.70, -87.41);
            rr_renderer_bezier_curve_to(renderer, -56.90, -93.98, -53.12,
                                        -103.21, -43.51, -115.65);
            rr_renderer_bezier_curve_to(renderer, -33.89, -128.08, -14.04,
                                        -155.20, -4.01, -162.01);
            rr_renderer_bezier_curve_to(renderer, 6.02, -168.82, 11.78, -160.87,
                                        16.68, -156.51);
            rr_renderer_bezier_curve_to(renderer, 21.58, -152.16, 22.73,
                                        -141.98, 25.38, -135.87);
            rr_renderer_bezier_curve_to(renderer, 28.03, -129.76, 29.60,
                                        -125.06, 32.59, -119.88);
            rr_renderer_bezier_curve_to(renderer, 35.58, -114.70, 41.09,
                                        -108.95, 43.32, -104.81);
            rr_renderer_bezier_curve_to(renderer, 45.55, -100.67, 44.18, -97.56,
                                        45.96, -95.05);
            rr_renderer_bezier_curve_to(renderer, 47.75, -92.54, 49.94, -94.21,
                                        54.05, -89.74);
            rr_renderer_bezier_curve_to(renderer, 58.15, -85.26, 66.64, -76.70,
                                        70.59, -68.21);
            rr_renderer_bezier_curve_to(renderer, 74.54, -59.73, 76.44, -44.85,
                                        77.73, -38.82);
            rr_renderer_bezier_curve_to(renderer, 79.02, -32.78, 76.95, -34.44,
                                        78.32, -32.00);
            rr_renderer_bezier_curve_to(renderer, 79.69, -29.57, 83.28, -29.96,
                                        85.95, -24.19);
            rr_renderer_bezier_curve_to(renderer, 88.62, -18.43, 93.09, -6.37,
                                        94.33, 2.59);
            rr_renderer_bezier_curve_to(renderer, 95.57, 11.54, 94.76, 23.09,
                                        93.40, 29.51);
            rr_renderer_bezier_curve_to(renderer, 92.04, 35.93, 86.61, 37.67,
                                        86.17, 41.12);
            rr_renderer_bezier_curve_to(renderer, 85.72, 44.57, 91.06, 44.53,
                                        90.74, 50.19);
            rr_renderer_bezier_curve_to(renderer, 90.42, 55.85, 91.87, 61.19,
                                        84.23, 75.09);
            rr_renderer_bezier_curve_to(renderer, 76.59, 88.99, 57.74, 118.74,
                                        44.89, 133.61);
            rr_renderer_bezier_curve_to(renderer, 32.05, 148.47, 21.70, 163.31,
                                        7.16, 164.29);
            rr_renderer_bezier_curve_to(renderer, -7.37, 165.27, -28.16, 149.91,
                                        -42.33, 139.47);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffe1e1e1);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -4.14, 148.08);
            rr_renderer_bezier_curve_to(renderer, -19.45, 143.29, -47.24,
                                        114.21, -58.71, 99.66);
            rr_renderer_bezier_curve_to(renderer, -70.17, 85.10, -75.27, 65.96,
                                        -72.92, 60.74);
            rr_renderer_bezier_curve_to(renderer, -70.57, 55.53, -44.85, 71.38,
                                        -44.61, 68.37);
            rr_renderer_bezier_curve_to(renderer, -44.37, 65.36, -66.01, 55.27,
                                        -71.50, 42.68);
            rr_renderer_bezier_curve_to(renderer, -77.00, 30.09, -83.54, -2.64,
                                        -77.57, -7.17);
            rr_renderer_bezier_curve_to(renderer, -71.61, -11.69, -36.99, 18.22,
                                        -35.69, 15.52);
            rr_renderer_bezier_curve_to(renderer, -34.40, 12.83, -65.96, -9.61,
                                        -69.79, -23.32);
            rr_renderer_bezier_curve_to(renderer, -73.62, -37.03, -65.90,
                                        -61.50, -58.68, -66.75);
            rr_renderer_bezier_curve_to(renderer, -51.47, -72.00, -28.78,
                                        -51.91, -26.49, -54.82);
            rr_renderer_bezier_curve_to(renderer, -24.21, -57.72, -49.36,
                                        -68.65, -45.00, -84.17);
            rr_renderer_bezier_curve_to(renderer, -40.63, -99.69, -10.73,
                                        -142.22, -0.33, -147.94);
            rr_renderer_bezier_curve_to(renderer, 10.06, -153.65, 12.10,
                                        -128.18, 17.37, -118.46);
            rr_renderer_bezier_curve_to(renderer, 22.65, -108.75, 31.75, -99.73,
                                        31.33, -89.66);
            rr_renderer_bezier_curve_to(renderer, 30.90, -79.59, 12.93, -59.57,
                                        14.84, -58.03);
            rr_renderer_bezier_curve_to(renderer, 16.76, -56.48, 34.75, -84.75,
                                        42.83, -80.38);
            rr_renderer_bezier_curve_to(renderer, 50.91, -76.02, 66.54, -45.50,
                                        63.32, -31.84);
            rr_renderer_bezier_curve_to(renderer, 60.11, -18.18, 21.87, -0.75,
                                        23.56, 1.58);
            rr_renderer_bezier_curve_to(renderer, 25.25, 3.90, 64.32, -23.19,
                                        73.48, -17.90);
            rr_renderer_bezier_curve_to(renderer, 82.64, -12.61, 83.96, 21.42,
                                        78.53, 33.31);
            rr_renderer_bezier_curve_to(renderer, 73.10, 45.20, 41.02, 49.75,
                                        40.88, 53.43);
            rr_renderer_bezier_curve_to(renderer, 40.74, 57.10, 78.98, 42.85,
                                        77.69, 55.35);
            rr_renderer_bezier_curve_to(renderer, 76.41, 67.85, 46.81, 112.96,
                                        33.18, 128.42);
            rr_renderer_bezier_curve_to(renderer, 19.54, 143.88, 11.18, 152.88,
                                        -4.14, 148.08);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffcccccc);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 5.32, 157.96);
            rr_renderer_bezier_curve_to(renderer, 0.54, 151.69, -8.43, 129.67,
                                        -13.46, 112.82);
            rr_renderer_bezier_curve_to(renderer, -18.49, 95.97, -22.89, 76.05,
                                        -24.89, 56.86);
            rr_renderer_bezier_curve_to(renderer, -26.88, 37.67, -28.15, 19.25,
                                        -25.42, -2.32);
            rr_renderer_bezier_curve_to(renderer, -22.69, -23.89, -11.36,
                                        -72.22, -8.50, -72.57);
            rr_renderer_bezier_curve_to(renderer, -5.64, -72.92, -8.77, -22.61,
                                        -8.28, -4.42);
            rr_renderer_bezier_curve_to(renderer, -7.78, 13.77, -7.61, 19.09,
                                        -5.53, 36.57);
            rr_renderer_bezier_curve_to(renderer, -3.45, 54.06, -0.52, 81.50,
                                        4.22, 100.49);
            rr_renderer_bezier_curve_to(renderer, 8.96, 119.48, 21.08, 142.20,
                                        22.90, 150.52);
            rr_renderer_bezier_curve_to(renderer, 24.73, 158.84, 18.11, 149.19,
                                        15.18, 150.43);
            rr_renderer_bezier_curve_to(renderer, 12.25, 151.67, 10.09, 164.23,
                                        5.32, 157.96);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.1);
            break;
        case rr_petal_id_azalea:
            rr_renderer_set_fill(renderer, 0xfff686bd);
            rr_renderer_set_stroke(renderer, 0xffc46b97);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -8.00, 0.00);
            rr_renderer_quadratic_curve_to(renderer, -12.94, -9.40, -2.47,
                                           -7.61);
            rr_renderer_quadratic_curve_to(renderer, 4.94, -15.22, 6.47, -4.70);
            rr_renderer_quadratic_curve_to(renderer, 16.00, -0.00, 6.47, 4.70);
            rr_renderer_quadratic_curve_to(renderer, 4.94, 15.22, -2.47, 7.61);
            rr_renderer_quadratic_curve_to(renderer, -12.94, 9.40, -8.00, 0.00);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_bone:
            rr_renderer_scale(renderer, 0.1);
            rr_renderer_set_fill(renderer, 0xffa19a84);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -52.31, 37.23);
            rr_renderer_bezier_curve_to(renderer, -52.33, 60.77, -46.34, 134.50,
                                        -40.29, 154.89);
            rr_renderer_bezier_curve_to(renderer, -34.24, 175.28, -24.57,
                                        167.82, -16.01, 159.56);
            rr_renderer_bezier_curve_to(renderer, -7.44, 151.30, 0.76, 120.55,
                                        11.09, 105.34);
            rr_renderer_bezier_curve_to(renderer, 21.42, 90.13, 40.78, 85.41,
                                        45.97, 68.28);
            rr_renderer_bezier_curve_to(renderer, 51.16, 51.15, 56.59, 11.68,
                                        42.23, 2.57);
            rr_renderer_bezier_curve_to(renderer, 27.87, -6.54, -24.43, 7.86,
                                        -40.19, 13.63);
            rr_renderer_bezier_curve_to(renderer, -55.94, 19.41, -52.29, 13.69,
                                        -52.31, 37.23);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffa19a84);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -52.68, -69.82);
            rr_renderer_bezier_curve_to(renderer, -52.68, -98.60, -29.35,
                                        -121.92, -0.58, -121.92);
            rr_renderer_bezier_curve_to(renderer, 13.24, -121.92, 26.49,
                                        -116.43, 36.26, -106.66);
            rr_renderer_bezier_curve_to(renderer, 46.03, -96.89, 51.52, -83.64,
                                        51.52, -69.82);
            rr_renderer_line_to(renderer, 51.52, 25.05);
            rr_renderer_bezier_curve_to(renderer, 51.52, 53.82, 28.19, 77.15,
                                        -0.58, 77.15);
            rr_renderer_bezier_curve_to(renderer, -29.35, 77.15, -52.68, 53.82,
                                        -52.68, 25.05);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffa19a84);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -22.68, -92.50);
            rr_renderer_bezier_curve_to(renderer, -22.68, -123.86, 2.74,
                                        -149.28, 34.09, -149.28);
            rr_renderer_bezier_curve_to(renderer, 49.15, -149.28, 63.60,
                                        -143.29, 74.24, -132.65);
            rr_renderer_bezier_curve_to(renderer, 84.89, -122.00, 90.87,
                                        -107.56, 90.87, -92.50);
            rr_renderer_bezier_curve_to(renderer, 90.87, -61.14, 65.45, -35.72,
                                        34.09, -35.72);
            rr_renderer_bezier_curve_to(renderer, 2.74, -35.72, -22.68, -61.14,
                                        -22.68, -92.50);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffa19a84);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -90.87, -105.73);
            rr_renderer_bezier_curve_to(renderer, -90.87, -140.11, -63.00,
                                        -167.99, -28.61, -167.99);
            rr_renderer_bezier_curve_to(renderer, -12.10, -167.99, 3.73,
                                        -161.43, 15.41, -149.75);
            rr_renderer_bezier_curve_to(renderer, 27.09, -138.08, 33.64,
                                        -122.24, 33.64, -105.73);
            rr_renderer_bezier_curve_to(renderer, 33.64, -71.34, 5.77, -43.47,
                                        -28.61, -43.47);
            rr_renderer_bezier_curve_to(renderer, -63.00, -43.47, -90.87,
                                        -71.34, -90.87, -105.73);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffa19a84);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -68.82, -58.24);
            rr_renderer_bezier_curve_to(renderer, -60.60, -62.02, -50.32,
                                        -57.21, -45.87, -47.49);
            rr_renderer_bezier_curve_to(renderer, -41.41, -37.77, -44.46,
                                        -26.82, -52.68, -23.04);
            rr_renderer_bezier_curve_to(renderer, -51.65, -36.45, -57.99,
                                        -50.28, -68.82, -58.24);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffa19a84);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 51.52, -11.06);
            rr_renderer_bezier_curve_to(renderer, 43.60, -14.45, 40.50, -24.97,
                                        44.60, -34.56);
            rr_renderer_bezier_curve_to(renderer, 48.70, -44.16, 58.44, -49.19,
                                        66.37, -45.81);
            rr_renderer_bezier_curve_to(renderer, 56.03, -37.81, 50.16, -24.06,
                                        51.52, -11.06);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffccc3a8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -73.96, -105.73);
            rr_renderer_bezier_curve_to(renderer, -73.96, -130.77, -53.66,
                                        -151.07, -28.62, -151.07);
            rr_renderer_bezier_curve_to(renderer, -16.59, -151.07, -5.06,
                                        -146.30, 3.45, -137.79);
            rr_renderer_bezier_curve_to(renderer, 11.95, -129.29, 16.73,
                                        -117.76, 16.73, -105.73);
            rr_renderer_bezier_curve_to(renderer, 16.73, -80.69, -3.57, -60.39,
                                        -28.62, -60.39);
            rr_renderer_bezier_curve_to(renderer, -53.66, -60.39, -73.96,
                                        -80.69, -73.96, -105.73);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffccc3a8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -7.20, -92.50);
            rr_renderer_bezier_curve_to(renderer, -7.20, -114.65, 10.76,
                                        -132.61, 32.91, -132.61);
            rr_renderer_bezier_curve_to(renderer, 43.55, -132.61, 53.75,
                                        -128.38, 61.28, -120.86);
            rr_renderer_bezier_curve_to(renderer, 68.80, -113.34, 73.02,
                                        -103.13, 73.02, -92.50);
            rr_renderer_bezier_curve_to(renderer, 73.02, -70.34, 55.07, -52.38,
                                        32.91, -52.38);
            rr_renderer_bezier_curve_to(renderer, 10.76, -52.38, -7.20, -70.34,
                                        -7.20, -92.50);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffccc3a8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -34.91, -65.73);
            rr_renderer_bezier_curve_to(renderer, -34.91, -84.69, -19.54,
                                        -100.05, -0.58, -100.05);
            rr_renderer_bezier_curve_to(renderer, 8.52, -100.05, 17.26, -96.44,
                                        23.69, -90.00);
            rr_renderer_bezier_curve_to(renderer, 30.13, -83.56, 33.75, -74.83,
                                        33.75, -65.73);
            rr_renderer_line_to(renderer, 33.75, 27.85);
            rr_renderer_bezier_curve_to(renderer, 33.75, 46.81, 18.38, 62.18,
                                        -0.58, 62.18);
            rr_renderer_bezier_curve_to(renderer, -19.54, 62.18, -34.91, 46.81,
                                        -34.91, 27.85);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffccc3a8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -58.03, -70.99);
            rr_renderer_bezier_curve_to(renderer, -46.22, -76.41, -31.45,
                                        -69.48, -25.05, -55.50);
            rr_renderer_bezier_curve_to(renderer, -18.65, -41.52, -23.04,
                                        -25.80, -34.85, -20.37);
            rr_renderer_bezier_curve_to(renderer, -33.37, -39.65, -42.47,
                                        -59.53, -58.03, -70.99);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffccc3a8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 33.68, -7.44);
            rr_renderer_bezier_curve_to(renderer, 21.74, -12.55, 17.08, -28.42,
                                        23.27, -42.89);
            rr_renderer_bezier_curve_to(renderer, 29.46, -57.36, 44.16, -64.95,
                                        56.10, -59.84);
            rr_renderer_bezier_curve_to(renderer, 40.51, -47.78, 31.65, -27.05,
                                        33.68, -7.44);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffccc3a8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -34.86, 32.84);
            rr_renderer_bezier_curve_to(renderer, -34.78, 55.20, -32.89, 134.49,
                                        -27.27, 144.72);
            rr_renderer_bezier_curve_to(renderer, -21.65, 154.94, -10.65,
                                        107.64, -1.11, 94.20);
            rr_renderer_bezier_curve_to(renderer, 8.43, 80.76, 24.32, 77.14,
                                        29.98, 64.07);
            rr_renderer_bezier_curve_to(renderer, 35.63, 51.01, 34.39, 25.98,
                                        32.81, 15.80);
            rr_renderer_bezier_curve_to(renderer, 31.24, 5.63, 30.61, 3.90,
                                        20.51, 3.03);
            rr_renderer_bezier_curve_to(renderer, 10.42, 2.16, -18.53, 5.63,
                                        -27.76, 10.60);
            rr_renderer_bezier_curve_to(renderer, -36.98, 15.57, -34.94, 10.49,
                                        -34.86, 32.84);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffa19a84);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 7.47, -143.30);
            rr_renderer_bezier_curve_to(renderer, 1.81, -142.27, -5.01, -135.42,
                                        -8.75, -128.12);
            rr_renderer_bezier_curve_to(renderer, -12.48, -120.82, -14.33,
                                        -108.01, -14.95, -99.50);
            rr_renderer_bezier_curve_to(renderer, -15.58, -90.99, -15.91,
                                        -73.74, -12.48, -77.05);
            rr_renderer_bezier_curve_to(renderer, -9.06, -80.37, -0.70, -109.86,
                                        5.58, -119.41);
            rr_renderer_bezier_curve_to(renderer, 11.86, -128.95, 24.90,
                                        -130.32, 25.22, -134.30);
            rr_renderer_bezier_curve_to(renderer, 25.53, -138.28, 13.13,
                                        -144.33, 7.47, -143.30);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffa19a84);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -1.89, 81.84);
            rr_renderer_bezier_curve_to(renderer, -1.17, 64.91, -2.93, 2.25,
                                        -1.27, 3.29);
            rr_renderer_bezier_curve_to(renderer, 0.39, 4.33, 8.80, 71.13, 8.07,
                                        88.07);
            rr_renderer_bezier_curve_to(renderer, 7.34, 105.00, -3.97, 105.92,
                                        -5.63, 104.88);
            rr_renderer_bezier_curve_to(renderer, -7.29, 103.84, -2.62, 98.77,
                                        -1.89, 81.84);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.1);
            break;
        case rr_petal_id_web:
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_set_stroke(renderer, 0xffcfcfcf);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 11.00, 0.00);
            rr_renderer_quadratic_curve_to(renderer, 4.32, 3.14, 3.40, 10.46);
            rr_renderer_quadratic_curve_to(renderer, -1.65, 5.08, -8.90, 6.47);
            rr_renderer_quadratic_curve_to(renderer, -5.34, -0.00, -8.90,
                                           -6.47);
            rr_renderer_quadratic_curve_to(renderer, -1.65, -5.08, 3.40,
                                           -10.46);
            rr_renderer_quadratic_curve_to(renderer, 4.32, -3.14, 11.00, 0.00);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_seed:
            rr_renderer_scale(renderer, 0.1);
            rr_renderer_set_fill(renderer, 0xffb07200);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 80.90, -82.33);
            rr_renderer_bezier_curve_to(renderer, 125.72, -37.51, 125.72, 35.15,
                                        80.90, 79.97);
            rr_renderer_bezier_curve_to(renderer, 59.38, 101.49, 30.19, 113.58,
                                        -0.25, 113.58);
            rr_renderer_bezier_curve_to(renderer, -30.68, 113.58, -59.87,
                                        101.49, -81.40, 79.97);
            rr_renderer_bezier_curve_to(renderer, -126.21, 35.15, -126.21,
                                        -37.51, -81.40, -82.33);
            rr_renderer_bezier_curve_to(renderer, -36.58, -127.15, 36.08,
                                        -127.15, 80.90, -82.33);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffb07200);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 95.58, 39.57);
            rr_renderer_bezier_curve_to(renderer, 110.79, 54.78, 110.79, 79.44,
                                        95.58, 94.65);
            rr_renderer_bezier_curve_to(renderer, 88.27, 101.95, 78.37, 106.05,
                                        68.04, 106.05);
            rr_renderer_bezier_curve_to(renderer, 57.71, 106.05, 47.80, 101.95,
                                        40.50, 94.65);
            rr_renderer_bezier_curve_to(renderer, 25.29, 79.44, 25.29, 54.78,
                                        40.50, 39.57);
            rr_renderer_bezier_curve_to(renderer, 55.71, 24.36, 80.37, 24.36,
                                        95.58, 39.57);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc98200);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -0.25, -82.33);
            rr_renderer_bezier_curve_to(renderer, 44.57, -82.33, 80.90, -46.00,
                                        80.90, -1.18);
            rr_renderer_quadratic_curve_to(renderer, 80.90, 34.64, 71.39,
                                           70.45);
            rr_renderer_quadratic_curve_to(renderer, 35.57, 79.97, -0.25,
                                           79.97);
            rr_renderer_bezier_curve_to(renderer, -45.07, 79.97, -81.40, 43.64,
                                        -81.40, -1.18);
            rr_renderer_bezier_curve_to(renderer, -81.40, -46.00, -45.07,
                                        -82.33, -0.25, -82.33);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffb07200);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -74.23, -77.81);
            rr_renderer_bezier_curve_to(renderer, -15.66, -81.51, 35.64, -38.94,
                                        42.81, 19.30);
            rr_renderer_line_to(renderer, 6.68, 23.75);
            rr_renderer_bezier_curve_to(renderer, 1.86, -15.37, -32.60, -43.96,
                                        -71.93, -41.48);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffb07200);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 37.65, 9.86);
            rr_renderer_bezier_curve_to(renderer, 44.74, 16.95, 44.74, 28.44,
                                        37.65, 35.53);
            rr_renderer_bezier_curve_to(renderer, 34.25, 38.93, 29.63, 40.84,
                                        24.82, 40.84);
            rr_renderer_bezier_curve_to(renderer, 20.00, 40.84, 15.39, 38.93,
                                        11.98, 35.53);
            rr_renderer_bezier_curve_to(renderer, 4.89, 28.44, 4.89, 16.95,
                                        11.98, 9.86);
            rr_renderer_bezier_curve_to(renderer, 19.07, 2.77, 30.56, 2.77,
                                        37.65, 9.86);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.1);
            break;
        case rr_petal_id_gravel:
            rr_renderer_set_stroke(renderer, 0xff606060);
            rr_renderer_set_fill(renderer, 0xff777777);
            rr_renderer_set_line_width(renderer, 3.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.0f, 0.0f, 7.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_club:
            rr_renderer_scale(renderer, 0.2);
            rr_renderer_set_fill(renderer, 0xff7d6c64);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 72.00, 2.38);
            rr_renderer_bezier_curve_to(renderer, 72.00, 31.37, 48.94, 54.87,
                                        20.50, 54.87);
            rr_renderer_bezier_curve_to(renderer, 6.84, 54.87, -6.26, 49.34,
                                        -15.92, 39.49);
            rr_renderer_bezier_curve_to(renderer, -25.58, 29.65, -31.00, 16.30,
                                        -31.00, 2.38);
            rr_renderer_bezier_curve_to(renderer, -31.00, -26.61, -7.94, -50.12,
                                        20.50, -50.12);
            rr_renderer_bezier_curve_to(renderer, 48.94, -50.12, 72.00, -26.61,
                                        72.00, 2.38);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff7d6c64);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 33.82, 37.00);
            rr_renderer_bezier_curve_to(renderer, 33.82, 56.04, 18.68, 71.48,
                                        0.00, 71.48);
            rr_renderer_bezier_curve_to(renderer, -8.97, 71.48, -17.57, 67.84,
                                        -23.92, 61.38);
            rr_renderer_bezier_curve_to(renderer, -30.26, 54.91, -33.82, 46.14,
                                        -33.82, 37.00);
            rr_renderer_bezier_curve_to(renderer, -33.82, 17.96, -18.68, 2.52,
                                        0.00, 2.52);
            rr_renderer_bezier_curve_to(renderer, 18.68, 2.52, 33.82, 17.96,
                                        33.82, 37.00);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff7d6c64);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 31.00, 2.38);
            rr_renderer_bezier_curve_to(renderer, 31.00, 31.37, 7.95, 54.87,
                                        -20.50, 54.87);
            rr_renderer_bezier_curve_to(renderer, -34.16, 54.87, -47.26, 49.34,
                                        -56.92, 39.49);
            rr_renderer_bezier_curve_to(renderer, -66.58, 29.65, -72.00, 16.30,
                                        -72.00, 2.38);
            rr_renderer_bezier_curve_to(renderer, -72.00, -26.61, -48.94,
                                        -50.12, -20.50, -50.12);
            rr_renderer_bezier_curve_to(renderer, 7.95, -50.12, 31.00, -26.61,
                                        31.00, 2.38);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff917d73);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 58.38, 3.81);
            rr_renderer_bezier_curve_to(renderer, 58.38, 25.13, 41.42, 42.41,
                                        20.50, 42.41);
            rr_renderer_bezier_curve_to(renderer, 10.45, 42.41, 0.82, 38.34,
                                        -6.28, 31.10);
            rr_renderer_bezier_curve_to(renderer, -13.39, 23.86, -17.38, 14.05,
                                        -17.38, 3.81);
            rr_renderer_bezier_curve_to(renderer, -17.38, -17.51, -0.42, -34.79,
                                        20.50, -34.79);
            rr_renderer_bezier_curve_to(renderer, 41.42, -34.79, 58.38, -17.51,
                                        58.38, 3.81);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff917d73);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 17.38, 3.81);
            rr_renderer_bezier_curve_to(renderer, 17.38, 25.13, 0.42, 42.41,
                                        -20.50, 42.41);
            rr_renderer_bezier_curve_to(renderer, -30.54, 42.41, -40.18, 38.34,
                                        -47.28, 31.10);
            rr_renderer_bezier_curve_to(renderer, -54.38, 23.86, -58.37, 14.05,
                                        -58.37, 3.81);
            rr_renderer_bezier_curve_to(renderer, -58.37, -17.51, -41.42,
                                        -34.79, -20.50, -34.79);
            rr_renderer_bezier_curve_to(renderer, 0.42, -34.79, 17.38, -17.51,
                                        17.38, 3.81);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff917d73);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 20.88, 37.00);
            rr_renderer_bezier_curve_to(renderer, 20.88, 48.75, 11.53, 58.28,
                                        0.00, 58.28);
            rr_renderer_bezier_curve_to(renderer, -5.54, 58.28, -10.85, 56.04,
                                        -14.76, 52.05);
            rr_renderer_bezier_curve_to(renderer, -18.68, 48.06, -20.88, 42.64,
                                        -20.88, 37.00);
            rr_renderer_bezier_curve_to(renderer, -20.88, 25.24, -11.53, 15.72,
                                        0.00, 15.72);
            rr_renderer_bezier_curve_to(renderer, 11.53, 15.72, 20.88, 25.24,
                                        20.88, 37.00);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff6a5045);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -22.82, -44.69);
            rr_renderer_line_to(renderer, -13.86, 4.25);
            rr_renderer_line_to(renderer, 1.65, 4.76);
            rr_renderer_line_to(renderer, -5.59, -38.66);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff6a5045);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 22.84, -44.69);
            rr_renderer_line_to(renderer, 13.88, 4.25);
            rr_renderer_line_to(renderer, -1.62, 4.76);
            rr_renderer_line_to(renderer, 5.61, -38.66);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff6a5045);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -14.10, 1.74);
            rr_renderer_bezier_curve_to(renderer, -14.10, -6.08, -7.78, -12.42,
                                        0.01, -12.42);
            rr_renderer_bezier_curve_to(renderer, 3.75, -12.42, 7.34, -10.92,
                                        9.99, -8.27);
            rr_renderer_bezier_curve_to(renderer, 12.64, -5.62, 14.12, -2.02,
                                        14.12, 1.74);
            rr_renderer_bezier_curve_to(renderer, 14.12, 9.55, 7.81, 15.89,
                                        0.01, 15.89);
            rr_renderer_bezier_curve_to(renderer, -7.78, 15.89, -14.10, 9.55,
                                        -14.10, 1.74);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff6a5045);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -23.10, -48.31);
            rr_renderer_bezier_curve_to(renderer, -23.10, -61.10, -12.75,
                                        -71.48, 0.01, -71.48);
            rr_renderer_bezier_curve_to(renderer, 6.14, -71.48, 12.02, -69.04,
                                        16.36, -64.69);
            rr_renderer_bezier_curve_to(renderer, 20.69, -60.34, 23.13, -54.45,
                                        23.13, -48.31);
            rr_renderer_bezier_curve_to(renderer, 23.13, -35.51, 12.78, -25.13,
                                        0.01, -25.13);
            rr_renderer_bezier_curve_to(renderer, -12.75, -25.13, -23.10,
                                        -35.51, -23.10, -48.31);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff856456);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 9.73, -47.69);
            rr_renderer_line_to(renderer, 0.01, 2.01);
            rr_renderer_line_to(renderer, -9.71, -47.69);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff856456);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -9.71, -48.30);
            rr_renderer_bezier_curve_to(renderer, -9.71, -53.68, -5.36, -58.04,
                                        0.01, -58.04);
            rr_renderer_bezier_curve_to(renderer, 2.59, -58.04, 5.06, -57.02,
                                        6.88, -55.19);
            rr_renderer_bezier_curve_to(renderer, 8.71, -53.36, 9.73, -50.89,
                                        9.73, -48.30);
            rr_renderer_bezier_curve_to(renderer, 9.73, -42.92, 5.38, -38.56,
                                        0.01, -38.56);
            rr_renderer_bezier_curve_to(renderer, -5.36, -38.56, -9.71, -42.92,
                                        -9.71, -48.30);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.2);
            break;
        case rr_petal_id_crest:
            rr_renderer_scale(renderer, 0.25);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -71.19, -49.99);
            rr_renderer_bezier_curve_to(renderer, -61.70, -54.48, -41.04,
                                        -34.08, -25.06, -4.44);
            rr_renderer_bezier_curve_to(renderer, -9.07, 25.20, -3.81, 52.86,
                                        -13.30, 57.34);
            rr_renderer_bezier_curve_to(renderer, -12.07, 44.28, -19.12, 21.45,
                                        -31.46, -1.42);
            rr_renderer_bezier_curve_to(renderer, -43.79, -24.29, -59.23,
                                        -43.16, -71.19, -49.99);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -71.02, -45.90);
            rr_renderer_bezier_curve_to(renderer, -72.01, -47.74, -71.74,
                                        -49.74, -70.40, -50.37);
            rr_renderer_bezier_curve_to(renderer, -69.77, -50.67, -68.96,
                                        -50.61, -68.17, -50.20);
            rr_renderer_bezier_curve_to(renderer, -67.38, -49.79, -66.67,
                                        -49.06, -66.20, -48.18);
            rr_renderer_bezier_curve_to(renderer, -65.20, -46.33, -65.48,
                                        -44.33, -66.81, -43.70);
            rr_renderer_bezier_curve_to(renderer, -68.14, -43.07, -70.03,
                                        -44.05, -71.02, -45.90);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -16.73, 54.78);
            rr_renderer_bezier_curve_to(renderer, -17.72, 52.94, -17.45, 50.94,
                                        -16.12, 50.31);
            rr_renderer_bezier_curve_to(renderer, -15.48, 50.00, -14.67, 50.06,
                                        -13.89, 50.48);
            rr_renderer_bezier_curve_to(renderer, -13.10, 50.89, -12.38, 51.61,
                                        -11.91, 52.50);
            rr_renderer_bezier_curve_to(renderer, -10.92, 54.34, -11.19, 56.34,
                                        -12.52, 56.97);
            rr_renderer_bezier_curve_to(renderer, -13.85, 57.60, -15.74, 56.62,
                                        -16.73, 54.78);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -70.77, -45.61);
            rr_renderer_bezier_curve_to(renderer, -60.36, -50.52, -39.89,
                                        -32.21, -25.06, -4.71);
            rr_renderer_bezier_curve_to(renderer, -10.24, 22.79, -6.66, 49.07,
                                        -17.07, 53.98);
            rr_renderer_bezier_curve_to(renderer, -31.55, 19.82, -50.01, -14.41,
                                        -70.77, -45.61);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -69.85, -47.54);
            rr_renderer_bezier_curve_to(renderer, -60.46, -51.98, -40.55,
                                        -32.78, -25.39, -4.65);
            rr_renderer_bezier_curve_to(renderer, -10.22, 23.47, -5.54, 49.87,
                                        -14.93, 54.31);
            rr_renderer_bezier_curve_to(renderer, -16.66, 39.34, -23.80, 19.30,
                                        -34.42, -0.38);
            rr_renderer_bezier_curve_to(renderer, -45.03, -20.06, -58.01,
                                        -37.34, -69.85, -47.54);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 71.19, -49.99);
            rr_renderer_bezier_curve_to(renderer, 61.70, -54.48, 41.04, -34.08,
                                        25.06, -4.44);
            rr_renderer_bezier_curve_to(renderer, 9.07, 25.20, 3.81, 52.86,
                                        13.30, 57.34);
            rr_renderer_bezier_curve_to(renderer, 12.07, 44.28, 19.13, 21.45,
                                        31.46, -1.42);
            rr_renderer_bezier_curve_to(renderer, 43.79, -24.29, 59.23, -43.16,
                                        71.19, -49.99);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 71.02, -45.90);
            rr_renderer_bezier_curve_to(renderer, 72.01, -47.74, 71.74, -49.74,
                                        70.41, -50.37);
            rr_renderer_bezier_curve_to(renderer, 69.77, -50.67, 68.97, -50.61,
                                        68.18, -50.20);
            rr_renderer_bezier_curve_to(renderer, 67.39, -49.79, 66.68, -49.06,
                                        66.20, -48.18);
            rr_renderer_bezier_curve_to(renderer, 65.21, -46.34, 65.48, -44.33,
                                        66.81, -43.70);
            rr_renderer_bezier_curve_to(renderer, 68.14, -43.07, 70.03, -44.05,
                                        71.02, -45.90);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 16.73, 54.78);
            rr_renderer_bezier_curve_to(renderer, 17.72, 52.94, 17.45, 50.94,
                                        16.12, 50.31);
            rr_renderer_bezier_curve_to(renderer, 15.48, 50.00, 14.68, 50.06,
                                        13.89, 50.48);
            rr_renderer_bezier_curve_to(renderer, 13.10, 50.89, 12.39, 51.61,
                                        11.91, 52.50);
            rr_renderer_bezier_curve_to(renderer, 10.92, 54.34, 11.19, 56.34,
                                        12.52, 56.97);
            rr_renderer_bezier_curve_to(renderer, 13.86, 57.60, 15.74, 56.62,
                                        16.73, 54.78);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 70.77, -45.61);
            rr_renderer_bezier_curve_to(renderer, 60.36, -50.52, 39.89, -32.21,
                                        25.07, -4.71);
            rr_renderer_bezier_curve_to(renderer, 10.24, 22.79, 6.66, 49.07,
                                        17.08, 53.98);
            rr_renderer_bezier_curve_to(renderer, 31.55, 19.82, 50.01, -14.41,
                                        70.77, -45.61);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff46555e);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 69.85, -47.54);
            rr_renderer_bezier_curve_to(renderer, 60.46, -51.98, 40.56, -32.78,
                                        25.39, -4.65);
            rr_renderer_bezier_curve_to(renderer, 10.22, 23.47, 5.54, 49.87,
                                        14.93, 54.31);
            rr_renderer_bezier_curve_to(renderer, 16.66, 39.34, 23.80, 19.30,
                                        34.42, -0.38);
            rr_renderer_bezier_curve_to(renderer, 45.03, -20.07, 58.02, -37.35,
                                        69.85, -47.54);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.25);
            break;
        case rr_petal_id_droplet:
            rr_renderer_scale(renderer, 0.2);
            rr_renderer_set_fill(renderer, 0xff308eb0);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -63.56, 6.62);
            rr_renderer_bezier_curve_to(renderer, -63.56, -29.24, -34.46,
                                        -58.32, 1.44, -58.32);
            rr_renderer_bezier_curve_to(renderer, 18.67, -58.32, 35.21, -51.47,
                                        47.39, -39.30);
            rr_renderer_bezier_curve_to(renderer, 59.58, -27.12, 66.43, -10.60,
                                        66.43, 6.62);
            rr_renderer_bezier_curve_to(renderer, 66.43, 42.49, 37.33, 71.56,
                                        1.44, 71.56);
            rr_renderer_bezier_curve_to(renderer, -34.46, 71.56, -63.56, 42.49,
                                        -63.56, 6.62);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff308eb0);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -21.97, -48.36);
            rr_renderer_bezier_curve_to(renderer, -21.97, -61.28, -11.49,
                                        -71.74, 1.44, -71.74);
            rr_renderer_bezier_curve_to(renderer, 7.64, -71.74, 13.59, -69.28,
                                        17.98, -64.90);
            rr_renderer_bezier_curve_to(renderer, 22.37, -60.51, 24.84, -54.56,
                                        24.84, -48.36);
            rr_renderer_bezier_curve_to(renderer, 24.84, -35.45, 14.36, -24.98,
                                        1.44, -24.98);
            rr_renderer_bezier_curve_to(renderer, -11.49, -24.98, -21.97,
                                        -35.45, -21.97, -48.36);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff308eb0);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -39.79, -43.45);
            rr_renderer_line_to(renderer, -12.95, -66.93);
            rr_renderer_line_to(renderer, -14.86, -50.15);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff308eb0);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 42.66, -43.45);
            rr_renderer_line_to(renderer, 15.82, -66.93);
            rr_renderer_line_to(renderer, 17.73, -50.15);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff43a6c9);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -31.06, 39.12);
            rr_renderer_bezier_curve_to(renderer, -49.01, 21.17, -49.01, -7.93,
                                        -31.06, -25.88);
            rr_renderer_quadratic_curve_to(renderer, -16.50, -40.43, 1.44,
                                           -51.61);
            rr_renderer_quadratic_curve_to(renderer, 19.38, -40.43, 33.93,
                                           -25.88);
            rr_renderer_bezier_curve_to(renderer, 51.88, -7.93, 51.88, 21.17,
                                        33.93, 39.12);
            rr_renderer_bezier_curve_to(renderer, 15.99, 57.07, -13.11, 57.07,
                                        -31.06, 39.12);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff97d7ed);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -48.69, 27.06);
            rr_renderer_bezier_curve_to(renderer, -57.95, 5.00, -51.21, -20.54,
                                        -32.27, -35.16);
            rr_renderer_line_to(renderer, -22.35, -22.32);
            rr_renderer_bezier_curve_to(renderer, -35.48, -12.19, -40.14, 5.50,
                                        -33.73, 20.79);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff97d7ed);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -34.85, -31.57);
            rr_renderer_bezier_curve_to(renderer, -33.18, -35.66, -28.52,
                                        -37.62, -24.43, -35.95);
            rr_renderer_bezier_curve_to(renderer, -22.47, -35.15, -20.91,
                                        -33.60, -20.09, -31.64);
            rr_renderer_bezier_curve_to(renderer, -19.27, -29.69, -19.26,
                                        -27.49, -20.06, -25.53);
            rr_renderer_bezier_curve_to(renderer, -21.73, -21.44, -26.39,
                                        -19.49, -30.48, -21.16);
            rr_renderer_bezier_curve_to(renderer, -34.56, -22.83, -36.52,
                                        -27.49, -34.85, -31.57);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff97d7ed);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -48.63, 20.85);
            rr_renderer_bezier_curve_to(renderer, -46.96, 16.77, -42.30, 14.81,
                                        -38.21, 16.48);
            rr_renderer_bezier_curve_to(renderer, -36.25, 17.28, -34.69, 18.83,
                                        -33.87, 20.78);
            rr_renderer_bezier_curve_to(renderer, -33.05, 22.74, -33.04, 24.94,
                                        -33.84, 26.90);
            rr_renderer_bezier_curve_to(renderer, -35.51, 30.98, -40.17, 32.94,
                                        -44.26, 31.27);
            rr_renderer_bezier_curve_to(renderer, -48.34, 29.60, -50.30, 24.94,
                                        -48.63, 20.85);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.2);
            break;
        case rr_petal_id_beak:
            rr_renderer_scale(renderer, 0.1);
            rr_renderer_set_fill(renderer, 0xff6e6054);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -63.37, -16.61);
            rr_renderer_bezier_curve_to(renderer, -53.28, -50.39, -43.09,
                                        -80.60, -33.69, -102.36);
            rr_renderer_bezier_curve_to(renderer, -24.29, -124.13, -14.99,
                                        -141.61, -6.98, -147.21);
            rr_renderer_bezier_curve_to(renderer, 1.04, -152.80, 6.58, -148.00,
                                        14.39, -135.93);
            rr_renderer_bezier_curve_to(renderer, 22.21, -123.86, 31.81, -95.76,
                                        39.92, -74.79);
            rr_renderer_bezier_curve_to(renderer, 48.03, -53.81, 53.97, -35.11,
                                        63.07, -10.08);
            rr_renderer_bezier_curve_to(renderer, 72.17, 14.95, 90.77, 54.72,
                                        94.53, 75.40);
            rr_renderer_bezier_curve_to(renderer, 98.29, 96.08, 94.63, 105.97,
                                        85.63, 113.98);
            rr_renderer_bezier_curve_to(renderer, 76.63, 122.00, 53.77, 122.79,
                                        40.51, 123.48);
            rr_renderer_bezier_curve_to(renderer, 27.25, 124.17, 14.89, 117.50,
                                        6.08, 118.14);
            rr_renderer_bezier_curve_to(renderer, -2.72, 118.78, -3.81, 122.96,
                                        -12.32, 127.32);
            rr_renderer_bezier_curve_to(renderer, -20.83, 131.67, -32.50,
                                        141.14, -44.97, 144.26);
            rr_renderer_bezier_curve_to(renderer, -57.43, 147.38, -78.90,
                                        153.36, -87.12, 146.04);
            rr_renderer_bezier_curve_to(renderer, -95.33, 138.72, -98.20,
                                        127.44, -94.24, 100.33);
            rr_renderer_bezier_curve_to(renderer, -90.28, 73.22, -73.46, 17.17,
                                        -63.37, -16.61);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff7d6e62);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 77.90, 96.01);
            rr_renderer_bezier_curve_to(renderer, 85.82, 79.37, 52.18, 17.16,
                                        40.01, -19.07);
            rr_renderer_bezier_curve_to(renderer, 27.83, -55.30, 11.81, -108.44,
                                        4.83, -121.36);
            rr_renderer_bezier_curve_to(renderer, -2.16, -134.29, 0.15, -130.33,
                                        -1.91, -96.63);
            rr_renderer_bezier_curve_to(renderer, -3.97, -62.94, -20.83, 48.69,
                                        -7.53, 80.80);
            rr_renderer_bezier_curve_to(renderer, 5.77, 112.91, 69.98, 112.66,
                                        77.90, 96.01);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff938479);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -76.43, 127.36);
            rr_renderer_bezier_curve_to(renderer, -84.26, 111.31, -52.73, 22.38,
                                        -40.95, -19.07);
            rr_renderer_bezier_curve_to(renderer, -29.17, -60.53, -13.02,
                                        -108.17, -5.77, -121.36);
            rr_renderer_bezier_curve_to(renderer, 1.48, -134.55, 0.55, -131.31,
                                        2.52, -98.21);
            rr_renderer_bezier_curve_to(renderer, 4.50, -65.11, 19.24, 39.65,
                                        6.08, 77.24);
            rr_renderer_bezier_curve_to(renderer, -7.07, 114.84, -68.59, 143.42,
                                        -76.43, 127.36);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.1);
            break;
        case rr_petal_id_lightning:
            rr_renderer_scale(renderer, 0.18f);
            rr_renderer_set_fill(renderer, 0xffcbdce8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -71.99, 13.19);
            rr_renderer_line_to(renderer, -41.80, 3.64);
            rr_renderer_line_to(renderer, -43.33, 20.46);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffcbdce8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 71.61, -17.58);
            rr_renderer_line_to(renderer, 55.94, -16.82);
            rr_renderer_line_to(renderer, 62.06, -1.91);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffcbdce8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -6.39, 66.20);
            rr_renderer_line_to(renderer, 16.48, 53.14);
            rr_renderer_line_to(renderer, 39.07, 47.38);
            rr_renderer_line_to(renderer, 58.99, 24.95);
            rr_renderer_line_to(renderer, 2.16, 40.33);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffcbdce8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 46.56, -66.51);
            rr_renderer_line_to(renderer, 24.39, -49.69);
            rr_renderer_line_to(renderer, 39.68, -37.08);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffcbdce8);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 5.66, -44.72);
            rr_renderer_line_to(renderer, 11.39, -56.57);
            rr_renderer_line_to(renderer, -34.47, -62.30);
            rr_renderer_line_to(renderer, -57.41, -42.81);
            rr_renderer_line_to(renderer, -51.67, -2.29);
            rr_renderer_line_to(renderer, -34.15, -30.00);
            rr_renderer_line_to(renderer, -18.80, -44.72);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff95a4ad);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -54.03, -16.24);
            rr_renderer_line_to(renderer, -20.39, -49.11);
            rr_renderer_line_to(renderer, 23.18, -59.05);
            rr_renderer_line_to(renderer, 66.76, -32.67);
            rr_renderer_line_to(renderer, 50.70, 19.69);
            rr_renderer_line_to(renderer, -4.34, 60.59);
            rr_renderer_line_to(renderer, -49.82, 51.80);
            rr_renderer_line_to(renderer, -50.21, 16.63);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffabbbc5);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -36.83, -12.03);
            rr_renderer_line_to(renderer, -11.73, -35.29);
            rr_renderer_line_to(renderer, 19.36, -42.38);
            rr_renderer_line_to(renderer, 45.35, -25.79);
            rr_renderer_line_to(renderer, 35.80, 11.67);
            rr_renderer_line_to(renderer, -8.54, 43.39);
            rr_renderer_line_to(renderer, -33.39, 39.19);
            rr_renderer_line_to(renderer, -33.01, 13.96);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffe5f5ff);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -14.98, 25.80);
            rr_renderer_line_to(renderer, -6.57, -12.43);
            rr_renderer_line_to(renderer, 28.59, -34.21);
            rr_renderer_line_to(renderer, 46.56, -66.32);
            rr_renderer_line_to(renderer, 45.41, -22.37);
            rr_renderer_line_to(renderer, 7.19, 0.19);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffe5f5ff);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 41.97, 22.17);
            rr_renderer_line_to(renderer, 11.78, 20.64);
            rr_renderer_line_to(renderer, -12.37, 45.30);
            rr_renderer_line_to(renderer, -35.30, 54.86);
            rr_renderer_line_to(renderer, -20.01, 60.21);
            rr_renderer_line_to(renderer, -6.19, 66.51);
            rr_renderer_line_to(renderer, 20.19, 33.64);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffe5f5ff);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -53.97, -15.67);
            rr_renderer_line_to(renderer, -36.00, -15.29);
            rr_renderer_line_to(renderer, -25.68, 5.35);
            rr_renderer_line_to(renderer, -21.10, -22.55);
            rr_renderer_line_to(renderer, -57.41, -43.19);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffe5f5ff);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 72.00, -17.58);
            rr_renderer_line_to(renderer, 52.59, -3.14);
            rr_renderer_line_to(renderer, 30.92, 5.26);
            rr_renderer_line_to(renderer, 54.14, 9.37);
            rr_renderer_line_to(renderer, 65.99, -0.57);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffe5f5ff);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -71.61, 13.19);
            rr_renderer_line_to(renderer, -49.89, 30.01);
            rr_renderer_line_to(renderer, -23.83, 18.28);
            rr_renderer_line_to(renderer, -48.16, 16.98);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.18f);
            break;
        case rr_petal_id_third_eye:
            rr_renderer_scale(renderer, 0.6f);
            rr_renderer_draw_third_eye(renderer, 0, 0);
            break;
        case rr_petal_id_nest:
            for (uint8_t i = 0; i < 6; ++i)
            {
                rr_renderer_draw_nest_stick(renderer);
                rr_renderer_rotate(renderer, 2 * M_PI / 6);
            }
            break;
        case rr_petal_id_fireball:
            rr_renderer_scale(renderer, 0.25);
            rr_renderer_rotate(renderer, -0.75 * M_PI);
            rr_renderer_translate(renderer, -256, -224);
            rr_renderer_begin_path(renderer);
            rr_renderer_set_fill(renderer, 0xffbc0303);
            rr_renderer_set_stroke(renderer, 0xff941b1b);
            rr_renderer_set_line_width(renderer, 7.5);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_move_to(renderer, 301.619, 212.623);
            rr_renderer_line_to(renderer, 286.054, 218.849);
            rr_renderer_line_to(renderer, 310.175, 182.669);
            rr_renderer_bezier_curve_to(renderer, 315.935, 174.028, 305.641, 163.734, 297, 169.494);
            rr_renderer_line_to(renderer, 260.82, 193.615);
            rr_renderer_line_to(renderer, 267.046, 178.05);
            rr_renderer_bezier_curve_to(renderer, 269.307, 172.398, 263.255, 167.018, 257.907, 169.925);
            rr_renderer_line_to(renderer, 233.236, 183.333);
            rr_renderer_bezier_curve_to(renderer, 215.603, 192.916, 203.54, 210.271, 200.702, 230.138);
            rr_renderer_bezier_curve_to(renderer, 196.632, 258.622, 221.047, 283.037, 249.532, 278.968);
            rr_renderer_bezier_curve_to(renderer, 269.398, 276.13, 286.754, 264.066, 296.336, 246.433);
            rr_renderer_line_to(renderer, 309.744, 221.762);
            rr_renderer_bezier_curve_to(renderer, 312.651, 216.414, 307.271, 210.363, 301.619, 212.623);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_set_fill(renderer, 0xffce5d0b);
            rr_renderer_move_to(renderer, 262.46, 232.915);
            rr_renderer_line_to(renderer, 279.725, 207.017);
            rr_renderer_bezier_curve_to(renderer, 282.817, 202.378, 277.291, 196.852, 272.653, 199.944);
            rr_renderer_line_to(renderer, 246.755, 217.21);
            rr_renderer_bezier_curve_to(renderer, 246, 217.713, 245.059, 216.909, 245.438, 216.085);
            rr_renderer_line_to(renderer, 250.494, 205.081);
            rr_renderer_bezier_curve_to(renderer, 252.157, 201.461, 248.202, 197.835, 244.74, 199.806);
            rr_renderer_line_to(renderer, 228.801, 208.879);
            rr_renderer_bezier_curve_to(renderer, 217.376, 215.382, 209.602, 226.804, 207.743, 239.818);
            rr_renderer_bezier_curve_to(renderer, 205.067, 258.548, 221.121, 274.602, 239.851, 271.926);
            rr_renderer_bezier_curve_to(renderer, 252.865, 270.067, 264.287, 262.293, 270.79, 250.869);
            rr_renderer_line_to(renderer, 279.863, 234.93);
            rr_renderer_bezier_curve_to(renderer, 281.834, 231.468, 278.208, 227.513, 274.588, 229.176);
            rr_renderer_line_to(renderer, 263.584, 234.232);
            rr_renderer_bezier_curve_to(renderer, 262.76, 234.611, 261.957, 233.67, 262.46, 232.915);
            rr_renderer_fill(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_set_fill(renderer, 0xffd4cc08);
            rr_renderer_move_to(renderer, 248.755, 240.972);
            rr_renderer_line_to(renderer, 263.046, 219.536);
            rr_renderer_bezier_curve_to(renderer, 264.319, 217.626, 262.043, 215.351, 260.133, 216.624);
            rr_renderer_line_to(renderer, 238.697, 230.915);
            rr_renderer_bezier_curve_to(renderer, 237.984, 231.39, 237.073, 230.694, 237.344, 229.881);
            rr_renderer_line_to(renderer, 238.696, 225.825);
            rr_renderer_bezier_curve_to(renderer, 239.787, 222.553, 236.219, 219.691, 233.262, 221.465);
            rr_renderer_line_to(renderer, 228.369, 224.401);
            rr_renderer_bezier_curve_to(renderer, 219.772, 229.559, 213.958, 238.316, 212.54, 248.24);
            rr_renderer_bezier_curve_to(renderer, 210.966, 259.259, 220.41, 268.704, 231.429, 267.13);
            rr_renderer_bezier_curve_to(renderer, 241.354, 265.712, 250.111, 259.897, 255.269, 251.301);
            rr_renderer_line_to(renderer, 258.205, 246.408);
            rr_renderer_bezier_curve_to(renderer, 259.979, 243.451, 257.116, 239.883, 253.845, 240.973);
            rr_renderer_line_to(renderer, 249.788, 242.325);
            rr_renderer_bezier_curve_to(renderer, 248.975, 242.596, 248.279, 241.685, 248.755, 240.972);
            rr_renderer_fill(renderer);
            break;
        case rr_petal_id_meat:
            rr_renderer_scale(renderer, 0.12);
            rr_renderer_rotate(renderer, M_PI / 2);
            rr_renderer_translate(renderer, -219.82, -279.05);
            rr_renderer_set_fill(renderer, 0xfff06a55);
            rr_renderer_set_stroke(renderer, 0xffede3c3);
            rr_renderer_set_line_width(renderer, 10);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 319.38, 312.19);
            rr_renderer_bezier_curve_to(renderer, 319.38, 312.19, 335.51, 179.19, 307.07, 154.59);
            rr_renderer_bezier_curve_to(renderer, 278.41, 129.80, 177.70, 143.87, 147.00, 165.26);
            rr_renderer_bezier_curve_to(renderer, 125.81, 180.02, 117.07, 212.26, 115.81, 235.03);
            rr_renderer_bezier_curve_to(renderer, 114.65, 255.96, 123.39, 281.38, 135.51, 296.59);
            rr_renderer_bezier_curve_to(renderer, 146.82, 310.79, 170.30, 310.11, 183.94, 325.32);
            rr_renderer_bezier_curve_to(renderer, 202.03, 345.50, 204.42, 408.39, 224.98, 415.61);
            rr_renderer_bezier_curve_to(renderer, 243.66, 422.18, 282.34, 397.06, 298.04, 378.68);
            rr_renderer_bezier_curve_to(renderer, 312.53, 361.69, 319.38, 312.19, 319.38, 312.19);
            rr_renderer_bezier_curve_to(renderer, 319.38, 312.19, 319.38, 312.19, 319.38, 312.19);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_set_fill(renderer, 0xfff2efe2);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 224.57, 213.82, 28.32, 26.68);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_set_line_width(renderer, 11);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 225.80, 244.15);
            rr_renderer_bezier_curve_to(renderer, 225.80, 244.15, 217.83, 276.24, 209.39, 288.47);
            rr_renderer_bezier_curve_to(renderer, 201.38, 300.06, 177.37, 316.38, 177.37, 316.38);
            rr_renderer_stroke(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 215.54, 277.03);
            rr_renderer_bezier_curve_to(renderer, 215.54, 277.03, 234.86, 302.23, 249.19, 309.86);
            rr_renderer_bezier_curve_to(renderer, 265.99, 318.79, 312.40, 322.99, 312.40, 322.99);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_bubble:
            rr_renderer_scale(renderer, 12.0f / 928.0f);
            rr_renderer_translate(renderer, -1028, -1028);
            rr_renderer_set_fill(renderer, 0x80bce3ea);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 1028, 1028, 828);
            rr_renderer_fill(renderer);
            rr_renderer_set_stroke(renderer, 0x99bfe4e2);
            rr_renderer_set_line_width(renderer, 200);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 1028, 1028, 928);
            rr_renderer_stroke(renderer);
            rr_renderer_translate(renderer, 603.593, 728.503);
            rr_renderer_rotate(renderer, 0.726);
            rr_renderer_set_fill(renderer, 0xcce7edf0);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 0, 0, 187, 314);
            rr_renderer_fill(renderer);
            break;
        case rr_petal_id_meteor:
            rr_renderer_scale(renderer, 0.2f);
            rr_meteor_draw(renderer);
            break;
        case rr_petal_id_mandible:
            rr_renderer_scale(renderer, 0.09);
            rr_renderer_set_fill(renderer, 0xff171612);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 90.08, 51.32);
            rr_renderer_bezier_curve_to(renderer, 89.87, 37.93, 86.16, 23.54,
                                        70.49, 4.15);
            rr_renderer_bezier_curve_to(renderer, 54.82, -15.23, 21.03, -50.36,
                                        -3.94, -65.00);
            rr_renderer_bezier_curve_to(renderer, -28.90, -79.63, -68.44,
                                        -91.72, -79.28, -83.66);
            rr_renderer_bezier_curve_to(renderer, -90.13, -75.60, -71.61,
                                        -37.86, -69.01, -16.64);
            rr_renderer_bezier_curve_to(renderer, -66.40, 4.57, -73.20, 31.43,
                                        -63.67, 43.64);
            rr_renderer_bezier_curve_to(renderer, -54.14, 55.85, -27.35, 48.78,
                                        -11.85, 56.62);
            rr_renderer_bezier_curve_to(renderer, 3.64, 64.47, 15.37, 86.06,
                                        29.30, 90.71);
            rr_renderer_bezier_curve_to(renderer, 43.23, 95.36, 61.60, 91.07,
                                        71.73, 84.50);
            rr_renderer_bezier_curve_to(renderer, 81.86, 77.94, 90.29, 64.71,
                                        90.08, 51.32);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff2b2820);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 67.91, 34.98);
            rr_renderer_bezier_curve_to(renderer, 64.36, 25.07, 55.54, 17.40,
                                        42.78, 4.24);
            rr_renderer_bezier_curve_to(renderer, 30.03, -8.92, 8.50, -32.65,
                                        -8.65, -43.98);
            rr_renderer_bezier_curve_to(renderer, -25.79, -55.30, -52.98,
                                        -68.08, -60.09, -63.71);
            rr_renderer_bezier_curve_to(renderer, -67.21, -59.34, -53.11,
                                        -33.24, -51.34, -17.75);
            rr_renderer_bezier_curve_to(renderer, -49.56, -2.25, -57.25, 20.24,
                                        -49.45, 29.27);
            rr_renderer_bezier_curve_to(renderer, -41.65, 38.30, -18.23, 29.59,
                                        -4.53, 36.45);
            rr_renderer_bezier_curve_to(renderer, 9.16, 43.31, 21.30, 65.88,
                                        32.73, 70.42);
            rr_renderer_bezier_curve_to(renderer, 44.17, 74.96, 58.21, 69.61,
                                        64.07, 63.70);
            rr_renderer_bezier_curve_to(renderer, 69.94, 57.79, 71.46, 44.89,
                                        67.91, 34.98);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.09);
            break;
        case rr_petal_id_wax:
            rr_renderer_scale(renderer, 0.16);
            rr_renderer_set_fill(renderer, 0xffe1d5c3);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -44.77, 0.00);
            rr_renderer_bezier_curve_to(renderer, -44.77, -24.72, -24.73,
                                        -44.77, -0.00, -44.77);
            rr_renderer_bezier_curve_to(renderer, 11.87, -44.77, 23.26, -40.05,
                                        31.65, -31.66);
            rr_renderer_bezier_curve_to(renderer, 40.05, -23.26, 44.77, -11.87,
                                        44.77, 0.00);
            rr_renderer_bezier_curve_to(renderer, 44.77, 24.72, 24.72, 44.77,
                                        -0.00, 44.77);
            rr_renderer_bezier_curve_to(renderer, -24.73, 44.77, -44.77, 24.72,
                                        -44.77, 0.00);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -26.72, -59.91);
            rr_renderer_line_to(renderer, 26.73, -59.91);
            rr_renderer_line_to(renderer, 26.73, -32.29);
            rr_renderer_line_to(renderer, -26.72, -32.29);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 26.72, 59.92);
            rr_renderer_line_to(renderer, -26.72, 59.92);
            rr_renderer_line_to(renderer, -26.72, 32.35);
            rr_renderer_line_to(renderer, 26.72, 32.35);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 19.82, -57.88);
            rr_renderer_bezier_curve_to(renderer, 26.43, -61.69, 34.88, -59.43,
                                        38.69, -52.82);
            rr_renderer_bezier_curve_to(renderer, 40.52, -49.65, 41.02, -45.88,
                                        40.07, -42.34);
            rr_renderer_bezier_curve_to(renderer, 39.12, -38.81, 36.80, -35.79,
                                        33.63, -33.96);
            rr_renderer_bezier_curve_to(renderer, 27.03, -30.15, 18.58, -32.41,
                                        14.77, -39.02);
            rr_renderer_bezier_curve_to(renderer, 10.95, -45.62, 13.22, -54.07,
                                        19.82, -57.88);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 38.53, -53.09);
            rr_renderer_line_to(renderer, 65.25, -6.80);
            rr_renderer_line_to(renderer, 41.28, 7.03);
            rr_renderer_line_to(renderer, 14.56, -39.26);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -19.83, 57.89);
            rr_renderer_bezier_curve_to(renderer, -26.43, 61.70, -34.88, 59.43,
                                        -38.69, 52.83);
            rr_renderer_bezier_curve_to(renderer, -40.52, 49.66, -41.02, 45.89,
                                        -40.07, 42.35);
            rr_renderer_bezier_curve_to(renderer, -39.12, 38.81, -36.81, 35.80,
                                        -33.63, 33.96);
            rr_renderer_bezier_curve_to(renderer, -27.03, 30.15, -18.58, 32.42,
                                        -14.77, 39.02);
            rr_renderer_bezier_curve_to(renderer, -10.96, 45.63, -13.22, 54.07,
                                        -19.83, 57.89);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -46.23, 12.14);
            rr_renderer_bezier_curve_to(renderer, -52.84, 15.95, -61.28, 13.69,
                                        -65.10, 7.08);
            rr_renderer_bezier_curve_to(renderer, -66.93, 3.91, -67.42, 0.14,
                                        -66.48, -3.40);
            rr_renderer_bezier_curve_to(renderer, -65.53, -6.94, -63.21, -9.95,
                                        -60.04, -11.78);
            rr_renderer_bezier_curve_to(renderer, -53.43, -15.60, -44.99,
                                        -13.33, -41.18, -6.73);
            rr_renderer_bezier_curve_to(renderer, -37.36, -0.12, -39.63, 8.32,
                                        -46.23, 12.14);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -38.54, 53.10);
            rr_renderer_line_to(renderer, -65.25, 6.81);
            rr_renderer_line_to(renderer, -41.35, -6.99);
            rr_renderer_line_to(renderer, -14.63, 39.30);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -33.63, -33.97);
            rr_renderer_bezier_curve_to(renderer, -40.24, -37.78, -42.50,
                                        -46.22, -38.69, -52.83);
            rr_renderer_bezier_curve_to(renderer, -36.86, -56.00, -33.84,
                                        -58.32, -30.30, -59.27);
            rr_renderer_bezier_curve_to(renderer, -26.77, -60.21, -23.00,
                                        -59.72, -19.83, -57.89);
            rr_renderer_bezier_curve_to(renderer, -13.22, -54.07, -10.96,
                                        -45.63, -14.77, -39.02);
            rr_renderer_bezier_curve_to(renderer, -18.58, -32.42, -27.03,
                                        -30.15, -33.63, -33.97);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -65.25, -6.81);
            rr_renderer_line_to(renderer, -38.53, -53.10);
            rr_renderer_line_to(renderer, -14.65, -39.32);
            rr_renderer_line_to(renderer, -41.37, 6.97);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 60.04, -11.79);
            rr_renderer_bezier_curve_to(renderer, 66.64, -7.98, 68.91, 0.47,
                                        65.10, 7.07);
            rr_renderer_bezier_curve_to(renderer, 63.27, 10.25, 60.25, 12.56,
                                        56.71, 13.51);
            rr_renderer_bezier_curve_to(renderer, 53.17, 14.46, 49.40, 13.96,
                                        46.23, 12.13);
            rr_renderer_bezier_curve_to(renderer, 39.63, 8.32, 37.36, -0.13,
                                        41.17, -6.73);
            rr_renderer_bezier_curve_to(renderer, 44.99, -13.34, 53.43, -15.60,
                                        60.04, -11.79);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 33.63, 33.96);
            rr_renderer_bezier_curve_to(renderer, 40.24, 37.77, 42.50, 46.22,
                                        38.69, 52.82);
            rr_renderer_bezier_curve_to(renderer, 36.86, 55.99, 33.84, 58.31,
                                        30.31, 59.26);
            rr_renderer_bezier_curve_to(renderer, 26.77, 60.21, 23.00, 59.71,
                                        19.83, 57.88);
            rr_renderer_bezier_curve_to(renderer, 13.22, 54.07, 10.96, 45.62,
                                        14.77, 39.02);
            rr_renderer_bezier_curve_to(renderer, 18.58, 32.41, 27.03, 30.15,
                                        33.63, 33.96);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 65.25, 6.80);
            rr_renderer_line_to(renderer, 38.53, 53.09);
            rr_renderer_line_to(renderer, 14.76, 39.37);
            rr_renderer_line_to(renderer, 41.48, -6.92);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -30.85, 11.25);
            rr_renderer_bezier_curve_to(renderer, -37.06, 11.25, -42.09, 6.21,
                                        -42.09, -0.00);
            rr_renderer_bezier_curve_to(renderer, -42.09, -6.21, -37.06, -11.25,
                                        -30.85, -11.25);
            rr_renderer_bezier_curve_to(renderer, -35.73, -4.55, -35.73, 4.55,
                                        -30.85, 11.25);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 30.85, -11.25);
            rr_renderer_bezier_curve_to(renderer, 37.06, -11.25, 42.09, -6.21,
                                        42.09, -0.00);
            rr_renderer_bezier_curve_to(renderer, 42.09, 6.21, 37.06, 11.25,
                                        30.85, 11.25);
            rr_renderer_bezier_curve_to(renderer, 35.73, 4.55, 35.73, -4.55,
                                        30.85, -11.25);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -5.67, 32.34);
            rr_renderer_bezier_curve_to(renderer, -8.78, 37.72, -15.66, 39.56,
                                        -21.04, 36.45);
            rr_renderer_bezier_curve_to(renderer, -26.42, 33.35, -28.27, 26.47,
                                        -25.17, 21.09);
            rr_renderer_bezier_curve_to(renderer, -21.80, 28.67, -13.92, 33.21,
                                        -5.67, 32.34);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 5.67, -32.34);
            rr_renderer_bezier_curve_to(renderer, 8.77, -37.72, 15.65, -39.56,
                                        21.04, -36.45);
            rr_renderer_bezier_curve_to(renderer, 26.42, -33.35, 28.27, -26.47,
                                        25.17, -21.09);
            rr_renderer_bezier_curve_to(renderer, 21.80, -28.67, 13.92, -33.21,
                                        5.67, -32.34);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -25.15, -21.10);
            rr_renderer_bezier_curve_to(renderer, -28.26, -26.49, -26.41,
                                        -33.37, -21.02, -36.47);
            rr_renderer_bezier_curve_to(renderer, -15.64, -39.57, -8.76, -37.72,
                                        -5.66, -32.34);
            rr_renderer_bezier_curve_to(renderer, -13.90, -33.22, -21.78,
                                        -28.68, -25.15, -21.10);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xffc9bdac);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 25.15, 21.10);
            rr_renderer_bezier_curve_to(renderer, 28.25, 26.49, 26.40, 33.37,
                                        21.02, 36.47);
            rr_renderer_bezier_curve_to(renderer, 15.64, 39.57, 8.76, 37.72,
                                        5.65, 32.34);
            rr_renderer_bezier_curve_to(renderer, 13.90, 33.22, 21.78, 28.68,
                                        25.15, 21.10);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.16);
            break;
        case rr_petal_id_sand:
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_set_fill(renderer, 0xffe0c85c);
            rr_renderer_set_stroke(renderer, 0xffb5a24b);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 7, 0);
            rr_renderer_line_to(renderer, 3.499999761581421, 6.062178134918213);
            rr_renderer_line_to(renderer, -3.500000476837158,
                                6.062177658081055);
            rr_renderer_line_to(renderer, -7, -6.119594218034763e-7);
            rr_renderer_line_to(renderer, -3.4999992847442627,
                                -6.062178134918213);
            rr_renderer_line_to(renderer, 3.4999992847442627,
                                -6.062178134918213);
            rr_renderer_line_to(renderer, 7, 0);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        case rr_petal_id_mint:
            rr_renderer_scale(renderer, 0.2f);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -54.13, 0.77);
            rr_renderer_bezier_curve_to(renderer, -64.26, -16.45, -58.52,
                                        -38.62, -41.30, -48.75);
            rr_renderer_bezier_curve_to(renderer, -33.04, -53.61, -23.17,
                                        -54.99, -13.89, -52.59);
            rr_renderer_bezier_curve_to(renderer, -4.60, -50.18, 3.35, -44.18,
                                        8.21, -35.91);
            rr_renderer_bezier_curve_to(renderer, 18.34, -18.70, 12.60, 3.47,
                                        -4.62, 13.60);
            rr_renderer_bezier_curve_to(renderer, -21.84, 23.73, -44.00, 17.98,
                                        -54.13, 0.77);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -53.89, -44.95);
            rr_renderer_bezier_curve_to(renderer, -57.47, -51.03, -55.44,
                                        -58.86, -49.36, -62.44);
            rr_renderer_bezier_curve_to(renderer, -46.44, -64.16, -42.96,
                                        -64.65, -39.68, -63.80);
            rr_renderer_bezier_curve_to(renderer, -36.40, -62.95, -33.59,
                                        -60.83, -31.87, -57.91);
            rr_renderer_bezier_curve_to(renderer, -28.30, -51.83, -30.32,
                                        -44.00, -36.41, -40.42);
            rr_renderer_bezier_curve_to(renderer, -42.49, -36.84, -50.32,
                                        -38.87, -53.89, -44.95);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -59.61, -33.85);
            rr_renderer_bezier_curve_to(renderer, -58.42, -48.45, -54.66,
                                        -60.06, -51.21, -59.78);
            rr_renderer_bezier_curve_to(renderer, -49.55, -59.64, -48.19,
                                        -56.73, -47.42, -51.67);
            rr_renderer_bezier_curve_to(renderer, -46.65, -46.62, -46.54,
                                        -39.84, -47.11, -32.83);
            rr_renderer_bezier_curve_to(renderer, -48.30, -18.23, -52.07, -6.62,
                                        -55.52, -6.90);
            rr_renderer_bezier_curve_to(renderer, -57.17, -7.04, -58.54, -9.95,
                                        -59.30, -15.01);
            rr_renderer_bezier_curve_to(renderer, -60.07, -20.06, -60.18,
                                        -26.84, -59.61, -33.85);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -19.60, -57.40);
            rr_renderer_bezier_curve_to(renderer, -32.94, -63.45, -44.91,
                                        -65.80, -46.34, -62.64);
            rr_renderer_bezier_curve_to(renderer, -47.03, -61.13, -45.14,
                                        -58.52, -41.10, -55.39);
            rr_renderer_bezier_curve_to(renderer, -37.05, -52.27, -31.18,
                                        -48.88, -24.77, -45.97);
            rr_renderer_bezier_curve_to(renderer, -11.43, -39.92, 0.55, -37.57,
                                        1.98, -40.73);
            rr_renderer_bezier_curve_to(renderer, 2.66, -42.24, 0.78, -44.85,
                                        -3.27, -47.98);
            rr_renderer_bezier_curve_to(renderer, -7.32, -51.10, -13.19, -54.49,
                                        -19.60, -57.40);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff56d02a);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -43.18, -5.68);
            rr_renderer_bezier_curve_to(renderer, -49.72, -16.79, -46.01,
                                        -31.10, -34.90, -37.64);
            rr_renderer_bezier_curve_to(renderer, -29.56, -40.78, -23.19,
                                        -41.67, -17.20, -40.12);
            rr_renderer_bezier_curve_to(renderer, -11.20, -38.57, -6.07, -34.70,
                                        -2.93, -29.36);
            rr_renderer_bezier_curve_to(renderer, 3.61, -18.24, -0.10, -3.93,
                                        -11.22, 2.61);
            rr_renderer_bezier_curve_to(renderer, -22.33, 9.15, -36.64, 5.44,
                                        -43.18, -5.68);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff56d02a);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -43.80, -6.99);
            rr_renderer_line_to(renderer, -44.42, -8.37);
            rr_renderer_line_to(renderer, -45.31, -10.28);
            rr_renderer_line_to(renderer, -46.14, -12.34);
            rr_renderer_line_to(renderer, -46.78, -14.27);
            rr_renderer_line_to(renderer, -47.41, -16.39);
            rr_renderer_line_to(renderer, -47.89, -18.47);
            rr_renderer_line_to(renderer, -48.28, -20.73);
            rr_renderer_line_to(renderer, -48.53, -22.95);
            rr_renderer_line_to(renderer, -48.65, -25.60);
            rr_renderer_line_to(renderer, -48.51, -28.54);
            rr_renderer_line_to(renderer, -48.26, -31.95);
            rr_renderer_line_to(renderer, -47.83, -35.54);
            rr_renderer_line_to(renderer, -47.30, -38.68);
            rr_renderer_line_to(renderer, -46.50, -42.06);
            rr_renderer_line_to(renderer, -45.15, -46.86);
            rr_renderer_line_to(renderer, -43.31, -51.68);
            rr_renderer_line_to(renderer, -20.50, -20.63);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff56d02a);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -3.98, -30.42);
            rr_renderer_line_to(renderer, -4.88, -31.63);
            rr_renderer_line_to(renderer, -6.12, -33.33);
            rr_renderer_line_to(renderer, -7.52, -35.06);
            rr_renderer_line_to(renderer, -8.90, -36.55);
            rr_renderer_line_to(renderer, -10.45, -38.14);
            rr_renderer_line_to(renderer, -12.04, -39.57);
            rr_renderer_line_to(renderer, -13.82, -41.01);
            rr_renderer_line_to(renderer, -15.64, -42.31);
            rr_renderer_line_to(renderer, -17.89, -43.69);
            rr_renderer_line_to(renderer, -20.53, -45.00);
            rr_renderer_line_to(renderer, -23.63, -46.44);
            rr_renderer_line_to(renderer, -26.98, -47.81);
            rr_renderer_line_to(renderer, -29.98, -48.87);
            rr_renderer_line_to(renderer, -33.33, -49.81);
            rr_renderer_line_to(renderer, -38.18, -50.96);
            rr_renderer_line_to(renderer, -43.28, -51.70);
            rr_renderer_line_to(renderer, -27.22, -16.67);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -32.92, -21.67);
            rr_renderer_bezier_curve_to(renderer, -34.71, -24.72, -33.69,
                                        -28.63, -30.65, -30.42);
            rr_renderer_bezier_curve_to(renderer, -29.19, -31.28, -27.45,
                                        -31.52, -25.81, -31.10);
            rr_renderer_bezier_curve_to(renderer, -24.17, -30.67, -22.77,
                                        -29.61, -21.91, -28.15);
            rr_renderer_line_to(renderer, -4.72, 1.06);
            rr_renderer_bezier_curve_to(renderer, -2.93, 4.10, -3.95, 8.01,
                                        -6.99, 9.80);
            rr_renderer_bezier_curve_to(renderer, -10.03, 11.59, -13.94, 10.58,
                                        -15.73, 7.54);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 37.60, -4.61);
            rr_renderer_bezier_curve_to(renderer, 54.34, 6.29, 59.09, 28.69,
                                        48.19, 45.43);
            rr_renderer_bezier_curve_to(renderer, 42.96, 53.47, 34.75, 59.11,
                                        25.36, 61.09);
            rr_renderer_bezier_curve_to(renderer, 15.98, 63.08, 6.19, 61.25,
                                        -1.85, 56.02);
            rr_renderer_bezier_curve_to(renderer, -18.59, 45.13, -23.33, 22.72,
                                        -12.44, 5.98);
            rr_renderer_bezier_curve_to(renderer, -1.54, -10.76, 20.86, -15.50,
                                        37.60, -4.61);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 57.77, 36.43);
            rr_renderer_bezier_curve_to(renderer, 63.68, 40.27, 65.36, 48.19,
                                        61.51, 54.10);
            rr_renderer_bezier_curve_to(renderer, 59.66, 56.94, 56.76, 58.93,
                                        53.45, 59.63);
            rr_renderer_bezier_curve_to(renderer, 50.13, 60.33, 46.67, 59.69,
                                        43.84, 57.84);
            rr_renderer_bezier_curve_to(renderer, 37.92, 53.99, 36.25, 46.08,
                                        40.10, 40.17);
            rr_renderer_bezier_curve_to(renderer, 43.94, 34.25, 51.86, 32.58,
                                        57.77, 36.43);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 57.94, 23.94);
            rr_renderer_bezier_curve_to(renderer, 63.38, 37.54, 65.19, 49.61,
                                        61.97, 50.90);
            rr_renderer_bezier_curve_to(renderer, 60.43, 51.51, 57.91, 49.51,
                                        54.97, 45.33);
            rr_renderer_bezier_curve_to(renderer, 52.03, 41.15, 48.91, 35.13,
                                        46.29, 28.60);
            rr_renderer_bezier_curve_to(renderer, 40.85, 14.99, 39.04, 2.93,
                                        42.26, 1.64);
            rr_renderer_bezier_curve_to(renderer, 43.80, 1.02, 46.32, 3.03,
                                        49.26, 7.21);
            rr_renderer_bezier_curve_to(renderer, 52.20, 11.39, 55.32, 17.41,
                                        57.94, 23.94);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 32.62, 62.85);
            rr_renderer_bezier_curve_to(renderer, 47.26, 62.32, 59.02, 59.09,
                                        58.90, 55.63);
            rr_renderer_bezier_curve_to(renderer, 58.84, 53.96, 55.98, 52.47,
                                        50.97, 51.48);
            rr_renderer_bezier_curve_to(renderer, 45.95, 50.48, 39.19, 50.07,
                                        32.16, 50.32);
            rr_renderer_bezier_curve_to(renderer, 17.52, 50.85, 5.75, 54.09,
                                        5.88, 57.55);
            rr_renderer_bezier_curve_to(renderer, 5.94, 59.21, 8.79, 60.70,
                                        13.80, 61.70);
            rr_renderer_bezier_curve_to(renderer, 18.82, 62.69, 25.59, 63.11,
                                        32.62, 62.85);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff56d02a);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 30.67, 6.04);
            rr_renderer_bezier_curve_to(renderer, 41.48, 13.08, 44.54, 27.54,
                                        37.51, 38.35);
            rr_renderer_bezier_curve_to(renderer, 34.13, 43.54, 28.83, 47.18,
                                        22.77, 48.46);
            rr_renderer_bezier_curve_to(renderer, 16.71, 49.74, 10.39, 48.56,
                                        5.20, 45.19);
            rr_renderer_bezier_curve_to(renderer, -5.61, 38.15, -8.67, 23.69,
                                        -1.63, 12.88);
            rr_renderer_bezier_curve_to(renderer, 5.40, 2.07, 19.86, -0.99,
                                        30.67, 6.04);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff56d02a);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 31.81, 6.94);
            rr_renderer_line_to(renderer, 32.98, 7.90);
            rr_renderer_line_to(renderer, 34.62, 9.21);
            rr_renderer_line_to(renderer, 36.29, 10.69);
            rr_renderer_line_to(renderer, 37.72, 12.13);
            rr_renderer_line_to(renderer, 39.23, 13.75);
            rr_renderer_line_to(renderer, 40.59, 15.40);
            rr_renderer_line_to(renderer, 41.95, 17.25);
            rr_renderer_line_to(renderer, 43.16, 19.13);
            rr_renderer_line_to(renderer, 44.45, 21.44);
            rr_renderer_line_to(renderer, 45.64, 24.14);
            rr_renderer_line_to(renderer, 46.93, 27.29);
            rr_renderer_line_to(renderer, 48.15, 30.70);
            rr_renderer_line_to(renderer, 49.07, 33.75);
            rr_renderer_line_to(renderer, 49.86, 37.13);
            rr_renderer_line_to(renderer, 50.80, 42.03);
            rr_renderer_line_to(renderer, 51.30, 47.16);
            rr_renderer_line_to(renderer, 17.04, 29.54);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff56d02a);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 6.61, 45.67);
            rr_renderer_line_to(renderer, 7.96, 46.35);
            rr_renderer_line_to(renderer, 9.83, 47.32);
            rr_renderer_line_to(renderer, 11.85, 48.24);
            rr_renderer_line_to(renderer, 13.75, 48.97);
            rr_renderer_line_to(renderer, 15.84, 49.69);
            rr_renderer_line_to(renderer, 17.90, 50.27);
            rr_renderer_line_to(renderer, 20.14, 50.76);
            rr_renderer_line_to(renderer, 22.35, 51.11);
            rr_renderer_line_to(renderer, 24.98, 51.35);
            rr_renderer_line_to(renderer, 27.93, 51.34);
            rr_renderer_line_to(renderer, 31.34, 51.25);
            rr_renderer_line_to(renderer, 34.96, 50.98);
            rr_renderer_line_to(renderer, 38.11, 50.59);
            rr_renderer_line_to(renderer, 41.53, 49.94);
            rr_renderer_line_to(renderer, 46.38, 48.81);
            rr_renderer_line_to(renderer, 51.28, 47.19);
            rr_renderer_line_to(renderer, 21.29, 23.00);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff3eb114);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 28.62, 24.94);
            rr_renderer_bezier_curve_to(renderer, 31.58, 26.86, 32.41, 30.82,
                                        30.49, 33.78);
            rr_renderer_bezier_curve_to(renderer, 29.56, 35.20, 28.11, 36.19,
                                        26.46, 36.54);
            rr_renderer_bezier_curve_to(renderer, 24.80, 36.89, 23.07, 36.57,
                                        21.65, 35.65);
            rr_renderer_line_to(renderer, -6.76, 17.16);
            rr_renderer_bezier_curve_to(renderer, -9.71, 15.24, -10.55, 11.28,
                                        -8.63, 8.32);
            rr_renderer_bezier_curve_to(renderer, -6.70, 5.37, -2.75, 4.53,
                                        0.21, 6.45);
            rr_renderer_fill(renderer);
            rr_renderer_scale(renderer, 1 / 0.2f);
            break;
        case rr_petal_id_sawblade:
        {
            const int teeth = 20;
            const float outer_r = 18.0f;
            const float inner_r = 20.5f;
            const float slant = -0.90f;
            const float hole_r = 5.5f;
            const int hole_segments = 8;

            rr_renderer_set_fill(renderer, 0xff888888);
            rr_renderer_set_stroke(renderer, 0xff6f6f6f);
            rr_renderer_set_line_width(renderer, 1.0f);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_begin_path(renderer);

            for (int i = 0; i < teeth * 2; ++i)
            {
                float angle = (float)i * M_PI / teeth;
                float r = (i % 2 == 0) ? outer_r : inner_r;
                if (i % 2 != 0)
                    angle += slant * (M_PI / teeth);
                float x = r * cosf(angle);
                float y = r * sinf(angle);
                if (i == 0)
                    rr_renderer_move_to(renderer, x, y);
                else
                    rr_renderer_line_to(renderer, x, y);
            }

            for (int i = hole_segments; i >= 0; --i)
            {
                float angle = (float)i * 2.0f * M_PI / hole_segments;
                float x = hole_r * cosf(angle);
                float y = hole_r * sinf(angle);
                if (i == hole_segments)
                    rr_renderer_move_to(renderer, x, y);
                else
                    rr_renderer_line_to(renderer, x, y);
            }

            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        }
        case rr_petal_id_rock:
        {
            {
                struct rr_renderer_context_state st0;
                rr_renderer_context_state_init(renderer, &st0);
                rr_renderer_rotate(renderer, 0.29f);
                rr_renderer_set_fill(renderer, 0xff777777);
                rr_renderer_set_stroke(renderer, 0xff5F5F5F);
                rr_renderer_set_line_width(renderer, 4.0f);
                rr_renderer_set_line_join(renderer, 1);
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, 0.0f, -16.0f);
                rr_renderer_line_to(renderer, 15.22f, -4.94f);
                rr_renderer_line_to(renderer, 9.4f, 12.94f);
                rr_renderer_line_to(renderer, -9.4f, 12.94f);
                rr_renderer_line_to(renderer, -15.22f, -4.94f);
                rr_renderer_line_to(renderer, 0.0f, -16.0f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
                rr_renderer_context_state_free(renderer, &st0);
            }
            break;
        }
case rr_petal_id_stick:
             rr_stick_draw(renderer);
             break;
         case rr_petal_id_hornet_egg:
             rr_renderer_set_stroke(renderer, 0xffb08a48);
             rr_renderer_set_fill(renderer, 0xffddad5a);
             rr_renderer_set_line_width(renderer, 3);
             rr_renderer_begin_path(renderer);
             rr_renderer_arc(renderer, 0, 0, 12);
             rr_renderer_fill(renderer);
             rr_renderer_stroke(renderer);
             break;

        // Duplicate honeybee_egg case (same render as case at line 653).
        // Kept as comment to avoid "duplicate case value" compile error.
        /*
        case rr_petal_id_honeybee_egg:
            rr_renderer_set_stroke(renderer, 0xffb08a48);
            rr_renderer_set_fill(renderer, 0xffddad5a);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0, 0, 12);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        */

        case rr_petal_id_moon:
            // Thân Mặt Trăng chính
            rr_renderer_set_fill(renderer, 0xff878787);
            rr_renderer_set_stroke(renderer, 0xff6f6d6e);
            rr_renderer_set_line_width(renderer, 2.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.0f, 0.0f, 9.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            
            // --- SINH HỐ DOUBLE-DRAW (MERGED OUTLINES) ---
            // Bước 1: Vẽ viền rộng của tất cả các hố
            rr_renderer_set_fill(renderer, 0xff848484);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.38f, 0.32f, 1.65f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff848484);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -4.05f, -3.14f, 3.20f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff848484);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 4.02f, 2.99f, 3.38f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff848484);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -3.66f, 3.15f, 2.54f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff848484);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 2.22f, -1.87f, 1.55f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff848484);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 1.00f, -5.61f, 2.60f);
            rr_renderer_fill(renderer);

            // Bước 2: Vẽ lòng trong đè lên
            rr_renderer_set_fill(renderer, 0xff999999);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.38f, 0.32f, 1.15f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff999999);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -4.05f, -3.14f, 2.70f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff999999);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 4.02f, 2.99f, 2.88f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff999999);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -3.66f, 3.15f, 2.04f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff999999);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 2.22f, -1.87f, 1.05f);
            rr_renderer_fill(renderer);
            rr_renderer_set_fill(renderer, 0xff999999);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 1.00f, -5.61f, 2.10f);
            rr_renderer_fill(renderer);
            break;
            
        case rr_petal_id_mjolnir:
        {
            // Handle
            rr_draw_custom_handle(renderer, 0.0f, -1.54f, 24.39f, 9.45f, 8.10f,
                                  0.72f, 0.64f, 0xff654a19, 0xff825828);

            // Head outer
            rr_draw_barrel_shape(renderer, 0.0f, -10.0f, 16.29f, 9.36f,
                                 0.0f, 1.98f, 3.42f, 0xff666666);

            // Head inner
            rr_draw_barrel_shape(renderer, 0.0f, -10.0f, 14.49f, 7.56f,
                                 3.15f, 1.62f, 0.90f, 0xff808080);

            // Dark circle at center
            rr_renderer_set_fill(renderer, 0xff666666);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0.0f, -10.0f, 7.2f);
            rr_renderer_fill(renderer);

            // 10-pointed star
            rr_draw_custom_petal(renderer, 0.0f, -10.0f, 10, 5.76f, 2.79f,
                                 0.00f, 1.00f, 0.0f, 0xff3df2f2, 0xff00c2c2, 0.54f);
            break;
        }
        case rr_petal_id_cactus:
        {
            rr_renderer_set_fill(renderer, 0xff39C660);
            rr_renderer_set_stroke(renderer, 0xff2DA14C);
            rr_renderer_set_line_width(renderer, 5.5f);
            struct rr_renderer_context_state state_star;
            rr_renderer_context_state_init(renderer, &state_star);
            rr_renderer_translate(renderer, 0.0f, 0.0f);
            rr_renderer_scale(renderer, 0.5f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0.0f, -30.0f);
            rr_renderer_line_to(renderer, 10.0f, -23.0f);
            rr_renderer_line_to(renderer, 21.0f, -21.0f);
            rr_renderer_line_to(renderer, 23.0f, -10.0f);
            rr_renderer_line_to(renderer, 30.0f, 0.0f);
            rr_renderer_line_to(renderer, 23.0f, 10.0f);
            rr_renderer_line_to(renderer, 21.0f, 21.0f);
            rr_renderer_line_to(renderer, 10.0f, 23.0f);
            rr_renderer_line_to(renderer, 0.0f, 30.0f);
            rr_renderer_line_to(renderer, -10.0f, 23.0f);
            rr_renderer_line_to(renderer, -21.0f, 21.0f);
            rr_renderer_line_to(renderer, -23.0f, 10.0f);
            rr_renderer_line_to(renderer, -30.0f, 0.0f);
            rr_renderer_line_to(renderer, -23.0f, -10.0f);
            rr_renderer_line_to(renderer, -21.0f, -21.0f);
            rr_renderer_line_to(renderer, -10.0f, -23.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_context_state_free(renderer, &state_star);

            rr_renderer_set_fill(renderer, 0xff74D78F);
            rr_renderer_set_stroke(renderer, 0xff74D78F);
            rr_renderer_set_line_width(renderer, 2.0f);
            struct rr_renderer_context_state state_circle;
            rr_renderer_context_state_init(renderer, &state_circle);
            rr_renderer_translate(renderer, 0.0f, 0.0f);
            rr_renderer_scale(renderer, 0.2f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0, 0, 30.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_context_state_free(renderer, &state_circle);
            break;
        }
        case rr_petal_id_cactus_golden:
        {
            rr_renderer_set_fill(renderer, 0xffe6d450);
            rr_renderer_set_stroke(renderer, 0xffb8a940);
            rr_renderer_set_line_width(renderer, 5.5f);
            struct rr_renderer_context_state state_outer;
            rr_renderer_context_state_init(renderer, &state_outer);
            rr_renderer_translate(renderer, 0.0f, 0.0f);
            rr_renderer_scale(renderer, 0.53f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0.0f, -30.0f);
            rr_renderer_line_to(renderer, 10.0f, -23.0f);
            rr_renderer_line_to(renderer, 21.0f, -21.0f);
            rr_renderer_line_to(renderer, 23.0f, -10.0f);
            rr_renderer_line_to(renderer, 30.0f, 0.0f);
            rr_renderer_line_to(renderer, 23.0f, 10.0f);
            rr_renderer_line_to(renderer, 21.0f, 21.0f);
            rr_renderer_line_to(renderer, 10.0f, 23.0f);
            rr_renderer_line_to(renderer, 0.0f, 30.0f);
            rr_renderer_line_to(renderer, -10.0f, 23.0f);
            rr_renderer_line_to(renderer, -21.0f, 21.0f);
            rr_renderer_line_to(renderer, -23.0f, 10.0f);
            rr_renderer_line_to(renderer, -30.0f, 0.0f);
            rr_renderer_line_to(renderer, -23.0f, -10.0f);
            rr_renderer_line_to(renderer, -21.0f, -21.0f);
            rr_renderer_line_to(renderer, -10.0f, -23.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_context_state_free(renderer, &state_outer);

            rr_renderer_set_fill(renderer, 0xffede084);
            struct rr_renderer_context_state state_inner;
            rr_renderer_context_state_init(renderer, &state_inner);
            rr_renderer_translate(renderer, 0.0f, 0.0f);
            rr_renderer_scale(renderer, 0.3f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0.0f, -30.0f);
            rr_renderer_line_to(renderer, 10.0f, -23.0f);
            rr_renderer_line_to(renderer, 21.0f, -21.0f);
            rr_renderer_line_to(renderer, 23.0f, -10.0f);
            rr_renderer_line_to(renderer, 30.0f, 0.0f);
            rr_renderer_line_to(renderer, 23.0f, 10.0f);
            rr_renderer_line_to(renderer, 21.0f, 21.0f);
            rr_renderer_line_to(renderer, 10.0f, 23.0f);
            rr_renderer_line_to(renderer, 0.0f, 30.0f);
            rr_renderer_line_to(renderer, -10.0f, 23.0f);
            rr_renderer_line_to(renderer, -21.0f, 21.0f);
            rr_renderer_line_to(renderer, -23.0f, 10.0f);
            rr_renderer_line_to(renderer, -30.0f, 0.0f);
            rr_renderer_line_to(renderer, -23.0f, -10.0f);
            rr_renderer_line_to(renderer, -21.0f, -21.0f);
            rr_renderer_line_to(renderer, -10.0f, -23.0f);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state_inner);

            rr_renderer_set_fill(renderer, 0xfff8f4d3);
            rr_renderer_set_stroke(renderer, 0xfff8f4d3);
            rr_renderer_set_line_width(renderer, 2.0f);
            struct rr_renderer_context_state state_center;
            rr_renderer_context_state_init(renderer, &state_center);
            rr_renderer_translate(renderer, 0.0f, 0.0f);
            rr_renderer_scale(renderer, 0.15f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0, 0, 30.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_context_state_free(renderer, &state_center);
            break;
        }
        case rr_petal_id_fangs:
        {
            {
                struct rr_renderer_context_state st0;
                rr_renderer_context_state_init(renderer, &st0);
                rr_renderer_rotate(renderer, 2.64f);

                // PHASE 1: oversized strokes (width ×2 = 4.0f) → builds full silhouette
                rr_renderer_set_stroke(renderer, 0xff7E0D0D);
                rr_renderer_set_line_width(renderer, 4.0f);
                rr_renderer_set_line_join(renderer, 1);
                {
                    struct rr_renderer_context_state st1;
                    rr_renderer_context_state_init(renderer, &st1);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 7.37f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st1);
                }
                {
                    struct rr_renderer_context_state st2;
                    rr_renderer_context_state_init(renderer, &st2);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, 0.0f, -17.0f);
                    rr_renderer_line_to(renderer, 6.8f, 0.0f);
                    rr_renderer_line_to(renderer, 0.0f, 17.0f);
                    rr_renderer_line_to(renderer, -6.8f, 0.0f);
                    rr_renderer_line_to(renderer, 0.0f, -17.0f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st2);
                }

                // PHASE 2: fills cover inner half of strokes → only outer border remains
                {
                    struct rr_renderer_context_state st3;
                    rr_renderer_context_state_init(renderer, &st3);
                    rr_renderer_set_fill(renderer, 0xff9C1010);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 7.37f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st3);
                }
                {
                    struct rr_renderer_context_state st4;
                    rr_renderer_context_state_init(renderer, &st4);
                    rr_renderer_set_fill(renderer, 0xff9C1010);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, 0.0f, -17.0f);
                    rr_renderer_line_to(renderer, 6.8f, 0.0f);
                    rr_renderer_line_to(renderer, 0.0f, 17.0f);
                    rr_renderer_line_to(renderer, -6.8f, 0.0f);
                    rr_renderer_line_to(renderer, 0.0f, -17.0f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st4);
                }
                rr_renderer_context_state_free(renderer, &st0);
            }
            break;
        }
        case rr_petal_id_sponge:
        {
            {
                struct rr_renderer_context_state st0;
                rr_renderer_context_state_init(renderer, &st0);
                rr_renderer_translate(renderer, 0.0f, -1.0f);
                rr_renderer_rotate(renderer, 0.19f);

                rr_renderer_set_stroke(renderer, 0xffc2a37d);
                rr_renderer_set_line_width(renderer, 7.0f);
                rr_renderer_set_line_join(renderer, 1);
                {
                    struct rr_renderer_context_state st1;
                    rr_renderer_context_state_init(renderer, &st1);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, 0.0f, -10.63f);
                    rr_renderer_line_to(renderer, 8.31f, -6.63f);
                    rr_renderer_line_to(renderer, 10.37f, 2.37f);
                    rr_renderer_line_to(renderer, 4.61f, 9.58f);
                    rr_renderer_line_to(renderer, -4.61f, 9.58f);
                    rr_renderer_line_to(renderer, -10.37f, 2.37f);
                    rr_renderer_line_to(renderer, -8.31f, -6.63f);
                    rr_renderer_line_to(renderer, 0.0f, -10.63f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st1);
                }
                {
                    struct rr_renderer_context_state st2;
                    rr_renderer_context_state_init(renderer, &st2);
                    rr_renderer_translate(renderer, -7.7f, -5.87f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st2);
                }
                {
                    struct rr_renderer_context_state st3;
                    rr_renderer_context_state_init(renderer, &st3);
                    rr_renderer_translate(renderer, 7.7f, -5.87f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st3);
                }
                {
                    struct rr_renderer_context_state st4;
                    rr_renderer_context_state_init(renderer, &st4);
                    rr_renderer_translate(renderer, 0.0f, -9.53f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st4);
                }
                {
                    struct rr_renderer_context_state st5;
                    rr_renderer_context_state_init(renderer, &st5);
                    rr_renderer_translate(renderer, 9.53f, 2.2f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st5);
                }
                {
                    struct rr_renderer_context_state st6;
                    rr_renderer_context_state_init(renderer, &st6);
                    rr_renderer_translate(renderer, 4.4f, 8.8f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st6);
                }
                {
                    struct rr_renderer_context_state st7;
                    rr_renderer_context_state_init(renderer, &st7);
                    rr_renderer_translate(renderer, -4.4f, 8.8f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st7);
                }
                {
                    struct rr_renderer_context_state st8;
                    rr_renderer_context_state_init(renderer, &st8);
                    rr_renderer_translate(renderer, -9.53f, 2.2f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st8);
                }

                {
                    struct rr_renderer_context_state st9;
                    rr_renderer_context_state_init(renderer, &st9);
                    rr_renderer_set_fill(renderer, 0xffefc99a);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, 0.0f, -10.63f);
                    rr_renderer_line_to(renderer, 8.31f, -6.63f);
                    rr_renderer_line_to(renderer, 10.37f, 2.37f);
                    rr_renderer_line_to(renderer, 4.61f, 9.58f);
                    rr_renderer_line_to(renderer, -4.61f, 9.58f);
                    rr_renderer_line_to(renderer, -10.37f, 2.37f);
                    rr_renderer_line_to(renderer, -8.31f, -6.63f);
                    rr_renderer_line_to(renderer, 0.0f, -10.63f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st9);
                }
                {
                    struct rr_renderer_context_state st10;
                    rr_renderer_context_state_init(renderer, &st10);
                    rr_renderer_translate(renderer, -7.7f, -5.87f);
                    rr_renderer_set_fill(renderer, 0xffefc99a);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st10);
                }
                {
                    struct rr_renderer_context_state st11;
                    rr_renderer_context_state_init(renderer, &st11);
                    rr_renderer_translate(renderer, 7.7f, -5.87f);
                    rr_renderer_set_fill(renderer, 0xffefc99a);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st11);
                }
                {
                    struct rr_renderer_context_state st12;
                    rr_renderer_context_state_init(renderer, &st12);
                    rr_renderer_translate(renderer, 0.0f, -9.53f);
                    rr_renderer_set_fill(renderer, 0xffefc99a);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st12);
                }
                {
                    struct rr_renderer_context_state st13;
                    rr_renderer_context_state_init(renderer, &st13);
                    rr_renderer_translate(renderer, 9.53f, 2.2f);
                    rr_renderer_set_fill(renderer, 0xffefc99a);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st13);
                }
                {
                    struct rr_renderer_context_state st14;
                    rr_renderer_context_state_init(renderer, &st14);
                    rr_renderer_translate(renderer, 4.4f, 8.8f);
                    rr_renderer_set_fill(renderer, 0xffefc99a);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st14);
                }
                {
                    struct rr_renderer_context_state st15;
                    rr_renderer_context_state_init(renderer, &st15);
                    rr_renderer_translate(renderer, -4.4f, 8.8f);
                    rr_renderer_set_fill(renderer, 0xffefc99a);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st15);
                }
                {
                    struct rr_renderer_context_state st16;
                    rr_renderer_context_state_init(renderer, &st16);
                    rr_renderer_translate(renderer, -9.53f, 2.2f);
                    rr_renderer_set_fill(renderer, 0xffefc99a);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, 0, 0, 4.08f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st16);
                }
                rr_renderer_context_state_free(renderer, &st0);
            }
            break;
        }
        case rr_petal_id_cotton:
        {
            {
                struct rr_renderer_context_state st0;
                rr_renderer_context_state_init(renderer, &st0);
                rr_renderer_rotate(renderer, -1.09f);

                rr_renderer_set_stroke(renderer, 0xffc1c1c1);
                rr_renderer_set_line_width(renderer, 4.0f);
                rr_renderer_set_line_join(renderer, 1);
                {
                    struct rr_renderer_context_state st1;
                    rr_renderer_context_state_init(renderer, &st1);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, -5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, -21.0f, 5.09f, -13.44f);
                    rr_renderer_line_to(renderer, 5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 10.18f, -5.88f, 14.19f, 2.31f);
                    rr_renderer_line_to(renderer, 14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, 18.19f, 10.5f, 9.09f, 11.13f);
                    rr_renderer_line_to(renderer, 9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, 11.76f, -9.09f, 11.13f);
                    rr_renderer_line_to(renderer, -9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, -18.19f, 10.5f, -14.19f, 2.31f);
                    rr_renderer_line_to(renderer, -14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, -10.18f, -5.88f, -5.09f, -13.44f);
                    rr_renderer_line_to(renderer, -5.09f, -13.44f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st1);
                }
                {
                    struct rr_renderer_context_state st2;
                    rr_renderer_context_state_init(renderer, &st2);
                    rr_renderer_rotate(renderer, 0.86f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, -5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, -21.0f, 5.09f, -13.44f);
                    rr_renderer_line_to(renderer, 5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 10.18f, -5.88f, 14.19f, 2.31f);
                    rr_renderer_line_to(renderer, 14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, 18.19f, 10.5f, 9.09f, 11.13f);
                    rr_renderer_line_to(renderer, 9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, 11.76f, -9.09f, 11.13f);
                    rr_renderer_line_to(renderer, -9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, -18.19f, 10.5f, -14.19f, 2.31f);
                    rr_renderer_line_to(renderer, -14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, -10.18f, -5.88f, -5.09f, -13.44f);
                    rr_renderer_line_to(renderer, -5.09f, -13.44f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st2);
                }
                {
                    struct rr_renderer_context_state st3;
                    rr_renderer_context_state_init(renderer, &st3);
                    rr_renderer_rotate(renderer, -0.65f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, -5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, -21.0f, 5.09f, -13.44f);
                    rr_renderer_line_to(renderer, 5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 10.18f, -5.88f, 14.19f, 2.31f);
                    rr_renderer_line_to(renderer, 14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, 18.19f, 10.5f, 9.09f, 11.13f);
                    rr_renderer_line_to(renderer, 9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, 11.76f, -9.09f, 11.13f);
                    rr_renderer_line_to(renderer, -9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, -18.19f, 10.5f, -14.19f, 2.31f);
                    rr_renderer_line_to(renderer, -14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, -10.18f, -5.88f, -5.09f, -13.44f);
                    rr_renderer_line_to(renderer, -5.09f, -13.44f);
                    rr_renderer_stroke(renderer);
                    rr_renderer_context_state_free(renderer, &st3);
                }

                {
                    struct rr_renderer_context_state st4;
                    rr_renderer_context_state_init(renderer, &st4);
                    rr_renderer_set_fill(renderer, 0xffeeeeee);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, -5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, -21.0f, 5.09f, -13.44f);
                    rr_renderer_line_to(renderer, 5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 10.18f, -5.88f, 14.19f, 2.31f);
                    rr_renderer_line_to(renderer, 14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, 18.19f, 10.5f, 9.09f, 11.13f);
                    rr_renderer_line_to(renderer, 9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, 11.76f, -9.09f, 11.13f);
                    rr_renderer_line_to(renderer, -9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, -18.19f, 10.5f, -14.19f, 2.31f);
                    rr_renderer_line_to(renderer, -14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, -10.18f, -5.88f, -5.09f, -13.44f);
                    rr_renderer_line_to(renderer, -5.09f, -13.44f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st4);
                }
                {
                    struct rr_renderer_context_state st5;
                    rr_renderer_context_state_init(renderer, &st5);
                    rr_renderer_rotate(renderer, 0.86f);
                    rr_renderer_set_fill(renderer, 0xffeeeeee);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, -5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, -21.0f, 5.09f, -13.44f);
                    rr_renderer_line_to(renderer, 5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 10.18f, -5.88f, 14.19f, 2.31f);
                    rr_renderer_line_to(renderer, 14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, 18.19f, 10.5f, 9.09f, 11.13f);
                    rr_renderer_line_to(renderer, 9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, 11.76f, -9.09f, 11.13f);
                    rr_renderer_line_to(renderer, -9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, -18.19f, 10.5f, -14.19f, 2.31f);
                    rr_renderer_line_to(renderer, -14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, -10.18f, -5.88f, -5.09f, -13.44f);
                    rr_renderer_line_to(renderer, -5.09f, -13.44f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st5);
                }
                {
                    struct rr_renderer_context_state st6;
                    rr_renderer_context_state_init(renderer, &st6);
                    rr_renderer_rotate(renderer, -0.65f);
                    rr_renderer_set_fill(renderer, 0xffeeeeee);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, -5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, -21.0f, 5.09f, -13.44f);
                    rr_renderer_line_to(renderer, 5.09f, -13.44f);
                    rr_renderer_quadratic_curve_to(renderer, 10.18f, -5.88f, 14.19f, 2.31f);
                    rr_renderer_line_to(renderer, 14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, 18.19f, 10.5f, 9.09f, 11.13f);
                    rr_renderer_line_to(renderer, 9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, 0.0f, 11.76f, -9.09f, 11.13f);
                    rr_renderer_line_to(renderer, -9.09f, 11.13f);
                    rr_renderer_quadratic_curve_to(renderer, -18.19f, 10.5f, -14.19f, 2.31f);
                    rr_renderer_line_to(renderer, -14.19f, 2.31f);
                    rr_renderer_quadratic_curve_to(renderer, -10.18f, -5.88f, -5.09f, -13.44f);
                    rr_renderer_line_to(renderer, -5.09f, -13.44f);
                    rr_renderer_fill(renderer);
                    rr_renderer_context_state_free(renderer, &st6);
                }
                rr_renderer_context_state_free(renderer, &st0);
            }
            break;
        }
        case rr_petal_id_missle:
            rr_renderer_scale(renderer, 1.5f);
            rr_petal_missile_draw(renderer);
            break;
        case rr_petal_id_staff:
        {
            {
                struct rr_renderer_context_state st0;
                rr_renderer_context_state_init(renderer, &st0);
                rr_renderer_translate(renderer, 0.0f, 7.0f);
                rr_renderer_rotate(renderer, -1.56f);
                rr_renderer_set_fill(renderer, 0xff7d5a1f);
                rr_renderer_set_stroke(renderer, 0xff654b18);
                rr_renderer_set_line_width(renderer, 2.0f);
                rr_renderer_set_line_join(renderer, 1);
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, -8.75f, -1.67f);
                rr_renderer_line_to(renderer, 8.75f, -1.67f);
                rr_renderer_line_to(renderer, 8.75f, 1.67f);
                rr_renderer_line_to(renderer, -8.75f, 1.67f);
                rr_renderer_line_to(renderer, -8.75f, -1.67f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
                rr_renderer_context_state_free(renderer, &st0);
            }
            {
                struct rr_renderer_context_state st1;
                rr_renderer_context_state_init(renderer, &st1);
                rr_renderer_translate(renderer, -3.0f, -3.0f);
                rr_renderer_rotate(renderer, -2.26f);
                rr_renderer_set_fill(renderer, 0xff7d5a1f);
                rr_renderer_set_stroke(renderer, 0xff654b18);
                rr_renderer_set_line_width(renderer, 2.0f);
                rr_renderer_set_line_join(renderer, 1);
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, -3.75f, -1.67f);
                rr_renderer_line_to(renderer, 3.75f, -1.67f);
                rr_renderer_line_to(renderer, 3.75f, 1.67f);
                rr_renderer_line_to(renderer, -3.75f, 1.67f);
                rr_renderer_line_to(renderer, -3.75f, -1.67f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
                rr_renderer_context_state_free(renderer, &st1);
            }
            {
                struct rr_renderer_context_state st2;
                rr_renderer_context_state_init(renderer, &st2);
                rr_renderer_translate(renderer, -4.0f, -8.0f);
                rr_renderer_rotate(renderer, -0.94f);
                rr_renderer_set_fill(renderer, 0xff7d5a1f);
                rr_renderer_set_stroke(renderer, 0xff654b18);
                rr_renderer_set_line_width(renderer, 2.0f);
                rr_renderer_set_line_join(renderer, 1);
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, -3.75f, -1.67f);
                rr_renderer_line_to(renderer, 3.75f, -1.67f);
                rr_renderer_line_to(renderer, 3.75f, 1.67f);
                rr_renderer_line_to(renderer, -3.75f, 1.67f);
                rr_renderer_line_to(renderer, -3.75f, -1.67f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
                rr_renderer_context_state_free(renderer, &st2);
            }
            {
                struct rr_renderer_context_state st3;
                rr_renderer_context_state_init(renderer, &st3);
                rr_renderer_translate(renderer, 1.0f, -10.0f);
                rr_renderer_rotate(renderer, -0.04f);
                rr_renderer_set_fill(renderer, 0xff7d5a1f);
                rr_renderer_set_stroke(renderer, 0xff654b18);
                rr_renderer_set_line_width(renderer, 2.0f);
                rr_renderer_set_line_join(renderer, 1);
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, -3.75f, -1.67f);
                rr_renderer_line_to(renderer, 3.75f, -1.67f);
                rr_renderer_line_to(renderer, 3.75f, 1.67f);
                rr_renderer_line_to(renderer, -3.75f, 1.67f);
                rr_renderer_line_to(renderer, -3.75f, -1.67f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
                rr_renderer_context_state_free(renderer, &st3);
            }
            {
                struct rr_renderer_context_state st4;
                rr_renderer_context_state_init(renderer, &st4);
                rr_renderer_translate(renderer, 5.0f, -8.0f);
                rr_renderer_rotate(renderer, 0.93f);
                rr_renderer_set_fill(renderer, 0xff7d5a1f);
                rr_renderer_set_stroke(renderer, 0xff654b18);
                rr_renderer_set_line_width(renderer, 2.0f);
                rr_renderer_set_line_join(renderer, 1);
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, -3.75f, -1.67f);
                rr_renderer_line_to(renderer, 3.75f, -1.67f);
                rr_renderer_line_to(renderer, 3.75f, 1.67f);
                rr_renderer_line_to(renderer, -3.75f, 1.67f);
                rr_renderer_line_to(renderer, -3.75f, -1.67f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
                rr_renderer_context_state_free(renderer, &st4);
            }
            break;
        }
        case rr_petal_id_hell_star:
        {
            {
                struct rr_renderer_context_state st0;
                rr_renderer_context_state_init(renderer, &st0);
                rr_renderer_rotate(renderer, -0.37f);
                rr_renderer_set_fill(renderer, 0xffAD1617);
                rr_renderer_set_stroke(renderer, 0xff8B1312);
                rr_renderer_set_line_width(renderer, 3.0f);
                rr_renderer_set_line_join(renderer, 1);
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, -0.41f, -24.83f);
                rr_renderer_quadratic_curve_to(renderer, 0.0f, -26.0f, 0.41f, -24.83f);
                rr_renderer_line_to(renderer, 5.71f, -9.59f);
                rr_renderer_quadratic_curve_to(renderer, 6.11f, -8.41f, 7.35f, -8.39f);
                rr_renderer_line_to(renderer, 23.49f, -8.06f);
                rr_renderer_quadratic_curve_to(renderer, 24.73f, -8.03f, 23.74f, -7.28f);
                rr_renderer_line_to(renderer, 10.88f, 2.46f);
                rr_renderer_quadratic_curve_to(renderer, 9.89f, 3.21f, 10.25f, 4.4f);
                rr_renderer_line_to(renderer, 14.92f, 19.85f);
                rr_renderer_quadratic_curve_to(renderer, 15.28f, 21.03f, 14.26f, 20.33f);
                rr_renderer_line_to(renderer, 1.02f, 11.11f);
                rr_renderer_quadratic_curve_to(renderer, 0.0f, 10.4f, -1.02f, 11.11f);
                rr_renderer_line_to(renderer, -14.26f, 20.33f);
                rr_renderer_quadratic_curve_to(renderer, -15.28f, 21.03f, -14.92f, 19.85f);
                rr_renderer_line_to(renderer, -10.25f, 4.4f);
                rr_renderer_quadratic_curve_to(renderer, -9.89f, 3.21f, -10.88f, 2.46f);
                rr_renderer_line_to(renderer, -23.74f, -7.28f);
                rr_renderer_quadratic_curve_to(renderer, -24.73f, -8.03f, -23.49f, -8.06f);
                rr_renderer_line_to(renderer, -7.35f, -8.39f);
                rr_renderer_quadratic_curve_to(renderer, -6.11f, -8.41f, -5.71f, -9.59f);
                rr_renderer_line_to(renderer, -0.41f, -24.83f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
                rr_renderer_context_state_free(renderer, &st0);
            }
            {
                struct rr_renderer_context_state st1;
                rr_renderer_context_state_init(renderer, &st1);
                rr_renderer_rotate(renderer, 0.3f);
                rr_renderer_set_fill(renderer, 0xffAD1617);
                rr_renderer_set_stroke(renderer, 0xff8B1312);
                rr_renderer_set_line_width(renderer, 3.0f);
                rr_renderer_set_line_join(renderer, 1);
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, -0.48f, -9.65f);
                rr_renderer_quadratic_curve_to(renderer, 0.0f, -10.0f, 0.48f, -9.65f);
                rr_renderer_line_to(renderer, 9.04f, -3.44f);
                rr_renderer_quadratic_curve_to(renderer, 9.51f, -3.09f, 9.33f, -2.53f);
                rr_renderer_line_to(renderer, 6.06f, 7.53f);
                rr_renderer_quadratic_curve_to(renderer, 5.88f, 8.09f, 5.29f, 8.09f);
                rr_renderer_line_to(renderer, -5.29f, 8.09f);
                rr_renderer_quadratic_curve_to(renderer, -5.88f, 8.09f, -6.06f, 7.53f);
                rr_renderer_line_to(renderer, -9.33f, -2.53f);
                rr_renderer_quadratic_curve_to(renderer, -9.51f, -3.09f, -9.04f, -3.44f);
                rr_renderer_line_to(renderer, -0.48f, -9.65f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
                rr_renderer_context_state_free(renderer, &st1);
            }
            break;
        }
        case rr_petal_id_crown:
        {
            {
                struct rr_renderer_context_state st0;
                rr_renderer_context_state_init(renderer, &st0);
                rr_renderer_scale(renderer, 0.4f);
                rr_petal_crown_draw(renderer);
                rr_renderer_context_state_free(renderer, &st0);
            }
            break;
        }
        case rr_petal_id_crown_pharaoh:
        {
            {
                struct rr_renderer_context_state st0;
                rr_renderer_context_state_init(renderer, &st0);
                rr_renderer_rotate(renderer, 90.0f * (float)M_PI / 180.0f);
                rr_renderer_scale(renderer, 0.7f);
                rr_beetle_king_crown_draw(renderer);
                rr_renderer_context_state_free(renderer, &st0);
            }
            break;
        }
        case rr_petal_id_pincer:
        {
            // Toa do fit tu anh reference 509x515 (mask theo mau tach outer/inner,
            // approxPolyDP lay diem goc, lam muot bang Catmull-Rom -> cubic bezier).
            // Khop 99.45% so voi anh goc. Tam local (0,0) = centroid dien tich cua
            // outer shape trong khong gian pixel goc (256.62, 219.82).
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_renderer_scale(renderer, 20.0f / 154.0f);
            rr_renderer_translate(renderer, -256.62f, -219.82f);

            // Lop day - vien ngoai cang
            rr_renderer_set_fill(renderer, 0xff292929);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 147.0f, 181.0f);
            rr_renderer_bezier_curve_to(renderer, 140.3f, 186.2f, 140.2f, 191.5f,
                                        151.0f, 199.0f);
            rr_renderer_bezier_curve_to(renderer, 161.8f, 206.5f, 196.2f, 217.7f,
                                        212.0f, 226.0f);
            rr_renderer_bezier_curve_to(renderer, 227.8f, 234.3f, 235.8f, 240.2f,
                                        246.0f, 249.0f);
            rr_renderer_bezier_curve_to(renderer, 256.2f, 257.8f, 265.7f, 267.8f,
                                        273.0f, 279.0f);
            rr_renderer_bezier_curve_to(renderer, 280.3f, 290.2f, 284.3f, 310.7f,
                                        290.0f, 316.0f);
            rr_renderer_bezier_curve_to(renderer, 295.7f, 321.3f, 301.5f, 319.8f,
                                        307.0f, 311.0f);
            rr_renderer_bezier_curve_to(renderer, 312.5f, 302.2f, 319.8f, 276.8f,
                                        323.0f, 263.0f);
            rr_renderer_bezier_curve_to(renderer, 326.2f, 249.2f, 326.5f, 238.0f,
                                        326.0f, 228.0f);
            rr_renderer_bezier_curve_to(renderer, 325.5f, 218.0f, 323.5f, 210.5f,
                                        320.0f, 203.0f);
            rr_renderer_bezier_curve_to(renderer, 316.5f, 195.5f, 311.3f, 188.5f,
                                        305.0f, 183.0f);
            rr_renderer_bezier_curve_to(renderer, 298.7f, 177.5f, 291.2f, 173.2f,
                                        282.0f, 170.0f);
            rr_renderer_bezier_curve_to(renderer, 272.8f, 166.8f, 265.2f, 164.3f,
                                        250.0f, 164.0f);
            rr_renderer_bezier_curve_to(renderer, 234.8f, 163.7f, 208.2f, 165.2f,
                                        191.0f, 168.0f);
            rr_renderer_bezier_curve_to(renderer, 173.8f, 170.8f, 153.7f, 175.8f,
                                        147.0f, 181.0f);
            rr_renderer_fill(renderer);

            // Lop highlight sang hon, nam phia trong (khong dung tim canh ngoai)
            rr_renderer_set_fill(renderer, 0xff333333);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 205.0f, 193.0f);
            rr_renderer_bezier_curve_to(renderer, 205.2f, 198.7f, 242.8f, 213.2f,
                                        258.0f, 225.0f);
            rr_renderer_bezier_curve_to(renderer, 273.2f, 236.8f, 289.0f, 261.3f,
                                        296.0f, 264.0f);
            rr_renderer_bezier_curve_to(renderer, 303.0f, 266.7f, 299.5f, 247.8f,
                                        300.0f, 241.0f);
            rr_renderer_bezier_curve_to(renderer, 300.5f, 234.2f, 301.2f, 229.5f,
                                        299.0f, 223.0f);
            rr_renderer_bezier_curve_to(renderer, 296.8f, 216.5f, 294.0f, 207.3f,
                                        287.0f, 202.0f);
            rr_renderer_bezier_curve_to(renderer, 280.0f, 196.7f, 270.7f, 192.5f,
                                        257.0f, 191.0f);
            rr_renderer_bezier_curve_to(renderer, 243.3f, 189.5f, 204.8f, 187.3f,
                                        205.0f, 193.0f);
            rr_renderer_fill(renderer);

            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_iris:
        {
            // Toa do fit tu anh reference 416x414 (OpenCV fitEllipse). Ca 2 vong
            // deu la hinh tron gan tuyet doi (sai lech truc <0.2%) nen chi can
            // 1 ban kinh, khong can rr_renderer_ellipse. Khop 99.3% so voi anh goc.
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_renderer_scale(renderer, 12.0f / 52.75f);
            rr_renderer_translate(renderer, -208.5f, -169.8f);

            rr_renderer_set_fill(renderer, 0xffa761b1); // vien ngoai tim dam
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 208.5f, 169.8f, 52.75f);
            rr_renderer_fill(renderer);

            rr_renderer_set_fill(renderer, 0xffcd77db); // long trong tim nhat
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 208.5f, 169.8f, 31.8f);
            rr_renderer_fill(renderer);

            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_totem:
        {
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_renderer_scale(renderer, 1.0f);
            rr_petal_totem_draw(renderer);
            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_soil:
        {
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            struct RockVertex pts[10];
            static const float radii[10] = {11.0f, 10.2f, 11.6f, 10.4f, 11.2f,
                                            10.0f, 11.8f, 10.6f, 12.0f, 10.4f};
            for (int i = 0; i < 10; ++i)
            {
                float angle = (float)i * 2.0f * (float)M_PI / 10.0f;
                pts[i].x = radii[i] * cosf(angle);
                pts[i].y = radii[i] * sinf(angle);
            }
            rr_draw_rounded_rock_polygon(renderer, pts, 10, 0.55f, 0xff695117,
                                         0xff564212, 1.8f);
            rr_renderer_set_fill(renderer, 0xff564212);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -3.0f, -2.5f, 1.1f);
            rr_renderer_arc(renderer, 3.2f, 1.8f, 0.9f);
            rr_renderer_arc(renderer, 1.2f, -3.4f, 0.8f);
            rr_renderer_arc(renderer, -2.0f, 3.4f, 0.9f);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_shovel:
        {
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_renderer_scale(renderer, 0.7f);
            rr_petal_shovel_draw(renderer);
            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_corn:
        {
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_renderer_scale(renderer, 0.6f);
            rr_petal_corn_draw(renderer);
            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_rice:
        {
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_renderer_scale(renderer, 0.75f);
            rr_petal_rice_draw(renderer);
            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_chitin:
        {
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_renderer_scale(renderer, 0.8f);
            rr_petal_chitin_draw(renderer);
            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_ant_egg:
        case rr_petal_id_antfire_egg:
        {
            rr_renderer_set_stroke(renderer, 0xffcfa995);
            rr_renderer_set_fill(renderer, 0xfffdd1b7);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0, 0, 12);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            break;
        }
        case rr_petal_id_candy_h:
        {
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_petal_candy_h_draw(renderer);
            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_scythe:
        {
            struct rr_renderer_context_state st0;
            rr_renderer_context_state_init(renderer, &st0);
            rr_petal_scythe_draw(renderer);
            rr_renderer_context_state_free(renderer, &st0);
            break;
        }
        case rr_petal_id_mimic:
        {
            rr_petal_mimic_draw(renderer, rarity);
            break;
        }
        case rr_petal_id_lentil:
        {
            rr_petal_lentil_draw(renderer);
            break;
        }
        case rr_petal_id_soul_splitter:
        {
            rr_petal_soul_splitter_draw(renderer, rarity);
            break;
        }
        case rr_petal_id_snowflake:
        {
            rr_petal_snowflake_draw(renderer);
            break;
        }
        case rr_petal_id_boulder:
        {
            rr_petal_boulder_draw(renderer);
            break;
        }
        case rr_petal_id_elemental:
        {
            rr_petal_elemental_draw(renderer);
            break;
        }
        case rr_petal_id_ice_dragon_egg:
        case rr_petal_id_fire_dragon_egg:
        case rr_petal_id_lightning_dragon_egg:
        case rr_petal_id_earth_dragon_egg:
        case rr_petal_id_rainbow_dragon_egg:
        {
            rr_petal_dragon_egg_draw(renderer, id, rarity);
            break;
        }
        case rr_petal_id_mosasaurus_egg:
        case rr_petal_id_elasmosaurus_egg:
        case rr_petal_id_shonisaurus_egg:
        case rr_petal_id_tarbosaurus_egg:
        {
            rr_petal_prehistoric_egg_draw(renderer, id, rarity);
            break;
        }
        default:
            break;
        }
    }
}

void rr_renderer_draw_static_petal(struct rr_renderer *renderer, uint8_t id,
                                   uint8_t rarity, uint8_t flags)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    uint32_t count = RR_PETAL_DATA[id].count[rarity];
    if (id == rr_petal_id_peas)
        rr_renderer_rotate(renderer, 1.0f - M_PI / 4.0f);
    if (count <= 1)
    {
        if (id == rr_petal_id_candy_h)
            g_candy_h_variant = 0;
        if (id == rr_petal_id_shell || id == rr_petal_id_missle)
            rr_renderer_rotate(renderer, 1.0f);
        else if (id == rr_petal_id_leaf)
            rr_renderer_rotate(renderer, -1.0f);
        else if (id == rr_petal_id_magnet)
            rr_renderer_rotate(renderer, -1.0f);
        else if (id == rr_petal_id_bone)
            rr_renderer_rotate(renderer, -1.0f);
        else if (id == rr_petal_id_club)
            rr_renderer_rotate(renderer, -1.0f);
        else if (id == rr_petal_id_feather)
            rr_renderer_rotate(renderer, 0.5f);
        else if (id == rr_petal_id_beak)
            rr_renderer_rotate(renderer, 1.0f);
        else if (id == rr_petal_id_lightning)
            rr_renderer_rotate(renderer, 1.0f);
        else if (id == rr_petal_id_fireball)
            rr_renderer_rotate(renderer, -1.0f + M_PI);
        else if (id == rr_petal_id_meteor)
            rr_renderer_rotate(renderer, -M_PI / 4);
        else if (id == rr_petal_id_mandible)
            rr_renderer_rotate(renderer, -1.0f);
        else if (id == rr_petal_id_wax)
            rr_renderer_rotate(renderer, 0.3f);
        else if (id == rr_petal_id_staff)
            rr_renderer_rotate(renderer, 0.5f);
        rr_renderer_draw_petal(renderer, id, flags, rarity);
    }
    else
    {
        struct rr_renderer_context_state state;
        float r = RR_PETAL_DATA[id].clump_radius == 0.0f
                      ? 10.0f
                      : RR_PETAL_DATA[id].clump_radius;
        for (uint32_t i = 0; i < count; ++i)
        {
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, r, 0.0f);
            if (id == rr_petal_id_shell)
            {
                if (rarity == rr_rarity_id_mythic)
                {
                    rr_renderer_scale2(renderer, 1, -1);
                    rr_renderer_rotate(renderer, -1.0f);
                }
                else
                    rr_renderer_rotate(renderer, 1.0f);
            }
            else if (id == rr_petal_id_leaf)
                rr_renderer_rotate(renderer, -1.0f);
            else if (id == rr_petal_id_stinger && rarity >= rr_rarity_id_ancient)
                rr_renderer_rotate(renderer, M_PI);
            else if (id == rr_petal_id_wax)
                rr_renderer_rotate(renderer, 0.3f);
            if (id == rr_petal_id_candy_h)
                g_candy_h_variant = (uint8_t)i;
            rr_renderer_draw_petal(renderer, id, flags, rarity);
            rr_renderer_context_state_free(renderer, &state);
            rr_renderer_rotate(renderer, M_PI * 2.0f / count);
        }
    }
    rr_renderer_context_state_free(renderer, &state);
}

void rr_renderer_draw_petal_with_name(struct rr_renderer *renderer, uint8_t id,
                                      uint8_t rarity)
{
    rr_renderer_translate(renderer, 0, -5);
    rr_renderer_draw_static_petal(renderer, id, rarity, 1);
    rr_renderer_translate(renderer, 0, 25);
    rr_renderer_draw_petal_name(renderer, id, 12, 0, 0);
}

static void rr_renderer_petal_cache_draw()
{
    rr_renderer_set_transform(&petal_cache, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(&petal_cache, IMAGE_SIZE / 2, IMAGE_SIZE / 2);
    struct rr_renderer_context_state state;
    for (uint32_t i = 0; i < rr_petal_id_max; ++i)
    {
        rr_renderer_context_state_init(&petal_cache, &state);
        rr_renderer_scale(&petal_cache, IMAGE_SIZE / 50);
        rr_renderer_draw_petal(&petal_cache, i, 0, 0);
        rr_renderer_context_state_free(&petal_cache, &state);
        rr_renderer_translate(&petal_cache, IMAGE_SIZE, 0);
    }
}

static void rr_renderer_petal_cache_redraw(void *captures)
{
    rr_renderer_petal_cache_draw();
}

void rr_renderer_petal_cache_init()
{
    rr_renderer_spritesheet_init(&candy_sprites, NULL,
                                 64, 64, draw_candy_sprite_0,
                                 64, 64, draw_candy_sprite_1,
                                 64, 64, draw_candy_sprite_2, 0);

    rr_renderer_init(&petal_cache);
    rr_renderer_set_dimensions(&petal_cache, IMAGE_SIZE * rr_petal_id_max,
                               IMAGE_SIZE);
    petal_cache.on_context_restore = rr_renderer_petal_cache_redraw;
    rr_renderer_petal_cache_draw();
}

