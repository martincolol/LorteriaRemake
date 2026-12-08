#include <Client/Renderer/RenderHalloweenWall.h>
#include <Client/Renderer/RenderHellCreekWall.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Assets/Mob/Pumpkin.h>
#include <Client/Assets/Mob/PumpkinCandyBucket.h>
#include <Client/Assets/RenderFunctions.h>
#include <Shared/Crypto.h>
#include <Shared/HellCreekWall.h>
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// Fast approximate Euclidean distance (No square root, 60+ FPS optimized)
static inline float rr_fast_dist(float x1, float y1, float x2, float y2)
{
    float dx = fabsf(x1 - x2);
    float dy = fabsf(y1 - y2);
    return (dx > dy) ? (dx + 0.5f * dy) : (dy + 0.5f * dx);
}

static inline bool is_wall_cell(struct rr_maze_grid *grid, uint32_t maze_dim, int32_t x, int32_t y)
{
    if (x < 0 || y < 0 || x >= (int32_t)maze_dim || y >= (int32_t)maze_dim)
        return true;
    return grid[y * maze_dim + x].difficulty == 0;
}

static inline bool is_floor_cell(struct rr_maze_grid *grid, uint32_t maze_dim, int32_t x, int32_t y)
{
    if (x < 0 || y < 0 || x >= (int32_t)maze_dim || y >= (int32_t)maze_dim)
        return false;
    return grid[y * maze_dim + x].difficulty > 0;
}

static uint32_t hash_cell(int32_t x, int32_t y, uint32_t salt)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + salt * 1013904223u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// =========================================================================
// SECTION 1: HALLOWEEN BACKGROUND SCATTER & ATMOSPHERE RENDERERS
// =========================================================================

// Official Mob 51 Pumpkin Render Wrapper for Props & Decor (No Drop Shadow)
static void draw_hw_mob_pumpkin(struct rr_renderer *r, float px, float py, float scale, float rot, uint8_t variant)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);
    rr_renderer_rotate(r, rot);

    // Official Mob 51 model radius is ~75px, scale down by 0.32 to match decor prop size
    rr_renderer_scale(r, scale * 0.32f);
    rr_pumpkin_draw(r, 0.0f, variant % 8);

    rr_renderer_context_state_free(r, &st);
}

static inline void draw_hw_mini_jack_o_lantern(struct rr_renderer *r, float px, float py, float scale, float rot)
{
    draw_hw_mob_pumpkin(r, px, py, scale * 2.2f, rot, 0);
}

// Eerie Spooky Grass Tufts for Halloween Background Mire ("cỏ trên background")
static void draw_hw_spooky_grass_tuft(struct rr_renderer *r, float px, float py, float scale, float rot, uint32_t seed)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, scale);

    // 5 slender, curving eerie grass blades fanning out from the base
    static const struct {
        float tip_x;
        float tip_y;
        float ctrl_x;
        float ctrl_y;
        float base_w;
    } blades[5] = {
        { -18.0f, -19.0f, -14.0f,  -8.0f, 4.0f },
        {  -9.0f, -27.0f,  -6.0f, -14.0f, 4.6f },
        {   2.0f, -31.0f,   0.0f, -16.0f, 5.0f },
        {  13.0f, -26.0f,   9.0f, -13.0f, 4.6f },
        {  21.0f, -17.0f,  16.0f,  -7.0f, 4.0f }
    };

    uint32_t fill_col   = ((seed & 1) == 0) ? 0xff2f481c : 0xff3b2944; // Spooky moss green or dark purple
    uint32_t border_col = ((seed & 1) == 0) ? 0xff1b2d0d : 0xff1f1526; // Deep tone-sur-tone border
    uint32_t tip_col    = ((seed & 2) == 0) ? 0xff548529 : 0xff704c85; // Subtle brighter tip highlight

    for (int b = 0; b < 5; ++b)
    {
        float tx = blades[b].tip_x;
        float ty = blades[b].tip_y;
        float cx = blades[b].ctrl_x;
        float cy = blades[b].ctrl_y;
        float bw = blades[b].base_w;

        // Blade contour
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -bw * 0.5f, 0.0f);
        rr_renderer_quadratic_curve_to(r, cx - 1.5f, cy, tx, ty);
        rr_renderer_quadratic_curve_to(r, cx + 1.5f, cy, bw * 0.5f, 0.0f);
        rr_renderer_close_path(r);

        rr_renderer_set_fill(r, fill_col);
        rr_renderer_set_stroke(r, border_col);
        rr_renderer_set_line_width(r, 1.8f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Subtle blade tip highlight
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy);
        rr_renderer_line_to(r, tx, ty);
        rr_renderer_set_stroke(r, tip_col);
        rr_renderer_set_line_width(r, 1.2f);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Gnarled Spooky Dead Tree with Game Spiderweb on Wall ("cây khô có mạng nhện của render game đặt trên wall")
static void draw_hw_spooky_dead_tree(struct rr_renderer *r, float px, float py, float scale, float rot, uint32_t seed)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, scale);

    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Pass 1: Dark Outer Border Pass (tone-sur-tone wall contour)
    rr_renderer_set_stroke(r, COLOR_HW_WALL_BORDER);

    // Roots anchoring to wall
    rr_renderer_set_line_width(r, 14.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, 2.0f);
    rr_renderer_quadratic_curve_to(r, -8.0f, 8.0f, -18.0f, 15.0f);
    rr_renderer_move_to(r, 0.0f, 2.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, 10.0f, 2.0f, 20.0f);
    rr_renderer_move_to(r, 0.0f, 2.0f);
    rr_renderer_quadratic_curve_to(r, 8.0f, 8.0f, 20.0f, 14.0f);
    rr_renderer_stroke(r);

    // Trunk (Meaty 24px contour)
    rr_renderer_set_line_width(r, 24.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, 6.0f);
    rr_renderer_quadratic_curve_to(r, -4.0f, -6.0f, 0.0f, -18.0f);
    rr_renderer_stroke(r);

    // Main Branch 1 (Upper-Left)
    rr_renderer_set_line_width(r, 15.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -18.0f);
    rr_renderer_quadratic_curve_to(r, -14.0f, -28.0f, -28.0f, -42.0f);
    rr_renderer_stroke(r);

    // Twigs 1A and 1B
    rr_renderer_set_line_width(r, 8.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -28.0f, -42.0f);
    rr_renderer_quadratic_curve_to(r, -38.0f, -48.0f, -44.0f, -60.0f);
    rr_renderer_move_to(r, -28.0f, -42.0f);
    rr_renderer_quadratic_curve_to(r, -24.0f, -52.0f, -20.0f, -64.0f);
    rr_renderer_stroke(r);

    // Main Branch 2 (Upper-Right)
    rr_renderer_set_line_width(r, 15.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -18.0f);
    rr_renderer_quadratic_curve_to(r, 14.0f, -28.0f, 28.0f, -42.0f);
    rr_renderer_stroke(r);

    // Twigs 2A and 2B
    rr_renderer_set_line_width(r, 8.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 28.0f, -42.0f);
    rr_renderer_quadratic_curve_to(r, 24.0f, -52.0f, 18.0f, -64.0f);
    rr_renderer_move_to(r, 28.0f, -42.0f);
    rr_renderer_quadratic_curve_to(r, 38.0f, -48.0f, 46.0f, -58.0f);
    rr_renderer_stroke(r);

    // Side Branch 3 (Left)
    rr_renderer_set_line_width(r, 12.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -8.0f, -14.0f);
    rr_renderer_quadratic_curve_to(r, -26.0f, -16.0f, -40.0f, -12.0f);
    rr_renderer_stroke(r);

    // Twigs 3A and 3B
    rr_renderer_set_line_width(r, 7.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -40.0f, -12.0f);
    rr_renderer_quadratic_curve_to(r, -48.0f, -20.0f, -56.0f, -24.0f);
    rr_renderer_move_to(r, -40.0f, -12.0f);
    rr_renderer_quadratic_curve_to(r, -48.0f, -6.0f, -54.0f, 2.0f);
    rr_renderer_stroke(r);

    // Side Branch 4 (Right)
    rr_renderer_set_line_width(r, 12.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 8.0f, -14.0f);
    rr_renderer_quadratic_curve_to(r, 26.0f, -16.0f, 38.0f, -10.0f);
    rr_renderer_stroke(r);

    // Twigs 4A and 4B
    rr_renderer_set_line_width(r, 7.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 38.0f, -10.0f);
    rr_renderer_quadratic_curve_to(r, 46.0f, -18.0f, 54.0f, -22.0f);
    rr_renderer_move_to(r, 38.0f, -10.0f);
    rr_renderer_quadratic_curve_to(r, 46.0f, -4.0f, 52.0f, 4.0f);
    rr_renderer_stroke(r);

    // Pass 2: Inner Dark Wood Fill Pass
    rr_renderer_set_stroke(r, COLOR_HW_VINE_WOOD);

    // Roots inner
    rr_renderer_set_line_width(r, 8.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, 2.0f);
    rr_renderer_quadratic_curve_to(r, -8.0f, 8.0f, -18.0f, 15.0f);
    rr_renderer_move_to(r, 0.0f, 2.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, 10.0f, 2.0f, 20.0f);
    rr_renderer_move_to(r, 0.0f, 2.0f);
    rr_renderer_quadratic_curve_to(r, 8.0f, 8.0f, 20.0f, 14.0f);
    rr_renderer_stroke(r);

    // Trunk inner
    rr_renderer_set_line_width(r, 16.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, 6.0f);
    rr_renderer_quadratic_curve_to(r, -4.0f, -6.0f, 0.0f, -18.0f);
    rr_renderer_stroke(r);

    // Branch 1 inner
    rr_renderer_set_line_width(r, 9.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -18.0f);
    rr_renderer_quadratic_curve_to(r, -14.0f, -28.0f, -28.0f, -42.0f);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 4.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -28.0f, -42.0f);
    rr_renderer_quadratic_curve_to(r, -38.0f, -48.0f, -44.0f, -60.0f);
    rr_renderer_move_to(r, -28.0f, -42.0f);
    rr_renderer_quadratic_curve_to(r, -24.0f, -52.0f, -20.0f, -64.0f);
    rr_renderer_stroke(r);

    // Branch 2 inner
    rr_renderer_set_line_width(r, 9.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -18.0f);
    rr_renderer_quadratic_curve_to(r, 14.0f, -28.0f, 28.0f, -42.0f);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 4.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 28.0f, -42.0f);
    rr_renderer_quadratic_curve_to(r, 24.0f, -52.0f, 18.0f, -64.0f);
    rr_renderer_move_to(r, 28.0f, -42.0f);
    rr_renderer_quadratic_curve_to(r, 38.0f, -48.0f, 46.0f, -58.0f);
    rr_renderer_stroke(r);

    // Branch 3 inner
    rr_renderer_set_line_width(r, 7.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -8.0f, -14.0f);
    rr_renderer_quadratic_curve_to(r, -26.0f, -16.0f, -40.0f, -12.0f);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -40.0f, -12.0f);
    rr_renderer_quadratic_curve_to(r, -48.0f, -20.0f, -56.0f, -24.0f);
    rr_renderer_move_to(r, -40.0f, -12.0f);
    rr_renderer_quadratic_curve_to(r, -48.0f, -6.0f, -54.0f, 2.0f);
    rr_renderer_stroke(r);

    // Branch 4 inner
    rr_renderer_set_line_width(r, 7.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 8.0f, -14.0f);
    rr_renderer_quadratic_curve_to(r, 26.0f, -16.0f, 38.0f, -10.0f);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 38.0f, -10.0f);
    rr_renderer_quadratic_curve_to(r, 46.0f, -18.0f, 54.0f, -22.0f);
    rr_renderer_move_to(r, 38.0f, -10.0f);
    rr_renderer_quadratic_curve_to(r, 46.0f, -4.0f, 52.0f, 4.0f);
    rr_renderer_stroke(r);

    // -------------------------------------------------------------
    // GAME SPIDERWEB ("mạng nhện của render game") SPANNING BRANCHES
    // -------------------------------------------------------------
    // Fine spun silk strands anchoring web to tree twigs
    rr_renderer_set_stroke(r, 0xc0ffffff);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -28.0f, -42.0f);
    rr_renderer_line_to(r, -14.0f, -52.0f);
    rr_renderer_move_to(r, 28.0f, -42.0f);
    rr_renderer_line_to(r, 14.0f, -52.0f);
    rr_renderer_move_to(r, -20.0f, -64.0f);
    rr_renderer_line_to(r, -4.0f, -58.0f);
    rr_renderer_move_to(r, 18.0f, -64.0f);
    rr_renderer_line_to(r, 4.0f, -58.0f);
    rr_renderer_stroke(r);

    // Main Game Spiderweb spanning between upper Branch 1 and Branch 2
    {
        struct rr_renderer_context_state web_st;
        rr_renderer_context_state_init(r, &web_st);
        rr_renderer_translate(r, 0.0f, -45.0f);
        rr_renderer_rotate(r, 0.22f);
        rr_renderer_scale(r, 0.70f);
        rr_renderer_set_global_alpha(r, 0.88f);
        rr_renderer_draw_web(r);
        rr_renderer_context_state_free(r, &web_st);
    }

    // Optional second cobweb in side branch fork
    if ((seed & 1) != 0)
    {
        struct rr_renderer_context_state web2_st;
        rr_renderer_context_state_init(r, &web2_st);
        rr_renderer_translate(r, -34.0f, -19.0f);
        rr_renderer_rotate(r, -0.35f);
        rr_renderer_scale(r, 0.48f);
        rr_renderer_set_global_alpha(r, 0.78f);
        rr_renderer_draw_web(r);
        rr_renderer_context_state_free(r, &web2_st);
    }

    // Dangling neon spider from Twig 2B
    {
        float sx = 46.0f;
        float sy = -58.0f;
        float silk_len = 22.0f;

        // Silk thread
        rr_renderer_set_stroke(r, 0xa5ffffff);
        rr_renderer_set_line_width(r, 1.4f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, sx, sy);
        rr_renderer_line_to(r, sx, sy + silk_len);
        rr_renderer_stroke(r);

        // Neon spider
        uint32_t sp_col = ((seed & 2) == 0) ? COLOR_HW_NEON_MAGENTA : COLOR_HW_NEON_CYAN;
        float sp_y = sy + silk_len;

        // Spider body
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, sx, sp_y, 3.8f, 4.6f);
        rr_renderer_set_fill(r, sp_col);
        rr_renderer_set_stroke(r, 0xff160e22);
        rr_renderer_set_line_width(r, 1.4f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Spider legs (4 pairs of tiny bent legs)
        rr_renderer_set_stroke(r, 0xff160e22);
        rr_renderer_set_line_width(r, 1.1f);
        for (int side = -1; side <= 1; side += 2)
        {
            float sdir = (float)side;
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, sx + sdir * 2.5f, sp_y - 2.0f);
            rr_renderer_line_to(r, sx + sdir * 5.5f, sp_y - 4.5f);
            rr_renderer_line_to(r, sx + sdir * 7.0f, sp_y - 1.5f);

            rr_renderer_move_to(r, sx + sdir * 3.0f, sp_y);
            rr_renderer_line_to(r, sx + sdir * 7.0f, sp_y);
            rr_renderer_line_to(r, sx + sdir * 8.0f, sp_y + 2.5f);

            rr_renderer_move_to(r, sx + sdir * 2.5f, sp_y + 2.0f);
            rr_renderer_line_to(r, sx + sdir * 5.5f, sp_y + 4.5f);
            rr_renderer_line_to(r, sx + sdir * 7.0f, sp_y + 7.0f);
            rr_renderer_stroke(r);
        }
    }

    rr_renderer_context_state_free(r, &st);
}

// Ancient Skeletal Remains half-buried in mire (No Drop Shadow)
static void draw_hw_buried_bone(struct rr_renderer *r, float px, float py, float scale, float rot, uint8_t type)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, scale);

    if (type == 0)
    {
        // Ancient Bone Femur
        rr_renderer_set_fill(r, COLOR_HW_BONE_FILL);
        rr_renderer_set_stroke(r, 0xff9c9284);
        rr_renderer_set_line_width(r, 2.0f);

        // Left double head
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, -15.0f, -3.0f, 4.2f);
        rr_renderer_arc(r, -15.0f, 3.0f, 4.2f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Right double head
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 15.0f, -3.0f, 4.2f);
        rr_renderer_arc(r, 15.0f, 3.0f, 4.2f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Shaft
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -14.0f, -2.5f);
        rr_renderer_quadratic_curve_to(r, 0.0f, -1.5f, 14.0f, -2.5f);
        rr_renderer_line_to(r, 14.0f, 2.5f);
        rr_renderer_quadratic_curve_to(r, 0.0f, 1.5f, -14.0f, 2.5f);
        rr_renderer_close_path(r);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);
    }
    else
    {
        // Ancient Skull with dark eye sockets
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 0.0f, -2.0f, 14.0f, 11.0f);
        rr_renderer_move_to(r, -7.0f, 4.0f);
        rr_renderer_line_to(r, 7.0f, 4.0f);
        rr_renderer_line_to(r, 5.0f, 10.0f);
        rr_renderer_line_to(r, -5.0f, 10.0f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, COLOR_HW_BONE_FILL);
        rr_renderer_set_stroke(r, 0xff9c9284);
        rr_renderer_set_line_width(r, 2.2f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Dark hollow eye sockets
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, -5.0f, -1.0f, 3.2f, 4.0f);
        rr_renderer_ellipse(r, 5.0f, -1.0f, 3.2f, 4.0f);
        rr_renderer_set_fill(r, 0xff140b1e);
        rr_renderer_fill(r);

        // Nasal cavity
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0.0f, 1.0f);
        rr_renderer_line_to(r, -1.5f, 4.0f);
        rr_renderer_line_to(r, 1.5f, 4.0f);
        rr_renderer_close_path(r);
        rr_renderer_fill(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Autumn Decayed Foliage & Dried Maple Leaves
static void draw_hw_autumn_leaf_cluster(struct rr_renderer *r, float px, float py, uint32_t seed)
{
    for (int i = 0; i < 3; ++i)
    {
        float ox = ((i == 0) ? -9.0f : ((i == 1) ? 11.0f : 1.0f));
        float oy = ((i == 0) ? 6.0f : ((i == 1) ? -4.0f : 8.0f));
        float rot = ((float)((seed >> (i * 6)) & 0x1f) / 31.0f) * 6.28f;
        uint32_t col = (i == 0) ? COLOR_HW_LEAF_RED : ((i == 1) ? COLOR_HW_LEAF_AMBER : 0xff803010);
        uint32_t border = (i == 0) ? 0xff541408 : ((i == 1) ? 0xff702b00 : 0xff471806);

        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(r, &st);
        rr_renderer_translate(r, px + ox, py + oy);
        rr_renderer_rotate(r, rot);

        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 0.0f, 0.0f, 8.5f, 4.2f);
        rr_renderer_set_fill(r, col);
        rr_renderer_set_stroke(r, border);
        rr_renderer_set_line_width(r, 1.6f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Center leaf vein
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -6.5f, 0.0f);
        rr_renderer_line_to(r, 6.5f, 0.0f);
        rr_renderer_set_stroke(r, border);
        rr_renderer_set_line_width(r, 1.0f);
        rr_renderer_stroke(r);

        rr_renderer_context_state_free(r, &st);
    }
}

// Bioluminescent Supernatural Mushrooms
static void draw_hw_bioluminescent_fungi(struct rr_renderer *r, float px, float py, uint32_t seed)
{
    uint32_t cap_col = ((seed & 1) == 0) ? COLOR_HW_MUSHROOM_CAP : COLOR_HW_RUNE_PURPLE;
    uint32_t glow_col = ((seed & 1) == 0) ? COLOR_HW_MUSHROOM_GLOW : 0x25c054e0;

    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);

    // Ethereal Glow Aura
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0.0f, -2.0f, 22.0f);
    rr_renderer_set_fill(r, glow_col);
    rr_renderer_fill(r);

    // 2 Mushroom stalks and glowing caps
    for (int k = 0; k < 2; ++k)
    {
        float mx = (k == 0) ? -5.0f : 6.0f;
        float my = (k == 0) ? 0.0f : 3.0f;
        float cap_r = (k == 0) ? 7.0f : 5.5f;

        // Curved stem
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, mx, my + 8.0f);
        rr_renderer_quadratic_curve_to(r, mx - 2.0f, my + 2.0f, mx, my - 2.0f);
        rr_renderer_set_stroke(r, 0xffa8edea);
        rr_renderer_set_line_width(r, 2.4f);
        rr_renderer_stroke(r);

        // Bell-shaped mushroom cap
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, mx, my - 2.0f, cap_r);
        rr_renderer_set_fill(r, cap_col);
        rr_renderer_set_stroke(r, 0xffffffff);
        rr_renderer_set_line_width(r, 1.2f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Organic Mire Puddle reflecting spooky moonlight
static void draw_hw_murky_puddle(struct rr_renderer *r, float cx, float cy, float radius, uint32_t seed)
{
    float ph1 = (float)(seed & 0xff) / 255.0f * 6.28f;
    float ph2 = (float)((seed >> 8) & 0xff) / 255.0f * 6.28f;

    rr_renderer_begin_path(r);
    int steps = 12;
    for (int i = 0; i < steps; ++i)
    {
        float th = (float)i / (float)steps * (2.0f * M_PI);
        float pert = 1.0f + 0.22f * sinf(2.0f * th + ph1) + 0.15f * cosf(3.0f * th + ph2);
        float px = cx + cosf(th) * (radius * pert);
        float py = cy + sinf(th) * (radius * pert * 0.65f);
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0x45120c1c);
    rr_renderer_set_stroke(r, 0x2838d9a9);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
}

// -------------------------------------------------------------
// HALLOWEEN CANDY & BUCKET PUMPKIN PROPS (PETAL CANDYH STYLED - NO SHADOWS)
// -------------------------------------------------------------

// Sweet Candy Corn (Tam giác 3 tầng màu trắng - cam - vàng, No Drop Shadow)
static void draw_hw_candy_corn(struct rr_renderer *r, float px, float py, float scale, float rot)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, scale);

    // Orange Middle Body (and overall candy corn contour base)
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -16.0f);
    rr_renderer_bezier_curve_to(r, 6.0f, -7.0f, 14.0f, 6.0f, 12.0f, 12.0f);
    rr_renderer_bezier_curve_to(r, 10.0f, 16.0f, -10.0f, 16.0f, -12.0f, 12.0f);
    rr_renderer_bezier_curve_to(r, -14.0f, 6.0f, -6.0f, -7.0f, 0.0f, -16.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, COLOR_HW_CANDY_ORANGE);
    rr_renderer_fill(r);

    // White Tip
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -16.0f);
    rr_renderer_bezier_curve_to(r, 4.0f, -11.0f, 7.0f, -7.0f, 8.0f, -5.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, -3.0f, -8.0f, -5.0f);
    rr_renderer_bezier_curve_to(r, -7.0f, -7.0f, -4.0f, -11.0f, 0.0f, -16.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xfffff8eb);
    rr_renderer_set_stroke(r, COLOR_HW_GLOW_ORANGE_DARK);
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Yellow Bottom Base
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -10.5f, 5.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, 7.0f, 10.5f, 5.0f);
    rr_renderer_bezier_curve_to(r, 12.0f, 8.5f, 12.0f, 12.0f, 12.0f, 12.0f);
    rr_renderer_bezier_curve_to(r, 10.0f, 16.0f, -10.0f, 16.0f, -12.0f, 12.0f);
    rr_renderer_bezier_curve_to(r, -12.0f, 12.0f, -12.0f, 8.5f, -10.5f, 5.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, COLOR_HW_CANDY_YELLOW);
    rr_renderer_set_stroke(r, COLOR_HW_GLOW_ORANGE_DARK);
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Outer tone-sur-tone border
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -16.0f);
    rr_renderer_bezier_curve_to(r, 6.0f, -7.0f, 14.0f, 6.0f, 12.0f, 12.0f);
    rr_renderer_bezier_curve_to(r, 10.0f, 16.0f, -10.0f, 16.0f, -12.0f, 12.0f);
    rr_renderer_bezier_curve_to(r, -14.0f, 6.0f, -6.0f, -7.0f, 0.0f, -16.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_stroke(r, COLOR_HW_GLOW_ORANGE_DARK);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

// Sweet Wrapped Candy (Kẹo bọc giấy xoắn 2 đầu có sọc neon trang trí, No Drop Shadow)
static void draw_hw_wrapped_candy(struct rr_renderer *r, float px, float py, float scale, float rot,
                                  uint32_t fill_col, uint32_t wrap_col, uint32_t stripe_col)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, scale);

    // 2 Twisted wrapper wings
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, dir * 9.0f, 0.0f);
        rr_renderer_line_to(r, dir * 20.0f, -8.0f);
        rr_renderer_quadratic_curve_to(r, dir * 23.0f, 0.0f, dir * 20.0f, 8.0f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, wrap_col);
        rr_renderer_set_stroke(r, 0xff160e22);
        rr_renderer_set_line_width(r, 2.2f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);

        // Wrapper twist rib
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, dir * 11.0f, 0.0f);
        rr_renderer_line_to(r, dir * 18.0f, 0.0f);
        rr_renderer_set_stroke(r, 0xff160e22);
        rr_renderer_set_line_width(r, 1.4f);
        rr_renderer_stroke(r);
    }

    // Oval Candy Body
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 12.5f, 9.0f);
    rr_renderer_set_fill(r, fill_col);
    rr_renderer_fill(r);

    // Diagonal stripes on candy body
    rr_renderer_set_stroke(r, stripe_col);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_line_cap(r, 1);
    for (int s = -4; s <= 4; s += 8)
    {
        float sx = (float)s;
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, sx - 2.0f, -6.0f);
        rr_renderer_quadratic_curve_to(r, sx + 2.0f, 0.0f, sx - 2.0f, 6.0f);
        rr_renderer_stroke(r);
    }

    // Contour border
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 12.5f, 9.0f);
    rr_renderer_set_stroke(r, 0xff160e22);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

// Sweet Swirl Lollipop (Kẹo mút tròn xoắn ốc có nơ bướm, No Drop Shadow)
static void draw_hw_swirl_lollipop(struct rr_renderer *r, float px, float py, float scale, float rot,
                                   uint32_t base_col, uint32_t swirl_col)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, scale);

    // White Stick
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, 2.0f);
    rr_renderer_line_to(r, 0.0f, 20.0f);
    rr_renderer_set_stroke(r, 0xfffffdf7);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_stroke(r);

    // Round swirl head
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0.0f, -8.0f, 12.0f);
    rr_renderer_set_fill(r, base_col);
    rr_renderer_set_stroke(r, 0xff160e22);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Spiral swirl pattern
    rr_renderer_begin_path(r);
    rr_renderer_set_stroke(r, swirl_col);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_line_cap(r, 1);
    for (int step = 0; step < 16; ++step)
    {
        float angle = (float)step * 0.42f;
        float rad = 1.0f + 0.55f * (float)step;
        float sx = cosf(angle) * rad;
        float sy = -8.0f + sinf(angle) * rad;
        if (step == 0) rr_renderer_move_to(r, sx, sy);
        else rr_renderer_line_to(r, sx, sy);
    }
    rr_renderer_stroke(r);

    // Ribbon bow at stick neck
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0.0f, 3.5f);
        rr_renderer_line_to(r, dir * 6.5f, 1.5f);
        rr_renderer_line_to(r, dir * 5.5f, 6.5f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, COLOR_HW_NEON_MAGENTA);
        rr_renderer_set_stroke(r, 0xff160e22);
        rr_renderer_set_line_width(r, 1.4f);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Scattered Halloween Candy Cluster (Cụm kẹo vương vãi trên nền đất hoặc vách đá)
static void draw_hw_candy_scatter(struct rr_renderer *r, float px, float py, uint32_t seed)
{
    // 1. Candy Corn
    float rot1 = ((float)(seed & 0x1f) / 31.0f) * 6.28f;
    draw_hw_candy_corn(r, px - 10.0f, py - 4.0f, 0.85f, rot1);

    // 2. Wrapped Candy (Neon Magenta / Electric Violet)
    float rot2 = ((float)((seed >> 6) & 0x1f) / 31.0f) * 6.28f;
    uint32_t col_body = ((seed & 1) == 0) ? COLOR_HW_NEON_MAGENTA : COLOR_HW_CANDY_ORANGE;
    uint32_t col_wrap = ((seed & 1) == 0) ? COLOR_HW_NEON_VIOLET : COLOR_HW_CANDY_YELLOW;
    draw_hw_wrapped_candy(r, px + 9.0f, py + 5.0f, 0.88f, rot2, col_body, col_wrap, 0xfffffdf7);

    // 3. Swirl Lollipop (optional bonus candy)
    if (((seed >> 12) & 1) != 0)
    {
        float rot3 = ((float)((seed >> 14) & 0x1f) / 31.0f) * 6.28f;
        draw_hw_swirl_lollipop(r, px + 2.0f, py - 11.0f, 0.72f, rot3, COLOR_HW_NEON_CYAN, COLOR_HW_CANDY_YELLOW);
    }
}

// Official Mob 59 Pumpkin Candy Bucket Render Wrapper for Props & Decor (No Drop Shadow)
static void draw_hw_mob_pumpkin_bucket(struct rr_renderer *r, float px, float py, float scale, float rot, uint8_t variant)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, px, py);
    rr_renderer_rotate(r, rot);

    // Official Mob 59 model radius is ~80px, scale down by 0.26 to match decor prop size
    rr_renderer_scale(r, scale * 0.26f);
    rr_pumpkin_candy_bucket_draw(r, 0.0f, (variant % 2) + 1);

    rr_renderer_context_state_free(r, &st);
}

static inline void draw_hw_pumpkin_candy_bucket(struct rr_renderer *r, float px, float py, float scale, float rot, uint8_t variant)
{
    draw_hw_mob_pumpkin_bucket(r, px, py, scale * 1.35f, rot, variant);
}

// -------------------------------------------------------------
// HALLOWEEN SPOOKY BACKGROUND MAIN RENDERER
// -------------------------------------------------------------
void render_halloween_spooky_background(struct rr_renderer *r,
                                        double leftX, double topY,
                                        double rightX, double bottomY,
                                        uint8_t detail_level,
                                        uint8_t hide_decor,
                                        uint8_t hide_background)
{
    float w = (float)(rightX - leftX);
    float h = (float)(bottomY - topY);
    if (w <= 0.0f || h <= 0.0f) return;

    // 1. BASE GROUND FILL - MUST ALWAYS DRAW FIRST!
    // Triệt tiêu hoàn toàn lỗi nền trắng khi hide_background = 1!
    rr_renderer_set_fill(r, COLOR_HW_GROUND_BASE);
    rr_renderer_fill_rect(r, (float)leftX - 4.0f, (float)topY - 4.0f, w + 8.0f, h + 8.0f);

    // Nếu người chơi bật Hide Background: Chỉ giữ lại nền phẳng sẫm tối giản mượt mà
    if (hide_background)
        return;

    uint8_t lvl = detail_level;
    if (lvl < 1) lvl = 1;
    if (lvl > 4) lvl = 4;

    // 2. Continuous Wavy Eerie Bog Strata & Supernatural Mist Ribbons
    const float SEDIMENT_PERIOD = 920.0f;
    const float SEDIMENT_THICKNESS = 340.0f;
    const float SLANT = 0.23f;

    float X_STEP = (w > 6000.0f) ? 360.0f : ((w > 3000.0f) ? 240.0f : 120.0f);
    if (lvl <= 1) X_STEP *= 1.5f;

    int32_t k_start = (int32_t)floor((topY - SLANT * rightX - 280.0) / SEDIMENT_PERIOD) - 1;
    int32_t k_end   = (int32_t)ceil((bottomY - SLANT * leftX + 280.0) / SEDIMENT_PERIOD) + 1;

    float x_start = floorf(((float)leftX - 120.0f) / X_STEP) * X_STEP;
    float x_end   = ceilf(((float)rightX + 120.0f) / X_STEP) * X_STEP;
    int count = (int)ceilf((x_end - x_start) / X_STEP) + 1;
    if (count > 128) count = 128;

    for (int32_t k = k_start; k <= k_end; ++k)
    {
        float base_y = (float)k * SEDIMENT_PERIOD;

        // Xen kẽ 3 tầng địa chất đầm lầy: Bùn đen, thảm đất mục, và sương tím
        uint32_t fill_color;
        int m = (k % 3 + 3) % 3;
        if (m == 0) fill_color = COLOR_HW_GROUND_MUD;
        else if (m == 1) fill_color = COLOR_HW_GROUND_PEAT;
        else fill_color = 0xff251a36;

        rr_renderer_set_fill(r, fill_color);
        rr_renderer_begin_path(r);

        for (int i = 0; i < count; ++i)
        {
            float x = x_start + (float)i * X_STEP;
            float crest = base_y + SLANT * x +
                          110.0f * sinf(x * 0.0014f + (float)k * 2.1f) +
                          40.0f * cosf(x * 0.0029f + (float)k * 0.9f);
            if (i == 0) rr_renderer_move_to(r, x, crest);
            else rr_renderer_line_to(r, x, crest);
        }

        for (int i = count - 1; i >= 0; --i)
        {
            float x = x_start + (float)i * X_STEP;
            float crest = base_y + SLANT * x +
                          110.0f * sinf(x * 0.0014f + (float)k * 2.1f) +
                          40.0f * cosf(x * 0.0029f + (float)k * 0.9f);
            rr_renderer_line_to(r, x, crest + SEDIMENT_THICKNESS);
        }

        rr_renderer_close_path(r);
        rr_renderer_fill(r);
    }

    // 3. Eerie Low-lying Mist Ribbons & Spectral Caustics (Cấp 2+)
    if (lvl >= 2)
    {
        rr_renderer_set_stroke(r, COLOR_HW_GROUND_MOONLIGHT);
        rr_renderer_set_line_width(r, 26.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);

        for (int32_t k = k_start; k <= k_end; k += 2)
        {
            float base_y = (float)k * SEDIMENT_PERIOD + 180.0f;
            rr_renderer_begin_path(r);
            for (int i = 0; i < count; ++i)
            {
                float x = x_start + (float)i * X_STEP;
                float cy = base_y + SLANT * x +
                           80.0f * sinf(x * 0.0020f + (float)k * 1.5f) +
                           30.0f * cosf(x * 0.0038f);
                if (i == 0) rr_renderer_move_to(r, x, cy);
                else rr_renderer_line_to(r, x, cy);
            }
            rr_renderer_stroke(r);
        }

        // Spectral Cyan Will-o'-the-Wisp ribbon
        rr_renderer_set_stroke(r, COLOR_HW_GROUND_CAUSTIC);
        rr_renderer_set_line_width(r, 18.0f);
        for (int32_t k = k_start + 1; k <= k_end; k += 3)
        {
            float base_y = (float)k * SEDIMENT_PERIOD + 340.0f;
            rr_renderer_begin_path(r);
            for (int i = 0; i < count; ++i)
            {
                float x = x_start + (float)i * X_STEP;
                float cy = base_y + SLANT * x +
                           95.0f * sinf(x * 0.0017f + (float)k * 2.4f) +
                           25.0f * cosf(x * 0.0045f);
                if (i == 0) rr_renderer_move_to(r, x, cy);
                else rr_renderer_line_to(r, x, cy);
            }
            rr_renderer_stroke(r);
        }
    }

    if (hide_decor) return;

    // 4. Ground Scatter Props (Lưới bất đối xứng ngẫu nhiên theo ô)
    const float CELL = 440.0f;
    int32_t cx0 = (int32_t)floor(leftX / CELL) - 1;
    int32_t cy0 = (int32_t)floor(topY / CELL) - 1;
    int32_t cx1 = (int32_t)ceil(rightX / CELL) + 1;
    int32_t cy1 = (int32_t)ceil(bottomY / CELL) + 1;

    for (int32_t cy = cy0; cy <= cy1; ++cy)
    {
        for (int32_t cx = cx0; cx <= cx1; ++cx)
        {
            uint32_t h = hash_cell(cx, cy, 149);
            float px = (cx + 0.15f + 0.70f * ((h & 0xff) / 255.0f)) * CELL;
            float py = (cy + 0.15f + 0.70f * (((h >> 8) & 0xff) / 255.0f)) * CELL;

            uint8_t type = (h >> 16) % 8;
            if (type == 0)
            {
                // Glowing Jack-o'-Lantern on ground (Official Mob 51 Pumpkin)
                float scale = 0.85f + 0.20f * (((h >> 20) & 0xf) / 15.0f);
                float rot = (((h >> 24) & 0x7) - 3) * 0.07f;
                draw_hw_mob_pumpkin(r, px, py, scale, rot, h % 8);
            }
            else if (type == 1)
            {
                // Halloween Pumpkin Candy Bucket (Official Mob 59 Pumpkin Candy Bucket)
                float scale = 0.85f + 0.20f * (((h >> 20) & 0x7) / 7.0f);
                float rot = (((h >> 24) & 0x7) - 3) * 0.08f;
                uint8_t bucket_var = ((h >> 28) & 1);
                draw_hw_mob_pumpkin_bucket(r, px, py, scale, rot, bucket_var);
            }
            else if (type == 2)
            {
                // Scattered Candy Petal Cluster (Candy Corn, Wrapped Candy, Lollipop)
                draw_hw_candy_scatter(r, px, py, h);
            }
            else if (type == 3)
            {
                // Eerie Spooky Grass Tufts on mire ground (Replaces tombstone)
                float scale = 0.85f + 0.25f * (((h >> 20) & 0x7) / 7.0f);
                float rot = (((h >> 24) & 0x7) - 3) * 0.09f;
                draw_hw_spooky_grass_tuft(r, px, py, scale, rot, h);
            }
            else if (type == 4)
            {
                // Ancient Buried Bones & Skulls
                float scale = 0.85f + 0.20f * (((h >> 20) & 0x7) / 7.0f);
                float rot = ((float)((h >> 24) & 0xff) / 255.0f) * 6.28f;
                uint8_t bone_type = ((h >> 28) & 1);
                draw_hw_buried_bone(r, px, py, scale, rot, bone_type);
            }
            else if (type == 5)
            {
                // Autumn Decayed Foliage cluster with candy
                draw_hw_autumn_leaf_cluster(r, px, py, h);
                if ((h & 1) != 0)
                {
                    draw_hw_candy_corn(r, px + 8.0f, py - 6.0f, 0.75f, 0.4f);
                }
            }
            else if (type == 6)
            {
                // Bioluminescent Supernatural Fungi
                draw_hw_bioluminescent_fungi(r, px, py, h);
            }
            else
            {
                // Murky Mire Puddle reflecting moonlight
                float rad = 28.0f + 14.0f * (((h >> 20) & 0x7) / 7.0f);
                draw_hw_murky_puddle(r, px, py, rad, h);
            }

            // Natural Spooky Grass tufts growing abundantly across the mire ("cỏ trên background")
            if ((h % 3) == 0 && type != 3)
            {
                float gx = px + (((h >> 12) & 1) ? 36.0f : -36.0f);
                float gy = py + (((h >> 14) & 1) ? 28.0f : -28.0f);
                float gscale = 0.75f + 0.20f * (((h >> 9) & 7) / 7.0f);
                float grot = (((h >> 7) & 7) - 3) * 0.12f;
                draw_hw_spooky_grass_tuft(r, gx, gy, gscale, grot, h ^ 0x9371);
            }
        }
    }
}

// =========================================================================
// SECTION 2: HALLOWEEN CRYPT & WALL MULTI-LAYER DETAILS
// =========================================================================

// Weathered Organic Crypt Stone Slab (Quy tắc 2 của skill)
static void draw_hw_weathered_crypt_slab(struct rr_renderer *r, float cx, float cy,
                                         float rx, float ry, float angle,
                                         float ph1, float ph2)
{
    float cos_a = cosf(angle);
    float sin_a = sinf(angle);
    int STEPS = 8;
    float step_ang = (2.0f * M_PI) / (float)STEPS;

    // Cast Shadow
    rr_renderer_set_fill(r, COLOR_HW_WALL_PLATE_SHADOW);
    rr_renderer_begin_path(r);
    for (int i = 0; i < STEPS; ++i)
    {
        float th = (float)i * step_ang;
        float pert = 1.0f + 0.24f * sinf(2.0f * th + ph1) + 0.14f * cosf(3.0f * th + ph2);
        float lx = cosf(th) * (rx * pert);
        float ly = sinf(th) * (ry * pert);
        float px = cx + lx * cos_a - ly * sin_a;
        float py = (cy + 5.0f) + lx * sin_a + ly * cos_a;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_fill(r);

    // Weathered Slab Body with tone-sur-tone border
    rr_renderer_set_fill(r, COLOR_HW_WALL_PLATE_FILL);
    rr_renderer_set_stroke(r, COLOR_HW_WALL_PLATE_BORDER);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    for (int i = 0; i < STEPS; ++i)
    {
        float th = (float)i * step_ang;
        float pert = 1.0f + 0.24f * sinf(2.0f * th + ph1) + 0.14f * cosf(3.0f * th + ph2);
        float lx = cosf(th) * (rx * pert);
        float ly = sinf(th) * (ry * pert);
        float px = cx + lx * cos_a - ly * sin_a;
        float py = cy + lx * sin_a + ly * cos_a;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Crystal rune fissure highlight across slab
    rr_renderer_set_stroke(r, COLOR_HW_WALL_HIGHLIGHT);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_begin_path(r);
    float h0x = cx - rx * 0.50f * cos_a;
    float h0y = cy - rx * 0.50f * sin_a;
    float h1x = cx + rx * 0.10f * cos_a - ry * 0.20f * sin_a;
    float h1y = cy + rx * 0.10f * sin_a + ry * 0.20f * cos_a;
    float h2x = cx + rx * 0.50f * cos_a;
    float h2y = cy + rx * 0.50f * sin_a;
    rr_renderer_move_to(r, h0x, h0y);
    rr_renderer_line_to(r, h1x, h1y);
    rr_renderer_line_to(r, h2x, h2y);
    rr_renderer_stroke(r);
}

// Glowing Arcane / Occult Rune engraved into crypt wall
static void draw_hw_embedded_rune(struct rr_renderer *r, float cx, float cy, float scale, uint8_t rune_id, uint32_t glow_col)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_scale(r, scale);

    // Soft Rune Glow
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0.0f, 0.0f, 16.0f);
    rr_renderer_set_fill(r, (glow_col & 0x00ffffff) | 0x22000000);
    rr_renderer_fill(r);

    rr_renderer_set_stroke(r, glow_col);
    rr_renderer_set_line_width(r, 2.8f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    if (rune_id == 0)
    {
        // Occult Eye of Providence Rune
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0.0f, -12.0f);
        rr_renderer_line_to(r, 12.0f, 8.0f);
        rr_renderer_line_to(r, -12.0f, 8.0f);
        rr_renderer_close_path(r);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 0.0f, 0.0f, 3.2f);
        rr_renderer_set_fill(r, glow_col);
        rr_renderer_fill(r);
    }
    else if (rune_id == 1)
    {
        // Elder Thurisaz Rune (ᚦ)
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -6.0f, -12.0f);
        rr_renderer_line_to(r, -6.0f, 12.0f);
        rr_renderer_move_to(r, -6.0f, -6.0f);
        rr_renderer_line_to(r, 6.0f, 0.0f);
        rr_renderer_line_to(r, -6.0f, 6.0f);
        rr_renderer_stroke(r);
    }
    else
    {
        // Algiz Protection Rune (ᛉ)
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0.0f, -12.0f);
        rr_renderer_line_to(r, 0.0f, 12.0f);
        rr_renderer_move_to(r, -9.0f, -7.0f);
        rr_renderer_line_to(r, 0.0f, 0.0f);
        rr_renderer_line_to(r, 9.0f, -7.0f);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// Multi-Tier Geological Strata & Crypt Details across wall cells
static void draw_hw_wall_strata(struct rr_renderer *r, int32_t nx, int32_t ny, float G,
                                bool left_floor, bool right_floor, bool top_floor, bool bottom_floor,
                                uint8_t detail_level)
{
    float bx = (float)nx * G;
    float by = (float)ny * G;
    float x_start = bx + (left_floor ? 24.0f : 0.0f);
    float x_end   = bx + G - (right_floor ? 24.0f : 0.0f);
    if (x_end <= x_start) return;

    uint32_t seed = hash_cell(nx, ny, 313);

    // 1. Layer 1: Ancient Runic Obsidian Vein (Dải đá ma thuật sẫm tím)
    float y_base1 = by + G * 0.26f;
    if (!top_floor || y_base1 > by + 34.0f)
    {
        rr_renderer_set_stroke(r, COLOR_HW_WALL_STRATA_RUNIC);
        rr_renderer_set_line_width(r, 4.6f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_begin_path(r);
        int steps = 12;
        for (int k = 0; k <= steps; ++k)
        {
            float t = (float)k / (float)steps;
            float px = x_start + t * (x_end - x_start);
            float wave = 7.5f * sinf(px * 0.014f + (float)ny * 1.6f) +
                         3.5f * cosf(px * 0.030f);
            float py = y_base1 + wave;
            if (k == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    // 2. Layer 2: Weathered Calcified Mortar Layer (Lớp vữa hầm mộ cổ sáng màu)
    float y_base2 = by + G * 0.50f;
    rr_renderer_set_stroke(r, COLOR_HW_WALL_STRATA_MORTAR);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_begin_path(r);
    for (int k = 0; k <= 12; ++k)
    {
        float t = (float)k / 12.0f;
        float px = x_start + t * (x_end - x_start);
        float wave = 6.5f * sinf(px * 0.019f + 1.4f + (float)ny * 2.2f) +
                     2.5f * cosf(px * 0.038f);
        float py = y_base2 + wave;
        if (k == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_stroke(r);

    // 3. Layer 3: Deep Abyssal Cleavage Seam (Vỉa nứt huyền bí sẫm sâu)
    float y_base3 = by + G * 0.74f;
    if (!bottom_floor || y_base3 < by + G - 34.0f)
    {
        rr_renderer_set_stroke(r, COLOR_HW_WALL_STRATA_ABYSS);
        rr_renderer_set_line_width(r, 4.5f);
        rr_renderer_begin_path(r);
        for (int k = 0; k <= 12; ++k)
        {
            float t = (float)k / 12.0f;
            float px = x_start + t * (x_end - x_start);
            float wave = 8.0f * sinf(px * 0.013f + 2.6f + (float)ny * 1.1f) +
                         3.5f * cosf(px * 0.027f);
            float py = y_base3 + wave;
            if (k == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_stroke(r);
    }

    // 4. Vertical Jagged Wall Fractures (Khe nứt vách đá lăng mộ)
    rr_renderer_set_stroke(r, COLOR_HW_WALL_CRACK);
    rr_renderer_set_line_width(r, 2.2f);
    int num_cracks = 3;
    for (int i = 0; i < num_cracks; ++i)
    {
        float cx = x_start + (x_end - x_start) * ((float)(i + 1) / (float)(num_cracks + 1));
        float cy0 = by + 22.0f + ((seed >> (i * 7)) & 15) * 4.0f;
        float cy1 = cy0 + 65.0f + ((seed >> (i * 7 + 4)) & 15) * 4.0f;
        if (cy1 > by + G - 22.0f) cy1 = by + G - 22.0f;

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, cx, cy0);
        rr_renderer_line_to(r, cx + 5.0f, cy0 + (cy1 - cy0) * 0.5f);
        rr_renderer_line_to(r, cx - 3.0f, cy1);
        rr_renderer_stroke(r);
    }

    // 5. Weathered Organic Crypt Slab (Quy tắc 2: Khối đá phong hóa méo mó)
    float slab_cx = bx + G * 0.40f + ((seed >> 4) & 15) * (G * 0.015f);
    float slab_cy = by + G * 0.35f + ((seed >> 8) & 15) * (G * 0.015f);
    float rx = 44.0f + ((seed >> 12) & 7) * 4.0f;
    float ry = 28.0f + ((seed >> 15) & 7) * 3.0f;
    float ang = ((float)((seed >> 18) & 31) / 31.0f) * 0.6f - 0.3f;
    float ph1 = (float)((seed >> 21) & 15) * 0.4f;
    float ph2 = (float)((seed >> 25) & 15) * 0.4f;

    draw_hw_weathered_crypt_slab(r, slab_cx, slab_cy, rx, ry, ang, ph1, ph2);

    // 6. Occult Glowing Runes & Embedded Fossils (Cấp 3 trở lên)
    if (detail_level >= 3)
    {
        uint32_t roll = seed % 100;
        if (roll < 40)
        {
            // Glowing Rune
            float rx_pos = bx + G * 0.68f;
            float ry_pos = by + G * 0.62f;
            uint8_t rune_id = (seed >> 16) % 3;
            uint32_t glow_col = ((seed & 1) == 0) ? COLOR_HW_GLOW_ORANGE : COLOR_HW_RUNE_CYAN;
            draw_hw_embedded_rune(r, rx_pos, ry_pos, 1.0f, rune_id, glow_col);
        }
        else if (roll < 70)
        {
            // Embedded Skull / Bone fossil
            float fx = bx + G * 0.65f;
            float fy = by + G * 0.60f;
            float frot = ((float)(seed & 0xff) / 255.0f) * 6.28f;
            draw_hw_buried_bone(r, fx, fy, 0.95f, frot, (seed >> 8) & 1);
        }
    }
}

// Sharp Briar Thorn
static void draw_hw_thorn(struct rr_renderer *r, float px, float py,
                          float nx, float ny, float tx, float ty,
                          float t_len, float t_base)
{
    float tip_x = px + nx * t_len - tx * (t_len * 0.25f);
    float tip_y = py + ny * t_len - ty * (t_len * 0.25f);
    float b1_x = px - tx * t_base;
    float b1_y = py - ty * t_base;
    float b2_x = px + tx * t_base;
    float b2_y = py + ty * t_base;

    rr_renderer_set_fill(r, 0xff1e140d);
    rr_renderer_set_stroke(r, COLOR_HW_VINE_BORDER);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, b1_x, b1_y);
    rr_renderer_line_to(r, tip_x, tip_y);
    rr_renderer_line_to(r, b2_x, b2_y);
    rr_renderer_close_path(r);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
}

// Gnarled Briar Vines & Twisted Roots creeping over cliff edge
static void draw_hw_clifftop_briar_vine(struct rr_renderer *r, float x0, float y0,
                                       float nx, float ny, float len, uint32_t seed)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x0, y0);

    float tx = -ny;
    float ty = nx;

    float p0x = 0.0f;
    float p0y = 0.0f;
    float mid_wiggle = ((float)(seed & 7) - 3.0f) * 5.5f;
    float end_wiggle = ((float)((seed >> 4) & 7) - 3.0f) * 7.5f;

    float p1x = nx * (len * 0.45f) + tx * mid_wiggle;
    float p1y = ny * (len * 0.45f) + ty * mid_wiggle;
    float p2x = nx * len + tx * end_wiggle;
    float p2y = ny * len + ty * end_wiggle;

    // Vine Outer Border Pass (15px dark tone-sur-tone border)
    rr_renderer_set_stroke(r, COLOR_HW_VINE_BORDER);
    rr_renderer_set_line_width(r, 15.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p0x, p0y);
    rr_renderer_quadratic_curve_to(r, p1x, p1y, p2x, p2y);
    rr_renderer_stroke(r);

    // Vine Main Stem (To bản, mập mạp 10.5px)
    rr_renderer_set_stroke(r, COLOR_HW_VINE_WOOD);
    rr_renderer_set_line_width(r, 10.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p0x, p0y);
    rr_renderer_quadratic_curve_to(r, p1x, p1y, p2x, p2y);
    rr_renderer_stroke(r);

    // Add prominent thorns on the vine
    draw_hw_thorn(r, p1x, p1y, tx, ty, nx, ny, 12.0f, 4.5f);
    draw_hw_thorn(r, p1x, p1y, -tx, -ty, nx, ny, 12.0f, 4.5f);

    // Tip rounded bud
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, p2x, p2y, 6.0f);
    rr_renderer_set_fill(r, COLOR_HW_VINE_WOOD);
    rr_renderer_set_stroke(r, COLOR_HW_VINE_BORDER);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Orange maple leaf attached to vine tip
    struct rr_renderer_context_state leaf_st;
    rr_renderer_context_state_init(r, &leaf_st);
    rr_renderer_translate(r, p2x, p2y);
    rr_renderer_rotate(r, (float)(seed & 0xf) * 0.4f);
    rr_renderer_scale(r, 1.25f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 6.0f, 0.0f, 9.5f, 4.8f);
    rr_renderer_set_fill(r, COLOR_HW_LEAF_AMBER);
    rr_renderer_set_stroke(r, 0xff7a3000);
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);
    rr_renderer_context_state_free(r, &leaf_st);

    rr_renderer_context_state_free(r, &st);
}

// Glowing Neon Candy Vine (Dây leo phát sáng viền neon rực rỡ đính kẹo ngọt bám vách đá)
static void draw_hw_neon_candy_vine(struct rr_renderer *r, float x0, float y0,
                                    float nx, float ny, float len, uint32_t seed)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x0, y0);

    float tx = -ny;
    float ty = nx;

    uint32_t neon_glow = ((seed & 1) == 0) ? COLOR_HW_NEON_MAGENTA : COLOR_HW_NEON_CYAN;
    uint32_t neon_core = ((seed & 1) == 0) ? COLOR_HW_NEON_VIOLET : COLOR_HW_NEON_LIME;

    float p0x = 0.0f;
    float p0y = 0.0f;
    float mid_wiggle = ((float)(seed & 7) - 3.0f) * 5.5f;
    float end_wiggle = ((float)((seed >> 4) & 7) - 3.0f) * 7.5f;

    float p1x = nx * (len * 0.45f) + tx * mid_wiggle;
    float p1y = ny * (len * 0.45f) + ty * mid_wiggle;
    float p2x = nx * len + tx * end_wiggle;
    float p2y = ny * len + ty * end_wiggle;

    // 1. Outer Neon Glow Aura (18px radiant translucent halo)
    rr_renderer_set_stroke(r, (neon_glow & 0x00ffffff) | 0x55000000);
    rr_renderer_set_line_width(r, 18.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p0x, p0y);
    rr_renderer_quadratic_curve_to(r, p1x, p1y, p2x, p2y);
    rr_renderer_stroke(r);

    // 2. Thick Vine Stem (11px deep dark woody tone-sur-tone core)
    rr_renderer_set_stroke(r, COLOR_HW_VINE_WOOD);
    rr_renderer_set_line_width(r, 11.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p0x, p0y);
    rr_renderer_quadratic_curve_to(r, p1x, p1y, p2x, p2y);
    rr_renderer_stroke(r);

    // 3. Electric Neon Inner Vein (3.8px vibrant glowing core line)
    rr_renderer_set_stroke(r, neon_glow);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p0x, p0y);
    rr_renderer_quadratic_curve_to(r, p1x, p1y, p2x, p2y);
    rr_renderer_stroke(r);

    // 4. Secondary Curling Tendril Branchlet (Nhánh leo phụ uốn cong)
    float s_wiggle = ((float)((seed >> 12) & 7) - 3.0f) * 3.5f;
    float spx = p1x + tx * (18.0f + s_wiggle) + nx * 6.0f;
    float spy = p1y + ty * (18.0f + s_wiggle) + ny * 6.0f;

    rr_renderer_set_stroke(r, (neon_glow & 0x00ffffff) | 0x45000000);
    rr_renderer_set_line_width(r, 8.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p1x, p1y);
    rr_renderer_quadratic_curve_to(r, (p1x + spx) * 0.5f, (p1y + spy) * 0.5f, spx, spy);
    rr_renderer_stroke(r);

    rr_renderer_set_stroke(r, COLOR_HW_VINE_WOOD);
    rr_renderer_set_line_width(r, 5.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p1x, p1y);
    rr_renderer_quadratic_curve_to(r, (p1x + spx) * 0.5f, (p1y + spy) * 0.5f, spx, spy);
    rr_renderer_stroke(r);

    rr_renderer_set_stroke(r, neon_glow);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p1x, p1y);
    rr_renderer_quadratic_curve_to(r, (p1x + spx) * 0.5f, (p1y + spy) * 0.5f, spx, spy);
    rr_renderer_stroke(r);

    // Berry at tip of secondary tendril
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, spx, spy, 4.8f);
    rr_renderer_set_fill(r, neon_core);
    rr_renderer_set_stroke(r, 0xff160e22);
    rr_renderer_set_line_width(r, 1.4f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // 5. Sprouting Neon Candy Buds & Berries along the vine
    // Node 1: Glowing candy bud on the mid branch
    float bud1_x = p1x + tx * 8.0f;
    float bud1_y = p1y + ty * 8.0f;
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, bud1_x, bud1_y, 9.0f);
    rr_renderer_set_fill(r, (neon_glow & 0x00ffffff) | 0x40000000);
    rr_renderer_fill(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, bud1_x, bud1_y, 5.5f);
    rr_renderer_set_fill(r, neon_core);
    rr_renderer_set_stroke(r, 0xff160e22);
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // Node 2: Glowing candy berry
    float bud2_x = p1x - tx * 8.0f;
    float bud2_y = p1y - ty * 8.0f;
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, bud2_x, bud2_y, 5.0f);
    rr_renderer_set_fill(r, COLOR_HW_CANDY_YELLOW);
    rr_renderer_set_stroke(r, COLOR_HW_GLOW_ORANGE_DARK);
    rr_renderer_set_line_width(r, 1.5f);
    rr_renderer_fill(r);
    rr_renderer_stroke(r);

    // 6. Hanging Candy Cane hook or Dangling Treat from vine tip
    float tip_rot = (float)(seed & 0xf) * 0.35f;
    uint8_t tip_type = (seed >> 8) % 3;
    if (tip_type == 0)
    {
        // Candy corn at tip
        draw_hw_candy_corn(r, p2x, p2y, 1.05f, tip_rot);
    }
    else if (tip_type == 1)
    {
        // Sweet wrapped candy at tip
        draw_hw_wrapped_candy(r, p2x, p2y, 1.10f, tip_rot, neon_glow, neon_core, COLOR_HW_CANDY_WHITE);
    }
    else
    {
        // Swirl lollipop hanging at tip
        draw_hw_swirl_lollipop(r, p2x, p2y, 0.95f, tip_rot, neon_glow, COLOR_HW_CANDY_YELLOW);
    }

    rr_renderer_context_state_free(r, &st);
}

// Translucent Cobwebs spanning cliff corners
static void draw_hw_corner_cobweb(struct rr_renderer *r, float cx, float cy, float sx, float sy, float size)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);

    rr_renderer_set_stroke(r, COLOR_HW_COBWEB);
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_set_line_cap(r, 1);

    // 4 radial anchor strands
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, 0.0f);
    rr_renderer_line_to(r, sx * size, 0.0f);
    rr_renderer_move_to(r, 0.0f, 0.0f);
    rr_renderer_line_to(r, sx * size * 0.75f, sy * size * 0.75f);
    rr_renderer_move_to(r, 0.0f, 0.0f);
    rr_renderer_line_to(r, 0.0f, sy * size);
    rr_renderer_stroke(r);

    // 3 curved web arcs connecting radial strands
    for (int a = 1; a <= 3; ++a)
    {
        float t = (float)a / 3.0f;
        float p1x = sx * size * t;
        float p1y = 0.0f;
        float p2x = sx * size * t * 0.65f;
        float p2y = sy * size * t * 0.65f;
        float p3x = 0.0f;
        float p3y = sy * size * t;

        // Curve bows slightly toward the corner origin (0, 0)
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, p1x, p1y);
        rr_renderer_quadratic_curve_to(r, p2x * 0.75f, p2y * 0.75f, p3x, p3y);
        rr_renderer_stroke(r);
    }

    rr_renderer_context_state_free(r, &st);
}

// =========================================================================
// SECTION 3: HALLOWEEN CRYPT & GRAVEYARD WALL MAIN 4-PASS RENDERER
// =========================================================================
void render_halloween_rough_map(struct rr_renderer *r,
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

    // Khoảng cách tải động theo tầm nhìn người chơi (LOD pipeline của skill)
    int edge_steps = 8;
    float load_dist_decor = 4800.0f;

    if (lvl >= 4) // Cấp 4 Ultra
    {
        edge_steps = 10;
        load_dist_decor = 7500.0f;
    }
    else if (lvl == 3) // Cấp 3 High
    {
        edge_steps = 8;
        load_dist_decor = 5200.0f;
    }
    else if (lvl == 2) // Cấp 2 Med
    {
        edge_steps = 6;
        load_dist_decor = 3600.0f;
    }
    else // Cấp 1 Low
    {
        edge_steps = 4;
        load_dist_decor = 3600.0f;
    }

    int32_t nx0 = (int32_t)floor(leftX / G) - 1;
    int32_t ny0 = (int32_t)floor(topY / G) - 1;
    int32_t nx1 = (int32_t)ceil(rightX / G) + 1;
    int32_t ny1 = (int32_t)ceil(bottomY / G) + 1;

    if (nx0 < 0) nx0 = 0;
    if (ny0 < 0) ny0 = 0;
    if (nx1 > (int32_t)maze_dim) nx1 = (int32_t)maze_dim;
    if (ny1 > (int32_t)maze_dim) ny1 = (int32_t)maze_dim;

    // -------------------------------------------------------------
    // PASS 1: Base Wall Fills & Đa Tầng Địa Chất (Geological Strata)
    // -------------------------------------------------------------
    rr_renderer_set_fill(r, COLOR_HW_WALL_FILL);

    for (int32_t ny = ny0; ny < ny1; ++ny)
    {
        for (int32_t nx = nx0; nx < nx1; ++nx)
        {
            if (!is_wall_cell(grid, maze_dim, nx, ny))
                continue;

            float cell_cx = nx * G + G * 0.5f;
            float cell_cy = ny * G + G * 0.5f;
            float dist = rr_fast_dist(cell_cx, cell_cy, cam_x, cam_y);

            float x0 = (float)nx * G;
            float y0 = (float)ny * G;
            float x1 = x0 + G;
            float y1 = y0 + G;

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
                // Fully solid interior wall cell
                rr_renderer_set_fill(r, COLOR_HW_WALL_FILL);
                rr_renderer_fill_rect(r, x0 - pad, y0 - pad, G + 2.0f * pad, G + 2.0f * pad);
                if (dist <= 3200.0f)
                    draw_hw_wall_strata(r, nx, ny, G, false, false, false, false, lvl);
                if (!hide_decor && dist <= 3200.0f)
                {
                    uint32_t cell_h = hash_cell(nx, ny, 1993);
                    if ((cell_h % 100) < 35)
                    {
                        float fx = x0 + G * 0.35f + ((cell_h >> 24) & 31) * (G * 0.010f);
                        float fy = y0 + G * 0.35f + ((cell_h >> 29) & 31) * (G * 0.010f);
                        float frot = ((float)((cell_h >> 16) & 255) / 255.0f) * (float)M_PI * 0.6f - 0.3f;
                        float fscale = 0.95f + ((cell_h >> 12) & 7) * 0.06f;
                        uint32_t fossil_type = (cell_h >> 8) % 5;
                        switch (fossil_type)
                        {
                        case 0: draw_hc_fossil_skeleton(r, fx, fy, fscale * 0.58f, frot); break; // Mẫu 4
                        case 1: draw_hc_fossil_mosasaurus(r, fx, fy, fscale * 0.58f, frot); break; // Mẫu 5
                        case 2: draw_hc_fossil_ammonite(r, fx, fy, 26.0f * fscale); break; // Mẫu 3
                        case 3: draw_hc_fossil_skull(r, fx, fy, fscale, frot); break;
                        case 4: draw_hc_fossil_bone(r, fx, fy, fscale, frot); break;
                        }
                    }
                }
                continue;
            }

            // Boundary wall cell facing floor: organic wavy edge
            rr_renderer_set_fill(r, COLOR_HW_WALL_FILL);
            rr_renderer_begin_path(r);

            if (top_floor || left_floor)
                rr_renderer_move_to(r, x0, y0);
            else
                rr_renderer_move_to(r, x0_ext, y0_ext);

            // Top Edge
            if (top_floor)
            {
                for (int s = 1; s <= edge_steps; ++s)
                {
                    float u = (float)s / (float)edge_steps;
                    float x = x0 + u * G;
                    float bump = rr_hc_wall_bump_h(nx, ny, x, G);
                    rr_renderer_line_to(r, x, y0 - bump);
                }
            }
            else
            {
                rr_renderer_line_to(r, x1_ext, y0_ext);
            }

            // Right Edge
            if (right_floor)
            {
                if (!top_floor)
                    rr_renderer_line_to(r, x1, y0);
                for (int s = 1; s <= edge_steps; ++s)
                {
                    float u = (float)s / (float)edge_steps;
                    float y = y0 + u * G;
                    float bump = rr_hc_wall_bump_v(nx + 1, ny, y, G);
                    rr_renderer_line_to(r, x1 + bump, y);
                }
            }
            else
            {
                rr_renderer_line_to(r, x1_ext, y1_ext);
            }

            // Bottom Edge
            if (bottom_floor)
            {
                if (!right_floor)
                    rr_renderer_line_to(r, x1, y1);
                for (int s = 1; s <= edge_steps; ++s)
                {
                    float x = x1 - (float)s * (G / (float)edge_steps);
                    float bump = rr_hc_wall_bump_h(nx, ny + 1, x, G);
                    rr_renderer_line_to(r, x, y1 + bump);
                }
            }
            else
            {
                rr_renderer_line_to(r, x0_ext, y1_ext);
            }

            // Left Edge
            if (left_floor)
            {
                if (!bottom_floor)
                    rr_renderer_line_to(r, x0, y1);
                for (int s = 1; s <= edge_steps; ++s)
                {
                    float y = y1 - (float)s * (G / (float)edge_steps);
                    float bump = rr_hc_wall_bump_v(nx, ny, y, G);
                    rr_renderer_line_to(r, x0 - bump, y);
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

            // Draw multi-tier geological strata on boundary wall
            if (dist <= load_dist_decor)
                draw_hw_wall_strata(r, nx, ny, G, left_floor, right_floor, top_floor, bottom_floor, lvl);

            // Embedded fossil decor in Halloween crypt wall (Mẫu 3, 4, 5)
            if (!hide_decor && dist <= load_dist_decor)
            {
                uint32_t cell_h = hash_cell(nx, ny, 1993);
                if ((cell_h % 100) < 35)
                {
                    float fx = x0 + G * 0.30f + ((cell_h >> 24) & 31) * (G * 0.012f);
                    float fy = y0 + G * 0.30f + ((cell_h >> 29) & 31) * (G * 0.012f);
                    float frot = ((float)((cell_h >> 16) & 255) / 255.0f) * (float)M_PI * 0.6f - 0.3f;
                    float fscale = 0.95f + ((cell_h >> 12) & 7) * 0.06f;

                    if (left_floor && fx < x0 + 50.0f) fx = x0 + 50.0f;
                    if (right_floor && fx > x0 + G - 50.0f) fx = x0 + G - 50.0f;
                    if (top_floor && fy < y0 + 50.0f) fy = y0 + 50.0f;
                    if (bottom_floor && fy > y0 + G - 50.0f) fy = y0 + G - 50.0f;

                    uint32_t fossil_type = (cell_h >> 8) % 5;
                    switch (fossil_type)
                    {
                    case 0: draw_hc_fossil_skeleton(r, fx, fy, fscale * 0.58f, frot); break; // Mẫu 4: Articulated Skeleton
                    case 1: draw_hc_fossil_mosasaurus(r, fx, fy, fscale * 0.58f, frot); break; // Mẫu 5: Mosasaurus Marine Fossil
                    case 2: draw_hc_fossil_ammonite(r, fx, fy, 26.0f * fscale); break; // Mẫu 3: Ốc xoắn cúc đá Ammonite
                    case 3: draw_hc_fossil_skull(r, fx, fy, fscale, frot); break;
                    case 4: draw_hc_fossil_bone(r, fx, fy, fscale, frot); break;
                    }
                }
            }
        }
    }

    // -------------------------------------------------------------
    // PASS 2: Ambient Occlusion & Deep Drop Shadow (Bóng đổ rìa vách)
    // -------------------------------------------------------------
    if (lvl > 1)
    {
        rr_renderer_set_stroke(r, COLOR_HW_WALL_SHADOW);
        rr_renderer_set_line_width(r, 18.0f);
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

                float x0 = (float)nx * G;
                float y0 = (float)ny * G;
                float x1 = x0 + G;
                float y1 = y0 + G;

                if (is_floor_cell(grid, maze_dim, nx, ny - 1))
                {
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, x0, y0);
                    for (int s = 1; s <= edge_steps; ++s)
                    {
                        float x = x0 + (float)s * (G / (float)edge_steps);
                        float bump = rr_hc_wall_bump_h(nx, ny, x, G);
                        rr_renderer_line_to(r, x, y0 - bump);
                    }
                    rr_renderer_stroke(r);
                }

                if (is_floor_cell(grid, maze_dim, nx, ny + 1))
                {
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, x1, y1);
                    for (int s = 1; s <= edge_steps; ++s)
                    {
                        float x = x1 - (float)s * (G / (float)edge_steps);
                        float bump = rr_hc_wall_bump_h(nx, ny + 1, x, G);
                        rr_renderer_line_to(r, x, y1 + bump);
                    }
                    rr_renderer_stroke(r);
                }

                if (is_floor_cell(grid, maze_dim, nx - 1, ny))
                {
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, x0, y1);
                    for (int s = 1; s <= edge_steps; ++s)
                    {
                        float y = y1 - (float)s * (G / (float)edge_steps);
                        float bump = rr_hc_wall_bump_v(nx, ny, y, G);
                        rr_renderer_line_to(r, x0 - bump, y);
                    }
                    rr_renderer_stroke(r);
                }

                if (is_floor_cell(grid, maze_dim, nx + 1, ny))
                {
                    rr_renderer_begin_path(r);
                    rr_renderer_move_to(r, x1, y0);
                    for (int s = 1; s <= edge_steps; ++s)
                    {
                        float y = y0 + (float)s * (G / (float)edge_steps);
                        float bump = rr_hc_wall_bump_v(nx + 1, ny, y, G);
                        rr_renderer_line_to(r, x1 + bump, y);
                    }
                    rr_renderer_stroke(r);
                }
            }
        }
    }

    // -------------------------------------------------------------
    // PASS 3: Tone-sur-tone Contour Stroke (Viền sắc nét 4.8px)
    // -------------------------------------------------------------
    rr_renderer_set_stroke(r, COLOR_HW_WALL_BORDER);
    rr_renderer_set_line_width(r, 4.8f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    for (int32_t ny = ny0; ny < ny1; ++ny)
    {
        for (int32_t nx = nx0; nx < nx1; ++nx)
        {
            if (!is_wall_cell(grid, maze_dim, nx, ny))
                continue;

            float x0 = (float)nx * G;
            float y0 = (float)ny * G;
            float x1 = x0 + G;
            float y1 = y0 + G;

            // Top boundary
            if (is_floor_cell(grid, maze_dim, nx, ny - 1))
            {
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x0, y0);
                for (int s = 1; s <= edge_steps; ++s)
                {
                    float x = x0 + (float)s * (G / (float)edge_steps);
                    float bump = rr_hc_wall_bump_h(nx, ny, x, G);
                    rr_renderer_line_to(r, x, y0 - bump);
                }
                rr_renderer_stroke(r);
            }

            // Bottom boundary
            if (is_floor_cell(grid, maze_dim, nx, ny + 1))
            {
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x1, y1);
                for (int s = 1; s <= edge_steps; ++s)
                {
                    float x = x1 - (float)s * (G / (float)edge_steps);
                    float bump = rr_hc_wall_bump_h(nx, ny + 1, x, G);
                    rr_renderer_line_to(r, x, y1 + bump);
                }
                rr_renderer_stroke(r);
            }

            // Left boundary
            if (is_floor_cell(grid, maze_dim, nx - 1, ny))
            {
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x0, y1);
                for (int s = 1; s <= edge_steps; ++s)
                {
                    float y = y1 - (float)s * (G / (float)edge_steps);
                    float bump = rr_hc_wall_bump_v(nx, ny, y, G);
                    rr_renderer_line_to(r, x0 - bump, y);
                }
                rr_renderer_stroke(r);
            }

            // Right boundary
            if (is_floor_cell(grid, maze_dim, nx + 1, ny))
            {
                rr_renderer_begin_path(r);
                rr_renderer_move_to(r, x1, y0);
                for (int s = 1; s <= edge_steps; ++s)
                {
                    float y = y0 + (float)s * (G / (float)edge_steps);
                    float bump = rr_hc_wall_bump_v(nx + 1, ny, y, G);
                    rr_renderer_line_to(r, x1 + bump, y);
                }
                rr_renderer_stroke(r);
            }
        }
    }

    if (hide_decor) return;

    // -------------------------------------------------------------
    // PASS 4: Clifftop Canopy Decor (Cây cối & Sinh vật Đỉnh Vách)
    // -------------------------------------------------------------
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

            uint32_t h = hash_cell(nx, ny, 709);

            bool left_floor   = is_floor_cell(grid, maze_dim, nx - 1, ny);
            bool right_floor  = is_floor_cell(grid, maze_dim, nx + 1, ny);
            bool top_floor    = is_floor_cell(grid, maze_dim, nx, ny - 1);
            bool bottom_floor = is_floor_cell(grid, maze_dim, nx, ny + 1);

            // 1. Clifftop Plump Glowing Jack-o'-Lantern or Pumpkin Candy Bucket on southern cliff rims
            if (bottom_floor && (h % 3) == 0)
            {
                float lx = (nx + 0.35f + 0.30f * ((h & 0xf) / 15.0f)) * G;
                float bump = rr_hc_wall_bump_h(nx, ny + 1, lx, G);
                float ly = (ny + 1.0f) * G + bump - 10.0f;
                float rot = (((h >> 12) & 7) - 3) * 0.06f;

                if (((h >> 3) & 1) != 0)
                {
                    float scale = 0.85f + 0.15f * (((h >> 8) & 0x7) / 7.0f);
                    draw_hw_mob_pumpkin_bucket(r, lx, ly, scale, rot, (h >> 20) & 1);
                }
                else
                {
                    float scale = 0.85f + 0.15f * (((h >> 8) & 0x7) / 7.0f);
                    draw_hw_mob_pumpkin(r, lx, ly, scale, rot, (h >> 16) % 8);
                }
            }

            // 2. Clifftop Spooky Dead Tree, Pumpkin Candy Bucket, or Candy Scatter on northern cliff
            if (top_floor && ((h >> 4) % 3) == 0)
            {
                float lx = (nx + 0.30f + 0.40f * (((h >> 8) & 0xf) / 15.0f)) * G;
                float bump = rr_hc_wall_bump_h(nx, ny, lx, G);
                float ly = (float)ny * G - bump + 12.0f;
                float rot = (((h >> 20) & 7) - 3) * 0.07f;
                uint8_t prop_choice = (h >> 24) % 3;

                if (prop_choice == 0)
                {
                    float scale = 0.85f + 0.15f * (((h >> 16) & 0x7) / 7.0f);
                    draw_hw_mob_pumpkin_bucket(r, lx, ly, scale, rot, (h >> 19) & 1);
                }
                else if (prop_choice == 1)
                {
                    float scale = 1.30f + 0.30f * (((h >> 16) & 0x7) / 7.0f);
                    draw_hw_spooky_dead_tree(r, lx, ly, scale, rot, h);
                }
                else
                {
                    draw_hw_candy_scatter(r, lx, ly, h);
                }
            }

            // 3. Sprawling Gnarled Spooky Dead Trees with Game Spiderwebs ("cây khô có mạng nhện của render game đặt trên wall")
            // Spawns across 48% of wall cells so every corridor and plateau is lined with dead trees!
            if ((h % 100) < 48)
            {
                float tx = ((float)nx + 0.20f + 0.60f * (((h >> 11) & 0xf) / 15.0f)) * G;
                float ty = ((float)ny + 0.20f + 0.60f * (((h >> 15) & 0xf) / 15.0f)) * G;
                float trot = (float)((h >> 9) & 0x7) * 0.785f;
                float tscale = 1.35f + 0.35f * (((h >> 19) & 0x7) / 7.0f);
                draw_hw_spooky_dead_tree(r, tx, ty, tscale, trot, h);
            }

            // 4. Dense Glowing Neon Candy Vines & Gnarled Briar Vines surrounding the walls ("dây leo phải phủ quanh wall")
            // Spans 3 to 4 long, thick (11px stem, 18px glow halo) vine clusters along every exposed cliff edge!
            if (left_floor)
            {
                int num_vines = 3 + (((h >> 6) & 1) != 0 ? 1 : 0);
                for (int vi = 0; vi < num_vines; ++vi)
                {
                    uint32_t vseed = hash_cell(nx, ny, 101 + vi * 37);
                    float frac = (vi == 0) ? 0.14f : ((vi == 1) ? 0.38f : ((vi == 2) ? 0.62f : 0.86f));
                    frac += 0.05f * (((vseed & 7) / 7.0f) - 0.5f);
                    float vy = ((float)ny + frac) * G;
                    float bump = rr_hc_wall_bump_v(nx, ny, vy, G);
                    float vx = (float)nx * G - bump;
                    float vlen = 75.0f + 35.0f * (((vseed >> 4) & 7) / 7.0f);
                    if (((vseed >> 8) % 4) != 0)
                        draw_hw_neon_candy_vine(r, vx, vy, -1.0f, 0.0f, vlen, vseed);
                    else
                        draw_hw_clifftop_briar_vine(r, vx, vy, -1.0f, 0.0f, vlen * 0.95f, vseed);
                }
            }
            if (right_floor)
            {
                int num_vines = 3 + (((h >> 9) & 1) != 0 ? 1 : 0);
                for (int vi = 0; vi < num_vines; ++vi)
                {
                    uint32_t vseed = hash_cell(nx, ny, 203 + vi * 41);
                    float frac = (vi == 0) ? 0.14f : ((vi == 1) ? 0.38f : ((vi == 2) ? 0.62f : 0.86f));
                    frac += 0.05f * (((vseed & 7) / 7.0f) - 0.5f);
                    float vy = ((float)ny + frac) * G;
                    float bump = rr_hc_wall_bump_v(nx + 1, ny, vy, G);
                    float vx = ((float)nx + 1.0f) * G + bump;
                    float vlen = 75.0f + 35.0f * (((vseed >> 4) & 7) / 7.0f);
                    if (((vseed >> 8) % 4) != 0)
                        draw_hw_neon_candy_vine(r, vx, vy, 1.0f, 0.0f, vlen, vseed);
                    else
                        draw_hw_clifftop_briar_vine(r, vx, vy, 1.0f, 0.0f, vlen * 0.95f, vseed);
                }
            }
            if (bottom_floor)
            {
                int num_vines = 3 + (((h >> 13) & 1) != 0 ? 1 : 0);
                for (int vi = 0; vi < num_vines; ++vi)
                {
                    uint32_t vseed = hash_cell(nx, ny, 307 + vi * 47);
                    float frac = (vi == 0) ? 0.14f : ((vi == 1) ? 0.38f : ((vi == 2) ? 0.62f : 0.86f));
                    frac += 0.05f * (((vseed & 7) / 7.0f) - 0.5f);
                    float vx = ((float)nx + frac) * G;
                    float bump = rr_hc_wall_bump_h(nx, ny + 1, vx, G);
                    float vy = ((float)ny + 1.0f) * G + bump;
                    float vlen = 75.0f + 35.0f * (((vseed >> 4) & 7) / 7.0f);
                    if (((vseed >> 8) % 4) != 0)
                        draw_hw_neon_candy_vine(r, vx, vy, 0.0f, 1.0f, vlen, vseed);
                    else
                        draw_hw_clifftop_briar_vine(r, vx, vy, 0.0f, 1.0f, vlen * 0.95f, vseed);
                }
            }
            if (top_floor)
            {
                int num_vines = 3 + (((h >> 15) & 1) != 0 ? 1 : 0);
                for (int vi = 0; vi < num_vines; ++vi)
                {
                    uint32_t vseed = hash_cell(nx, ny, 409 + vi * 53);
                    float frac = (vi == 0) ? 0.14f : ((vi == 1) ? 0.38f : ((vi == 2) ? 0.62f : 0.86f));
                    frac += 0.05f * (((vseed & 7) / 7.0f) - 0.5f);
                    float vx = ((float)nx + frac) * G;
                    float bump = rr_hc_wall_bump_h(nx, ny, vx, G);
                    float vy = (float)ny * G - bump;
                    float vlen = 75.0f + 35.0f * (((vseed >> 4) & 7) / 7.0f);
                    if (((vseed >> 8) % 4) != 0)
                        draw_hw_neon_candy_vine(r, vx, vy, 0.0f, -1.0f, vlen, vseed);
                    else
                        draw_hw_clifftop_briar_vine(r, vx, vy, 0.0f, -1.0f, vlen * 0.95f, vseed);
                }
            }

            // 5. Sprawling Wall Top Vines creeping over wall surface
            if ((h % 3) == 0)
            {
                float vx = ((float)nx + 0.25f + 0.50f * (((h >> 7) & 0xf) / 15.0f)) * G;
                float vy = ((float)ny + 0.25f + 0.50f * (((h >> 11) & 0xf) / 15.0f)) * G;
                float vdir_ang = ((float)((h >> 17) & 0x7) / 7.0f) * 6.28f;
                float vlen = 65.0f + 30.0f * (((h >> 3) & 0x7) / 7.0f);
                draw_hw_neon_candy_vine(r, vx, vy, cosf(vdir_ang), sinf(vdir_ang), vlen, h + 55);
            }

            // 4. Scattered Candy Petals on cliff rim
            if ((bottom_floor || top_floor) && ((h >> 22) % 4) == 0)
            {
                float cx = (nx + 0.25f + 0.50f * (((h >> 17) & 0xf) / 15.0f)) * G;
                float cy = bottom_floor ? ((ny + 1.0f) * G - 12.0f) : ((float)ny * G + 12.0f);
                draw_hw_candy_scatter(r, cx, cy, h);
            }

            // 4. Clifftop Bioluminescent Fungi along cliff edges
            if ((bottom_floor || top_floor) && ((h >> 16) % 5) == 0)
            {
                float fx = (nx + 0.20f + 0.60f * (((h >> 20) & 0xf) / 15.0f)) * G;
                float fy = bottom_floor ? ((ny + 1.0f) * G - 8.0f) : ((float)ny * G + 8.0f);
                draw_hw_bioluminescent_fungi(r, fx, fy, h);
            }

            // 5. Delicate Cobwebs in concave cliff corners
            if (top_floor && left_floor)
            {
                draw_hw_corner_cobweb(r, (float)nx * G, (float)ny * G, 1.0f, 1.0f, 36.0f);
            }
            if (top_floor && right_floor)
            {
                draw_hw_corner_cobweb(r, ((float)nx + 1.0f) * G, (float)ny * G, -1.0f, 1.0f, 36.0f);
            }
            if (bottom_floor && left_floor)
            {
                draw_hw_corner_cobweb(r, (float)nx * G, ((float)ny + 1.0f) * G, 1.0f, -1.0f, 36.0f);
            }
            if (bottom_floor && right_floor)
            {
                draw_hw_corner_cobweb(r, ((float)nx + 1.0f) * G, ((float)ny + 1.0f) * G, -1.0f, -1.0f, 36.0f);
            }
        }
    }

    // Clean up stroke & line width so subsequent rendering passes are never polluted
    rr_renderer_set_stroke(r, COLOR_HW_WALL_BORDER);
    rr_renderer_set_line_width(r, 4.8f);
    rr_renderer_begin_path(r);
}
