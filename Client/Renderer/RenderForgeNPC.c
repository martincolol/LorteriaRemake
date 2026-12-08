#include <Client/Renderer/RenderForgeNPC.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Game.h>
#include <Client/Assets/RenderFunctions.h>
#include <Shared/Component/PlayerInfo.h>
#include <Shared/Component/Physical.h>
#include <Shared/StaticData.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// Helper math clamp and lerp
static inline float forge_clamp(float v, float lo, float hi)
{
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static inline float forge_lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

static inline float forge_ease_out(float x)
{
    x = forge_clamp(x, 0.0f, 1.0f);
    return 1.0f - (1.0f - x) * (1.0f - x);
}

static inline float forge_ease_out_back(float x)
{
    x = forge_clamp(x, 0.0f, 1.0f);
    float c1 = 1.70158f;
    float c3 = c1 + 1.0f;
    return 1.0f + c3 * powf(x - 1.0f, 3.0f) + c1 * powf(x - 1.0f, 2.0f);
}

// Pseudo-random generator for procedural cracks/rubble/leaves
static uint32_t s_rng_state = 12345;
static inline float forge_rand(void)
{
    s_rng_state = (s_rng_state * 1664525u + 1013904223u);
    return (float)(s_rng_state >> 8) / 16777216.0f;
}

static inline void forge_srand(uint32_t seed)
{
    s_rng_state = seed ? seed : 12345;
}

static float s_last_finish_time = -100.0f;
static uint8_t s_prev_craft_active = 0;

static void draw_florr_text(struct rr_renderer *r, const char *text, float x, float y,
                            float font_size, uint32_t fill, float stroke_width)
{
    rr_renderer_set_text_align(r, 1);    // center
    rr_renderer_set_text_baseline(r, 1); // middle
    rr_renderer_set_text_size(r, font_size);
    rr_renderer_set_line_join(r, 1);

    if (stroke_width > 0.0f)
    {
        rr_renderer_set_line_width(r, stroke_width);
        rr_renderer_set_stroke(r, 0xff141414);
        rr_renderer_stroke_text(r, text, x, y);
    }

    rr_renderer_set_fill(r, fill);
    rr_renderer_fill_text(r, text, x, y);
}

// ==============================================================================
// 1. ĐINH TÁN, VẾT NỨT VÀ DÂY XÍCH SẮT
// ==============================================================================
static void draw_rivet(struct rr_renderer *r, float x, float y, float radius, uint32_t fill, uint32_t stroke)
{
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, x, y, radius);
    rr_renderer_set_fill(r, fill);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, fmaxf(1.2f, radius * 0.48f));
    rr_renderer_set_stroke(r, stroke);
    rr_renderer_stroke(r);
}

static void draw_iron_chain(struct rr_renderer *r, float x1, float y1, float x2, float y2, int links, float scale)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float angle = atan2f(dy, dx);

    // Mắt xích nghiêng (lớp dưới)
    for (int i = 0; i <= links; i += 2)
    {
        float t = (float)i / (float)links;
        float lx = x1 + dx * t;
        float ly = y1 + dy * t;

        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(r, &st);
        rr_renderer_translate(r, lx, ly);
        rr_renderer_rotate(r, angle);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, -7.5f * scale, -4.5f * scale, 15.0f * scale, 9.0f * scale, 4.0f * scale);
        rr_renderer_set_fill(r, 0xff4a4a4a);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.6f * scale);
        rr_renderer_set_stroke(r, 0xff242424);
        rr_renderer_stroke(r);

        rr_renderer_context_state_free(r, &st);
    }

    // Mắt xích phẳng (lớp trên)
    for (int i = 1; i <= links; i += 2)
    {
        float t = (float)i / (float)links;
        float lx = x1 + dx * t;
        float ly = y1 + dy * t;

        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(r, &st);
        rr_renderer_translate(r, lx, ly);
        rr_renderer_rotate(r, angle);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, -8.5f * scale, -3.2f * scale, 17.0f * scale, 6.4f * scale, 3.0f * scale);
        rr_renderer_set_fill(r, 0xff7a7a7a);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.6f * scale);
        rr_renderer_set_stroke(r, 0xff242424);
        rr_renderer_stroke(r);

        rr_renderer_context_state_free(r, &st);
    }
}

// ==============================================================================
// 2. KHUNG NỀN CÁNH HOA BO GÓC CHUẨN FLORR.IO (ROUNDED PETAL SLOT)
// ==============================================================================
void draw_florr_petal_slot_bg(struct rr_renderer *r, float x, float y, float slot_size, uint8_t rarity)
{
    float half = slot_size * 0.5f;
    float corner = slot_size * 0.20f; // Bo góc 20% rõ ràng, mềm mại chuẩn florr.io

    uint32_t outer_col = 0xff4e6396; // Hyper border
    uint32_t inner_col = 0xff5c74b0; // Hyper fill
    if (rarity == rr_rarity_id_omega)
    {
        outer_col = 0xffc221ae; // Omega border
        inner_col = 0xfff329d9; // Omega fill
    }
    else if (rarity < rr_rarity_id_max)
    {
        outer_col = RR_RARITY_COLORS[rarity];
        inner_col = RR_RARITY_COLORS[rarity];
    }
    else if (rarity == rr_rarity_id_max + 1)
    {
        outer_col = 0xff383838;
        inner_col = 0xff282828;
    }

    // Viền ngoài bo góc
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, x - half, y - half, slot_size, slot_size, corner);
    rr_renderer_set_fill(r, outer_col);
    rr_renderer_fill(r);

    // Lòng trong bo góc
    float pad = slot_size * 0.08f;
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, x - half + pad, y - half + pad,
                           slot_size - pad * 2.0f, slot_size - pad * 2.0f, corner * 0.75f);
    rr_renderer_set_fill(r, inner_col);
    rr_renderer_fill(r);

    // Lớp phủ bóng tối nhẹ
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, x - half + pad, y - half + pad,
                           slot_size - pad * 2.0f, slot_size - pad * 2.0f, corner * 0.75f);
    rr_renderer_set_fill(r, 0x18000000);
    rr_renderer_fill(r);
}

// ==============================================================================
// 3. BACKGROUND KHU LÒ RÈN: SÀN ĐÁ CAVERN, THẢM ĐÁ TRÒN, RÃNH SÀN VÀ ĐÁ VỤN
// ==============================================================================
static void draw_rubble(struct rr_renderer *r, float x, float y, float s, uint32_t seed)
{
    forge_srand(seed * 31 + 7);
    uint32_t fills[3] = { 0xff626262, 0xff6c6c6c, 0xff585858 };
    int n = 3 + (int)(forge_rand() * 2.0f);

    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);

    for (int k = 0; k < n; k++)
    {
        float ox = (forge_rand() - 0.5f) * 46.0f * s;
        float oy = (forge_rand() - 0.5f) * 30.0f * s;
        float r_val = (8.0f + forge_rand() * 8.0f) * s;
        float rot = forge_rand() * M_PI * 2.0f;

        rr_renderer_begin_path(r);
        for (int i = 0; i < 6; i++)
        {
            float a = rot + ((float)i * 2.0f * M_PI) / 6.0f;
            float rr = r_val * (0.78f + forge_rand() * 0.4f);
            float px = ox + cosf(a) * rr;
            float py = oy + sinf(a) * rr;
            if (i == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, fills[k % 3]);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, fmaxf(2.0f, 3.2f * s));
        rr_renderer_set_stroke(r, 0xff222222);
        rr_renderer_stroke(r);
    }
    rr_renderer_context_state_free(r, &st);
}

static void draw_broken_spot(struct rr_renderer *r, float x, float y, float z, uint8_t petal_a, uint8_t petal_b, uint32_t seed)
{
    draw_rubble(r, x, y, z, seed);

    struct rr_renderer_context_state p_st;
    rr_renderer_context_state_init(r, &p_st);
    rr_renderer_translate(r, x - 12.0f * z, y - 4.0f * z);
    rr_renderer_scale(r, (11.0f * z) / 10.0f);
    rr_renderer_set_global_alpha(r, 0.65f * p_st.global_alpha);
    rr_renderer_draw_static_petal(r, petal_a, rr_rarity_id_common, 0);
    rr_renderer_context_state_free(r, &p_st);

    struct rr_renderer_context_state p_st2;
    rr_renderer_context_state_init(r, &p_st2);
    rr_renderer_translate(r, x + 15.0f * z, y + 7.0f * z);
    rr_renderer_scale(r, (10.0f * z) / 10.0f);
    rr_renderer_set_global_alpha(r, 0.65f * p_st2.global_alpha);
    rr_renderer_draw_static_petal(r, petal_b, rr_rarity_id_common, 0);
    rr_renderer_context_state_free(r, &p_st2);
}

static void draw_petal_pile(struct rr_renderer *r, float x, float y, float z, const uint8_t *petals, int count, uint32_t seed)
{
    forge_srand(seed * 97 + 3);

    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);

    // Phiến đá tròn phẳng
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 31.0f * z);
    rr_renderer_set_fill(r, 0xff464646);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.4f * z);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    for (int i = 0; i < count; i++)
    {
        float a = ((float)i * 2.0f * M_PI) / (float)count + forge_rand() * 0.5f;
        float px = cosf(a) * 13.0f * z;
        float py = sinf(a) * 13.0f * z;

        struct rr_renderer_context_state pet_st;
        rr_renderer_context_state_init(r, &pet_st);
        rr_renderer_translate(r, px, py);
        rr_renderer_scale(r, (10.5f * z) / 10.0f);
        rr_renderer_draw_static_petal(r, petals[i], rr_rarity_id_common, 0);
        rr_renderer_context_state_free(r, &pet_st);
    }

    rr_renderer_context_state_free(r, &st);
}

static void draw_cavern_background(struct rr_renderer *r, float t, float z)
{
    (void)t;
    // 1. Thềm sàn đá xám rộng bao trọn khu lò rèn
    float floor_w = 1260.0f * z;
    float floor_h = 780.0f * z;
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -floor_w * 0.5f, -floor_h * 0.5f + 20.0f * z, floor_w, floor_h, 56.0f * z);
    rr_renderer_set_fill(r, 0xff525252);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 6.5f * z);
    rr_renderer_set_stroke(r, 0xff282828);
    rr_renderer_stroke(r);

    // Lưới ô vuông mờ chuẩn florr.io cavern
    float grid_step = 48.0f * z;
    rr_renderer_set_line_width(r, 1.5f);
    rr_renderer_set_stroke(r, 0x1f000000);
    rr_renderer_begin_path(r);
    for (float gx = -floor_w * 0.5f + 24.0f; gx <= floor_w * 0.5f - 24.0f; gx += grid_step)
    {
        rr_renderer_move_to(r, gx, -floor_h * 0.5f + 24.0f);
        rr_renderer_line_to(r, gx,  floor_h * 0.5f - 24.0f);
    }
    for (float gy = -floor_h * 0.5f + 24.0f; gy <= floor_h * 0.5f - 24.0f; gy += grid_step)
    {
        rr_renderer_move_to(r, -floor_w * 0.5f + 24.0f, gy);
        rr_renderer_line_to(r,  floor_w * 0.5f - 24.0f, gy);
    }
    rr_renderer_stroke(r);

    // 1B. Vách đá hang động 2 tầng bao quanh (Two-Tier Dark Stone Cavern Walls)
    static const float wall_inner1[11][2] = {
        {-510.0f, -245.0f}, {-260.0f, -285.0f}, {0.0f, -295.0f}, {260.0f, -285.0f}, {510.0f, -245.0f},
        {545.0f, -40.0f}, {515.0f, 220.0f}, {290.0f, 295.0f}, {-290.0f, 295.0f}, {-515.0f, 220.0f}, {-545.0f, -40.0f}
    };
    static const float wall_inner2[11][2] = {
        {-535.0f, -268.0f}, {-270.0f, -308.0f}, {0.0f, -318.0f}, {270.0f, -308.0f}, {535.0f, -268.0f},
        {572.0f, -45.0f}, {542.0f, 242.0f}, {305.0f, 318.0f}, {-305.0f, 318.0f}, {-542.0f, 242.0f}, {-572.0f, -45.0f}
    };

    // Lớp vách đá ngoài 2
    rr_renderer_begin_path(r);
    for (int i = 0; i < 11; i++) {
        float wx = wall_inner2[i][0] * z;
        float wy = wall_inner2[i][1] * z + 20.0f * z;
        if (i == 0) rr_renderer_move_to(r, wx, wy);
        else rr_renderer_line_to(r, wx, wy);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_line_width(r, 12.0f * z);
    rr_renderer_set_stroke(r, 0xff282828);
    rr_renderer_stroke(r);

    // Lớp vách đá trong 1
    rr_renderer_begin_path(r);
    for (int i = 0; i < 11; i++) {
        float wx = wall_inner1[i][0] * z;
        float wy = wall_inner1[i][1] * z + 20.0f * z;
        if (i == 0) rr_renderer_move_to(r, wx, wy);
        else rr_renderer_line_to(r, wx, wy);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_line_width(r, 6.5f * z);
    rr_renderer_set_stroke(r, 0xff363636);
    rr_renderer_stroke(r);

    // 2. 6 Phiến đá lát sàn tròn rải rác
    float floor_stones[6][3] = {
        { -330.0f, -90.0f, 34.0f },
        {  340.0f, -80.0f, 38.0f },
        { -360.0f, 175.0f, 42.0f },
        {  350.0f, 170.0f, 36.0f },
        { -165.0f, 205.0f, 28.0f },
        {  175.0f, 210.0f, 30.0f }
    };
    for (int k = 0; k < 6; k++)
    {
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, floor_stones[k][0] * z, floor_stones[k][1] * z, floor_stones[k][2] * z);
        rr_renderer_set_fill(r, 0xff484848);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.8f * z);
        rr_renderer_set_stroke(r, 0xff363636);
        rr_renderer_stroke(r);
    }

    // 3. Thảm đá tròn lớn lát quanh khu vực trung tâm (Outer Cobblestone Ring)
    float ring_cy = 32.0f * z;
    float ring_r = 218.0f * z;
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, ring_cy, ring_r);
    rr_renderer_set_fill(r, 0xff474747);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.2f * z);
    rr_renderer_set_stroke(r, 0xff2e2e2e);
    rr_renderer_stroke(r);

    // 12 đường rãnh đá xuyên tâm
    rr_renderer_set_line_width(r, 2.6f * z);
    rr_renderer_set_stroke(r, 0xff363636);
    rr_renderer_begin_path(r);
    for (int i = 0; i < 12; i++)
    {
        float a = ((float)i * M_PI) / 6.0f;
        rr_renderer_move_to(r, cosf(a) * 155.0f * z, ring_cy + sinf(a) * 155.0f * z);
        rr_renderer_line_to(r, cosf(a) * 216.0f * z, ring_cy + sinf(a) * 216.0f * z);
    }
    rr_renderer_stroke(r);

    // 4. Họa tiết sàn quanh vòng rèn: rãnh đồng tâm, tấm kim loại đinh tán, rãnh dẫn về tâm
    // 8 rãnh tia ngoài
    rr_renderer_set_line_width(r, 3.2f * z);
    rr_renderer_set_stroke(r, 0xff484848);
    rr_renderer_begin_path(r);
    for (int i = 0; i < 8; i++)
    {
        if (i == 5 || i == 6) continue; // Chừa chỗ vòm lò phía trên
        float a = ((float)i * M_PI) / 4.0f + M_PI / 8.0f;
        rr_renderer_move_to(r, cosf(a) * 232.0f * z, ring_cy + sinf(a) * 232.0f * z);
        rr_renderer_line_to(r, cosf(a) * 286.0f * z, ring_cy + sinf(a) * 286.0f * z);
    }
    rr_renderer_stroke(r);

    // 2 rãnh tròn đồng tâm
    float rings[2] = { 164.0f * z, 188.0f * z };
    rr_renderer_set_line_width(r, 3.4f * z);
    rr_renderer_set_stroke(r, 0xff3b3b3b);
    for (int rg = 0; rg < 2; rg++)
    {
        for (int k = 0; k < 4; k++)
        {
            float a0 = M_PI / 4.0f + ((float)k * M_PI) / 2.0f + 0.12f;
            float a1 = M_PI / 4.0f + (((float)k + 1.0f) * M_PI) / 2.0f - 0.12f;
            rr_renderer_begin_path(r);
            rr_renderer_partial_arc(r, 0, ring_cy, rings[rg], a0, a1, 0);
            rr_renderer_stroke(r);
        }
    }

    // 4 tấm sàn kim loại có đinh tán (angles 0, 60, 120, 180)
    float plate_deg[4] = { 0.0f, 60.0f, 120.0f, 180.0f };
    for (int p = 0; p < 4; p++)
    {
        float a = plate_deg[p] * (M_PI / 180.0f);
        float px = cosf(a) * 172.0f * z;
        float py = ring_cy + sinf(a) * 172.0f * z;

        struct rr_renderer_context_state pl_st;
        rr_renderer_context_state_init(r, &pl_st);
        rr_renderer_translate(r, px, py);
        rr_renderer_rotate(r, a + M_PI * 0.5f);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, -23.0f * z, -13.0f * z, 46.0f * z, 26.0f * z, 4.0f * z);
        rr_renderer_set_fill(r, 0xff404040);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.6f * z);
        rr_renderer_set_stroke(r, 0xff2c2c2c);
        rr_renderer_stroke(r);

        draw_rivet(r, -15.0f * z, -6.0f * z, 2.0f * z, 0xffcccccc, 0xff222222);
        draw_rivet(r,  15.0f * z, -6.0f * z, 2.0f * z, 0xffcccccc, 0xff222222);
        draw_rivet(r, -15.0f * z,  6.0f * z, 2.0f * z, 0xffcccccc, 0xff222222);
        draw_rivet(r,  15.0f * z,  6.0f * z, 2.0f * z, 0xffcccccc, 0xff222222);

        rr_renderer_context_state_free(r, &pl_st);
    }

    // 4 rãnh kênh dẫn từ vòng rèn tới 4 trụ nguyên tố
    for (int k = 0; k < 4; k++)
    {
        float a = M_PI / 4.0f + ((float)k * M_PI) / 2.0f;
        float x1 = cosf(a) * 150.0f * z;
        float y1 = ring_cy + sinf(a) * 150.0f * z;
        float x2 = cosf(a) * 178.0f * z;
        float y2 = ring_cy + sinf(a) * 178.0f * z;

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, x1, y1);
        rr_renderer_line_to(r, x2, y2);
        rr_renderer_set_line_width(r, 6.4f * z);
        rr_renderer_set_stroke(r, 0xff2e2e2e);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, x1, y1);
        rr_renderer_line_to(r, x2, y2);
        rr_renderer_set_line_width(r, 3.0f * z);
        rr_renderer_set_stroke(r, 0xff3e3e3e);
        rr_renderer_stroke(r);
    }

    // 5. Các đống Petal nguyên liệu và mảnh vỡ phế liệu rèn
    static const uint8_t pile1[4] = { rr_petal_id_rock, rr_petal_id_shell, rr_petal_id_fossil, rr_petal_id_bone };
    static const uint8_t pile2[4] = { rr_petal_id_leaf, rr_petal_id_stinger, rr_petal_id_fangs, rr_petal_id_mint };
    static const uint8_t pile3[4] = { rr_petal_id_sand, rr_petal_id_gravel, rr_petal_id_wax, rr_petal_id_honeybee_egg };
    static const uint8_t pile4[4] = { rr_petal_id_ant_egg, rr_petal_id_egg, rr_petal_id_cotton, rr_petal_id_berry };

    draw_petal_pile(r, -196.0f * z, -96.0f * z, z, pile1, 4, 1);
    draw_petal_pile(r,  196.0f * z, -96.0f * z, z, pile2, 4, 2);
    draw_petal_pile(r,  -70.0f * z,  238.0f * z, z, pile3, 4, 3);
    draw_petal_pile(r,   70.0f * z,  238.0f * z, z, pile4, 4, 4);

    draw_broken_spot(r, -392.0f * z, -190.0f * z, z, rr_petal_id_shell, rr_petal_id_bone, 3);
    draw_broken_spot(r,  505.0f * z,  -55.0f * z, z, rr_petal_id_rock, rr_petal_id_leaf, 8);
    draw_broken_spot(r, -498.0f * z,   60.0f * z, z, rr_petal_id_fangs, rr_petal_id_stinger, 5);
    draw_broken_spot(r,  390.0f * z,  236.0f * z, z, rr_petal_id_fossil, rr_petal_id_sponge, 11);
    draw_broken_spot(r, -372.0f * z,  240.0f * z, z, rr_petal_id_crest, rr_petal_id_mint, 14);
}

// ==============================================================================
// 4. VÒM LÒ NUNG ĐÁ CỔ PHÍA BẮC (NORTH FORGE HEARTH ARCH)
// ==============================================================================
static void draw_north_forge_hearth_arch(struct rr_renderer *r, float x, float y, float scale, float t)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_scale(r, scale);

    // 1. Nền bậc thềm đá bán nguyệt dưới chân Forger
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 62, 68);
    rr_renderer_set_fill(r, 0xff3b3b3b);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.5f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 62, 54);
    rr_renderer_set_fill(r, 0xff4a4a4a);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, 0xff2a2a2a);
    rr_renderer_stroke(r);

    // 2. Hai ống dẫn hơi rèn bằng sắt hai bên vòm lò
    for (int side = -1; side <= 1; side += 2)
    {
        struct rr_renderer_context_state pipe_st;
        rr_renderer_context_state_init(r, &pipe_st);
        rr_renderer_scale2(r, (float)side, 1.0f);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, 62, -26, 48, 18, 5);
        rr_renderer_set_fill(r, 0xff535353);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 3.5f);
        rr_renderer_set_stroke(r, 0xff222222);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, 80, -29, 10, 24, 3);
        rr_renderer_set_fill(r, 0xff9e9e9e);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.8f);
        rr_renderer_set_stroke(r, 0xff222222);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 114, -17, 14);
        rr_renderer_set_fill(r, 0xff424242);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 3.5f);
        rr_renderer_set_stroke(r, 0xff222222);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 114, -17, 7);
        rr_renderer_set_fill(r, 0xff1e1e1e);
        rr_renderer_fill(r);

        rr_renderer_context_state_free(r, &pipe_st);
    }

    // 3. Khối vòm đá lò rèn chính
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -78, 22);
    rr_renderer_line_to(r, -84, -22);
    rr_renderer_line_to(r, -56, -54);
    rr_renderer_line_to(r, 56, -54);
    rr_renderer_line_to(r, 84, -22);
    rr_renderer_line_to(r, 78, 22);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff474747);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.8f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    // 4. Hốc lò rèn có song sắt trắng xám
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -42, -34, 84, 44, 12);
    rr_renderer_set_fill(r, 0xff1f1f1f);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, 0xff2e2e2e);
    rr_renderer_stroke(r);

    // Hơi nóng bốc lên nhẹ nhàng bên trong hốc
    for (int i = 0; i < 4; i++)
    {
        float phase = fmodf(t * 0.9f + (float)i * 0.25f, 1.0f);
        float wy = 10.0f - phase * 42.0f;
        float wx = ((float)i - 1.5f) * 18.0f + sinf(t * 2.5f + (float)i) * 4.0f;
        float wr = (1.0f - phase) * 14.0f + 5.0f;

        rr_renderer_begin_path(r);
        rr_renderer_arc(r, wx, wy, wr);
        rr_renderer_set_fill(r, (i % 2 == 0) ? 0x38ffffff : 0x40b4b4b4);
        rr_renderer_fill(r);
    }

    // Song sắt lò rèn
    for (float bx = -28.0f; bx <= 28.0f; bx += 14.0f)
    {
        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, bx - 2.5f, -33, 5, 42, 2);
        rr_renderer_set_fill(r, 0xff7a7a7a);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.0f);
        rr_renderer_set_stroke(r, 0xff1e1e1e);
        rr_renderer_stroke(r);
    }

    // 5. Viên đá đỉnh vòm khắc biểu tượng Đe Rèn Trắng
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -22, -60);
    rr_renderer_line_to(r, 22, -60);
    rr_renderer_line_to(r, 17, -30);
    rr_renderer_line_to(r, -17, -30);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff6e6e6e);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.6f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    // Biểu tượng đe rèn trắng
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -10, -48);
    rr_renderer_line_to(r, 10, -48);
    rr_renderer_line_to(r, 6, -42);
    rr_renderer_line_to(r, 9, -37);
    rr_renderer_line_to(r, -9, -37);
    rr_renderer_line_to(r, -6, -42);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

// ==============================================================================
// 5. CỘT ĐÁ RUNE, THÙNG NƯỚC TÔI KIM LOẠI VÀ ĐÁ QUẶNG THÔ
// ==============================================================================
static void draw_stone_pillar(struct rr_renderer *r, float x, float y, float radius, float rot)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, rot);

    int sides = 8;
    rr_renderer_begin_path(r);
    for (int i = 0; i < sides; i++)
    {
        float a = ((float)i * 2.0f * M_PI) / (float)sides + M_PI / 8.0f;
        float px = cosf(a) * radius * 1.15f;
        float py = sinf(a) * radius * 1.15f;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff383838);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, 0xff1f1f1f);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, radius * 0.88f);
    rr_renderer_set_fill(r, 0xff535353);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, radius * 0.56f);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_stroke(r, 0xffcccccc);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, radius * 0.26f);
    rr_renderer_set_fill(r, 0xff8a8a8a);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.8f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    draw_rivet(r, 0, 0, radius * 0.11f, 0xffffffff, 0xff222222);

    rr_renderer_context_state_free(r, &st);
}

static void draw_stone_quench_trough(struct rr_renderer *r, float x, float y, float scale, float t)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_scale(r, scale);

    // Thân máng đá
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -34, -58, 68, 116, 12);
    rr_renderer_set_fill(r, 0xff535353);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    // Đai sắt gia cố
    for (float by = -34.0f; by <= 34.0f; by += 68.0f)
    {
        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, -37, by - 5, 74, 10, 3);
        rr_renderer_set_fill(r, 0xff7a7a7a);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.8f);
        rr_renderer_set_stroke(r, 0xff222222);
        rr_renderer_stroke(r);
        draw_rivet(r, -28, by, 2.5f, 0xffe0e0e0, 0xff222222);
        draw_rivet(r,  28, by, 2.5f, 0xffe0e0e0, 0xff222222);
    }

    // Lòng nước
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -22, -46, 44, 92, 7);
    rr_renderer_set_fill(r, 0xff3a3a3a);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    // Gợn sóng nước tôi kim loại
    float r1 = 8.0f + fmodf(t * 12.0f, 14.0f);
    float r2 = 6.0f + fmodf((t + 0.6f) * 12.0f, 14.0f);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, 0xffbdbdbd);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -4, -16, r1);
    rr_renderer_stroke(r);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 5, 18, r2);
    rr_renderer_stroke(r);

    // Kẹp rèn gác mép máng nước
    struct rr_renderer_context_state tong_st;
    rr_renderer_context_state_init(r, &tong_st);
    rr_renderer_translate(r, 4, -2);
    rr_renderer_rotate(r, -0.32f);

    rr_renderer_set_line_width(r, 5.5f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -26, -6); rr_renderer_line_to(r, 18, 5);
    rr_renderer_move_to(r, -26,  6); rr_renderer_line_to(r, 18, -5);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 2.6f);
    rr_renderer_set_stroke(r, 0xffcccccc);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -26, -6); rr_renderer_line_to(r, 18, 5);
    rr_renderer_move_to(r, -26,  6); rr_renderer_line_to(r, 18, -5);
    rr_renderer_stroke(r);

    draw_rivet(r, 2, 0, 2.8f, 0xffffffff, 0xff222222);
    rr_renderer_context_state_free(r, &tong_st);

    rr_renderer_context_state_free(r, &st);
}

static void draw_raw_ore_stack(struct rr_renderer *r, float x, float y, float scale)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_scale(r, scale);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 6, 46);
    rr_renderer_set_fill(r, 0xff383838);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_set_stroke(r, 0xff202020);
    rr_renderer_stroke(r);

    float rocks[3][3] = {
        { -2.0f, -18.0f, 17.0f },
        { -16.0f, 18.0f, 22.0f },
        {  16.0f, 22.0f, 18.0f }
    };

    for (int k = 0; k < 3; k++)
    {
        float rx = rocks[k][0];
        float ry = rocks[k][1];
        float rad = rocks[k][2];

        struct rr_renderer_context_state rk_st;
        rr_renderer_context_state_init(r, &rk_st);
        rr_renderer_translate(r, rx, ry);

        int sides = 6;
        rr_renderer_begin_path(r);
        for (int i = 0; i < sides; i++)
        {
            float a = ((float)i * 2.0f * M_PI) / (float)sides + 0.2f;
            float r_val = rad * (i % 2 == 0 ? 1.05f : 0.88f);
            float px = cosf(a) * r_val;
            float py = sinf(a) * r_val;
            if (i == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, 0xff585858);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 3.4f);
        rr_renderer_set_stroke(r, 0xff222222);
        rr_renderer_stroke(r);

        // Vết nứt tinh thể sáng
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -rad * 0.35f, -rad * 0.15f);
        rr_renderer_line_to(r, 0, -rad * 0.55f);
        rr_renderer_line_to(r, rad * 0.38f, -rad * 0.1f);
        rr_renderer_line_to(r, 0, rad * 0.25f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.0f);
        rr_renderer_set_stroke(r, 0xff222222);
        rr_renderer_stroke(r);

        rr_renderer_context_state_free(r, &rk_st);
    }

    rr_renderer_context_state_free(r, &st);
}

// ==============================================================================
// 6. DÂY LEO VÀ LÁ
// ==============================================================================
static void draw_vine_leaf(struct rr_renderer *r, float x, float y, float ang, float len,
                           uint32_t fill, uint32_t stroke, float z)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, ang);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, 0);
    rr_renderer_quadratic_curve_to(r, len * 0.45f, -len * 0.52f, len, 0);
    rr_renderer_quadratic_curve_to(r, len * 0.45f,  len * 0.52f, 0, 0);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, fill);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.2f * z);
    rr_renderer_set_stroke(r, stroke);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, len * 0.14f, 0);
    rr_renderer_line_to(r, len * 0.70f, 0);
    rr_renderer_set_line_width(r, 1.3f * z);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

static void draw_vine_segment(struct rr_renderer *r, float p1x, float p1y, float p2x, float p2y,
                              float width, uint32_t seed, float t, float z)
{
    forge_srand(seed);
    float dx = p2x - p1x;
    float dy = p2y - p1y;
    float dist = sqrtf(dx * dx + dy * dy);
    float ang = atan2f(dy, dx);

    // Vẽ thân dây leo
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_stroke(r, 0xff2c7516);
    rr_renderer_set_line_width(r, width * z + 3.0f * z);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p1x, p1y);
    rr_renderer_line_to(r, p2x, p2y);
    rr_renderer_stroke(r);

    rr_renderer_set_stroke(r, 0xff3fa326);
    rr_renderer_set_line_width(r, width * z);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, p1x, p1y);
    rr_renderer_line_to(r, p2x, p2y);
    rr_renderer_stroke(r);

    // Lá mọc 2 bên thân
    int leaf_count = (int)(dist / (18.0f * z));
    if (leaf_count > 6) leaf_count = 6;
    for (int i = 0; i < leaf_count; i++)
    {
        float ratio = ((float)i + 0.5f) / (float)leaf_count;
        float lx = p1x + dx * ratio;
        float ly = p1y + dy * ratio;
        float side = (i % 2 == 0) ? 1.0f : -1.0f;
        float leaf_len = (10.0f + forge_rand() * 5.0f) * z;
        uint8_t wither = (forge_rand() < 0.25f);
        uint32_t l_fill = wither ? 0xffa3a02f : 0xff46b52a;
        uint32_t l_strk = wither ? 0xff6e6c1b : 0xff2c7516;
        float leaf_ang = ang + side * (0.8f + sinf(t + (float)i) * 0.1f);

        draw_vine_leaf(r, lx, ly, leaf_ang, leaf_len, l_fill, l_strk, z);
    }
}

// ==============================================================================
// 7. BỐN TRỤ NGUYÊN TỐ (FIRE, ICE, LIGHTNING, EARTH)
// ==============================================================================
static void draw_element_emblem(struct rr_renderer *r, float x, float y, float radius, int type, float t, uint8_t active)
{
    int sides_map[4] = { 6, 5, 4, 8 }; // Ice=6, Fire=5, Lightning=4, Earth=8
    int sides = sides_map[type % 4];

    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);

    // Đế đa giác ngoài
    rr_renderer_begin_path(r);
    for (int i = 0; i < sides; i++)
    {
        float a = -M_PI * 0.5f + ((float)i * 2.0f * M_PI) / (float)sides;
        float px = cosf(a) * radius * 1.12f;
        float py = sinf(a) * radius * 1.12f;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff3a3a3a);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, radius * 0.17f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_stroke(r);

    // Đa giác trong
    rr_renderer_begin_path(r);
    for (int i = 0; i < sides; i++)
    {
        float a = -M_PI * 0.5f + ((float)i * 2.0f * M_PI) / (float)sides;
        float px = cosf(a) * radius * 0.84f;
        float py = sinf(a) * radius * 0.84f;
        if (i == 0) rr_renderer_move_to(r, px, py);
        else rr_renderer_line_to(r, px, py);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff4d4d4d);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, radius * 0.10f);
    rr_renderer_set_stroke(r, active ? 0xffffffff : 0xff2a2a2a);
    rr_renderer_stroke(r);

    // Vẽ Petal nguyên tố bên trong
    uint8_t elem_petals[4] = {
        rr_petal_id_snowflake, // 0 = Ice
        rr_petal_id_fireball,  // 1 = Fire
        rr_petal_id_lightning, // 2 = Lightning
        rr_petal_id_rock       // 3 = Earth (Boulder/Rock)
    };

    struct rr_renderer_context_state pet_st;
    rr_renderer_context_state_init(r, &pet_st);
    float rot = (active ? t * 3.2f : t * 0.6f) * (type == 1 ? -1.0f : 1.0f);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, (radius * 0.62f) / 10.0f);
    rr_renderer_draw_static_petal(r, elem_petals[type % 4], rr_rarity_id_common, 0);
    rr_renderer_context_state_free(r, &pet_st);

    rr_renderer_context_state_free(r, &st);
}

// ==============================================================================
// 8. BÀN ĐE RÈN TRUNG TÂM (12 CẠNH + ĐE TOP-DOWN + LÕI LÒ + 5 KHE PETAL)
// ==============================================================================
static void draw_forge_core(struct rr_renderer *r, float t, uint8_t active, float prog)
{
    float pulse = sinf(t * (3.2f + 16.0f * prog)) * 0.5f + 0.5f;

    // Lõi đỏ cam nóng bỏng
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 40);
    rr_renderer_set_fill(r, active ? 0xffd63a10 : 0xffa8280c);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.4f);
    rr_renderer_set_stroke(r, 0xff1e1e1e);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 31);
    rr_renderer_set_fill(r, active ? 0xffff5a1a : 0xffe8420f);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_stroke(r, active ? 0xffd63a10 : 0xffb52a0c);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 19.0f + pulse * (3.0f + 9.0f * prog));
    rr_renderer_set_fill(r, active ? 0xffffa23a : 0xffff7a1f);
    rr_renderer_fill(r);

    // 4 Miếng giáp kim loại có đinh tán ở 4 góc chéo
    for (int i = 0; i < 4; i++)
    {
        float a = M_PI / 4.0f + ((float)i * M_PI) / 2.0f;
        float half = 0.42f;

        rr_renderer_begin_path(r);
        rr_renderer_partial_arc(r, 0, 0, 47, a - half, a + half, 0);
        rr_renderer_partial_arc(r, 0, 0, 33, a + half, a - half, 1);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, 0xff666666);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 3.2f);
        rr_renderer_set_stroke(r, 0xff1e1e1e);
        rr_renderer_stroke(r);

        draw_rivet(r, cosf(a) * 40.0f, sinf(a) * 40.0f, 2.4f, 0xffe0e0e0, 0xff1e1e1e);
    }
}

static void draw_forge_petal_slot(struct rr_renderer *r, float x, float y, float slot_size,
                                  uint8_t rarity, uint8_t petal_id, float wobble)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);

    float half = slot_size * 0.5f;

    // Đế đá tròn dưới khe
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, half * 1.25f);
    rr_renderer_set_fill(r, 0xff404040);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, 0xff242424);
    rr_renderer_stroke(r);

    // 4 chấu kẹp ở 4 góc
    for (int i = 0; i < 4; i++)
    {
        struct rr_renderer_context_state ch_st;
        rr_renderer_context_state_init(r, &ch_st);
        rr_renderer_rotate(r, (float)i * M_PI * 0.5f + M_PI * 0.25f);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, half * 0.92f, -4.5f, 7.0f, 9.0f, 2.0f);
        rr_renderer_set_fill(r, 0xff757575);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.2f);
        rr_renderer_set_stroke(r, 0xff242424);
        rr_renderer_stroke(r);

        rr_renderer_context_state_free(r, &ch_st);
    }

    // Khung viền Rarity BO GÓC mượt mà chuẩn florr.io (Hyper / Omega)
    draw_florr_petal_slot_bg(r, 0, 0, slot_size, rarity);

    // Vẽ cánh hoa tĩnh nằm bên trong khe
    struct rr_renderer_context_state pet_st;
    rr_renderer_context_state_init(r, &pet_st);
    rr_renderer_rotate(r, wobble);
    rr_renderer_scale(r, (slot_size * 0.32f) / 10.0f);
    rr_renderer_draw_static_petal(r, petal_id, rarity, 0);
    rr_renderer_context_state_free(r, &pet_st);

    rr_renderer_context_state_free(r, &st);
}

static void draw_empty_socket(struct rr_renderer *r, float x, float y)
{
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, x, y, 16.0f);
    rr_renderer_set_fill(r, 0xff2e2e2e);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, 0xff1b1b1b);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, x, y, 8.0f);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, 0xff666666);
    rr_renderer_stroke(r);
}

static void draw_detailed_forge_altar_and_anvil(struct rr_renderer *r, float x, float y,
                                                float scale, float t, struct rr_game *game)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_scale(r, scale);

    // --- TẦNG 1: ĐẾ ĐÁ CỔ 12 CẠNH ---
    float outer_r = 114.0f;
    int sides = 12;
    rr_renderer_begin_path(r);
    for (int i = 0; i < sides; i++)
    {
        float a0 = ((float)i * 2.0f * M_PI) / (float)sides;
        float a1 = (((float)i + 1.0f) * 2.0f * M_PI) / (float)sides;
        float aMid = (a0 + a1) * 0.5f;
        float p0x = cosf(a0) * outer_r;
        float p0y = sinf(a0) * outer_r;
        if (i == 0) rr_renderer_move_to(r, p0x, p0y);
        else rr_renderer_line_to(r, p0x, p0y);

        if (i % 3 == 1)
        {
            float n1x = cosf(aMid - 0.05f) * outer_r;
            float n1y = sinf(aMid - 0.05f) * outer_r;
            float nInX = cosf(aMid) * (outer_r - 8.0f);
            float nInY = sinf(aMid) * (outer_r - 8.0f);
            float n2x = cosf(aMid + 0.05f) * outer_r;
            float n2y = sinf(aMid + 0.05f) * outer_r;
            rr_renderer_line_to(r, n1x, n1y);
            rr_renderer_line_to(r, nInX, nInY);
            rr_renderer_line_to(r, n2x, n2y);
        }
    }
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff3b3b3b);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.0f);
    rr_renderer_set_stroke(r, 0xff1e1e1e);
    rr_renderer_stroke(r);

    // 4 Ngàm kẹp sắt đinh tán ở 4 góc chéo
    for (int i = 0; i < 4; i++)
    {
        struct rr_renderer_context_state clamp_st;
        rr_renderer_context_state_init(r, &clamp_st);
        rr_renderer_rotate(r, (float)i * M_PI * 0.5f + M_PI * 0.25f);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, outer_r - 18.0f, -14.0f, 24.0f, 28.0f, 5.0f);
        rr_renderer_set_fill(r, 0xff666666);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 3.5f);
        rr_renderer_set_stroke(r, 0xff1e1e1e);
        rr_renderer_stroke(r);

        draw_rivet(r, outer_r - 9.0f, -7.0f, 2.6f, 0xffe0e0e0, 0xff1e1e1e);
        draw_rivet(r, outer_r - 9.0f,  7.0f, 2.6f, 0xffe0e0e0, 0xff1e1e1e);

        rr_renderer_context_state_free(r, &clamp_st);
    }

    // --- TẦNG 2: THỀM ĐÁ XÁM ---
    float mid_r = 96.0f;
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, mid_r);
    rr_renderer_set_fill(r, 0xff4a4a4a);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_set_stroke(r, 0xff242424);
    rr_renderer_stroke(r);

    // --- TẦNG 3: VÒNG MẠCH RUNE TRẮNG-XÁM NỐI 5 KHE PETAL ---
    float slot_orbit_r = 74.0f;
    float rot_offset = M_PI * 0.5f;

    uint8_t craft_active = (game && game->forge_anim.active);
    float craft_elapsed = craft_active ? (game->daily_streak.local_timer - game->forge_anim.start_time) : 0.0f;
    float craft_prog = craft_active ? forge_clamp(craft_elapsed / 3.0f, 0.0f, 1.0f) : 0.0f;

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, slot_orbit_r);
    rr_renderer_set_line_width(r, 9.0f);
    rr_renderer_set_stroke(r, 0xff2b2b2b);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, slot_orbit_r);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, craft_active ? 0xffffffff : 0xffbdbdbd);
    rr_renderer_stroke(r);

    for (int i = 0; i < 5; i++)
    {
        float a = rot_offset + ((float)i * 2.0f * M_PI) / 5.0f;
        struct rr_renderer_context_state line_st;
        rr_renderer_context_state_init(r, &line_st);
        rr_renderer_rotate(r, a);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 28, 0);
        rr_renderer_line_to(r, slot_orbit_r, 0);
        rr_renderer_set_line_width(r, 8.5f);
        rr_renderer_set_stroke(r, 0xff262626);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 28, 0);
        rr_renderer_line_to(r, slot_orbit_r, 0);
        rr_renderer_set_line_width(r, 3.2f);
        rr_renderer_set_stroke(r, craft_active ? 0xffffffff : 0xffd6d6d6);
        rr_renderer_stroke(r);

        rr_renderer_context_state_free(r, &line_st);
    }

    // --- TẦNG 4: LÒNG ĐĨA TRUNG TÂM VÀ LÕI NHIỆT ---
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 48);
    rr_renderer_set_fill(r, 0xff383838);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, 0xff1e1e1e);
    rr_renderer_stroke(r);

    draw_forge_core(r, t, craft_active, craft_prog);

    // --- TẦNG 5: ĐE RÈN TOP-DOWN CHUẨN ---
    struct rr_renderer_context_state anvil_st;
    rr_renderer_context_state_init(r, &anvil_st);
    rr_renderer_scale(r, 0.76f);

    // Đế đe chữ nhật bo góc
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -42, -28, 84, 56, 12);
    rr_renderer_set_fill(r, 0xff535353);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.2f);
    rr_renderer_set_stroke(r, 0xff242424);
    rr_renderer_stroke(r);

    // Thân đe xám sáng
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -54, 0);
    rr_renderer_quadratic_curve_to(r, -38, -18, -18, -20);
    rr_renderer_line_to(r, 38, -20);
    rr_renderer_line_to(r, 48, -14);
    rr_renderer_line_to(r, 48, 14);
    rr_renderer_line_to(r, 38, 20);
    rr_renderer_line_to(r, -18, 20);
    rr_renderer_quadratic_curve_to(r, -38, 18, -54, 0);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xffcccccc);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.2f);
    rr_renderer_set_stroke(r, 0xff242424);
    rr_renderer_stroke(r);

    // Mặt đe trắng
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -16, -13, 44, 26, 5);
    rr_renderer_set_fill(r, craft_active ? 0xffffffff : 0xffe8e8e8);
    rr_renderer_fill(r);

    // Lỗ vuông Hardy Hole
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, 18, -5, 9, 10, 2);
    rr_renderer_set_fill(r, 0xff3d3d3d);
    rr_renderer_fill(r);

    rr_renderer_context_state_free(r, &anvil_st);

    // --- TẦNG 6: 5 KHE PETAL & ANIMATION XOAY ---
    static const uint8_t s_default_forge_petals[5] = {
        rr_petal_id_snowflake, // 0 = Băng (snowflake)
        rr_petal_id_fireball,  // 1 = Hỏa (fireball)
        rr_petal_id_lightning, // 2 = Lôi (lightning)
        rr_petal_id_rock,      // 3 = Địa (boulder)
        rr_petal_id_iris       // 4 = Cầu vồng (elemental)
    };

    uint8_t current_petal = (game && game->forge_anim.petal_id > 0)
                                ? game->forge_anim.petal_id
                                : ((game && game->forge_selected_petal_id > 0) ? game->forge_selected_petal_id : 0);

    // Vòng tiến trình 3 giây xung quanh đe khi đang rèn
    if (craft_active)
    {
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 0, 0, 126);
        rr_renderer_set_line_width(r, 3.4f);
        rr_renderer_set_stroke(r, 0x30ffffff);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_partial_arc(r, 0, 0, 126, -M_PI * 0.5f, -M_PI * 0.5f + 2.0f * M_PI * craft_prog, 0);
        rr_renderer_set_line_width(r, 4.6f);
        rr_renderer_set_stroke(r, 0xffffffff);
        rr_renderer_stroke(r);
    }

    float since_finish = (game) ? (game->daily_streak.local_timer - s_last_finish_time) : 999.0f;
    uint8_t slots_empty = craft_active || (since_finish >= 0.0f && since_finish < 2.15f);

    // 5 khe cắm: khi nghỉ hiện cánh hoa Hyper, khi rèn hoặc đang hiện thành phẩm thì trống
    for (int i = 0; i < 5; i++)
    {
        float a = rot_offset + ((float)i * 2.0f * M_PI) / 5.0f;
        float sx = cosf(a) * slot_orbit_r;
        float sy = sinf(a) * slot_orbit_r;

        if (!slots_empty)
        {
            float wob = sinf(t * 1.5f + (float)i * 1.2f) * 0.25f;
            uint8_t p_id = (current_petal > 0) ? current_petal : s_default_forge_petals[i % 5];
            draw_forge_petal_slot(r, sx, sy, 28.0f, rr_rarity_id_hyper, p_id, wob);
        }
        else
        {
            draw_empty_socket(r, sx, sy);
        }
    }

    // 5 Cánh hoa xoay quanh lõi khi đang rèn (từ 0 đến 3.0s)
    if (craft_active)
    {
        float u_val = forge_clamp(craft_elapsed / 2.6f, 0.0f, 1.0f);
        float omega = 1.2f + 16.0f * u_val * u_val;
        float spin = 1.2f * craft_elapsed + 13.9f * u_val * u_val * u_val;

        float rad = 60.0f;
        if (craft_elapsed < 0.35f)
            rad = forge_lerp(74.0f, 60.0f, forge_ease_out(craft_elapsed / 0.35f));
        else if (craft_elapsed < 2.35f)
            rad = 60.0f + sinf(craft_elapsed * 5.0f) * 2.5f * forge_clamp(craft_elapsed / 1.2f, 0.0f, 1.0f);
        else
        {
            float spiral_u = forge_clamp((craft_elapsed - 2.35f) / 0.65f, 0.0f, 1.0f);
            rad = forge_lerp(60.0f, 0.0f, spiral_u * spiral_u);
        }

        float p_scale = (craft_elapsed < 2.35f) ? 1.0f : forge_lerp(1.0f, 0.45f, (craft_elapsed - 2.35f) / 0.65f);
        float sz = forge_lerp(8.7f, 11.5f, forge_clamp(craft_elapsed / 0.35f, 0.0f, 1.0f)) * p_scale;

        int ghosts = (omega > 5.0f) ? 3 : 0;
        float ghost_alpha[4] = { 1.0f, 0.30f, 0.20f, 0.12f };
        uint8_t spin_petal = (current_petal > 0) ? current_petal : rr_petal_id_fossil;

        for (int i = 0; i < 5; i++)
        {
            float base_ang = rot_offset + ((float)i * 2.0f * M_PI) / 5.0f;
            for (int g = ghosts; g >= 0; g--)
            {
                float ang = base_ang + spin - (float)g * 0.085f * (omega / 10.0f);
                float px = cosf(ang) * rad;
                float py = sinf(ang) * rad;

                struct rr_renderer_context_state orb_st;
                rr_renderer_context_state_init(r, &orb_st);
                rr_renderer_translate(r, px, py);
                rr_renderer_rotate(r, ang * 0.5f + M_PI * 0.5f);
                rr_renderer_scale(r, sz / 10.0f);
                rr_renderer_set_global_alpha(r, ghost_alpha[g] * orb_st.global_alpha);
                rr_renderer_draw_static_petal(r, spin_petal, rr_rarity_id_hyper, 0);
                rr_renderer_context_state_free(r, &orb_st);
            }
        }

        // Chớp sáng trắng ở lõi chuẩn bị cho búa giáng
        if (craft_elapsed > 2.6f)
        {
            float flash_r = forge_lerp(0.0f, 24.0f, (craft_elapsed - 2.6f) / 0.4f);
            rr_renderer_begin_path(r);
            rr_renderer_arc(r, 0, 0, flash_r);
            rr_renderer_set_fill(r, 0xe6ffffff);
            rr_renderer_fill(r);
        }
    }

    // --- TẦNG 7: PETAL OMEGA THÀNH PHẨM XUẤT HIỆN SAU KHI RÈN ---
    if (s_prev_craft_active && !craft_active && game)
    {
        s_last_finish_time = game->daily_streak.local_timer;
    }
    s_prev_craft_active = craft_active;

    if (game)
    {
        if (since_finish >= 0.0f && since_finish < 2.6f)
        {
            // 1. Vòng sóng xung kích (Shockwave)
            float sw_rad = 10.0f + since_finish * 230.0f;
            if (sw_rad <= 135.0f)
            {
                float sw_alpha = forge_clamp(1.0f - since_finish * 1.65f, 0.0f, 1.0f);
                rr_renderer_begin_path(r);
                rr_renderer_arc(r, 0, 0, sw_rad);
                rr_renderer_set_line_width(r, 5.5f);
                uint32_t sw_color = ((uint32_t)(sw_alpha * 255.0f) << 24) | 0x00ffffff;
                rr_renderer_set_stroke(r, sw_color);
                rr_renderer_stroke(r);
            }

            // 2. Petal Omega thành phẩm bật lên
            float pop = forge_ease_out_back(since_finish / 0.38f);
            float fade = (since_finish > 2.0f) ? forge_clamp((2.6f - since_finish) / 0.6f, 0.0f, 1.0f) : 1.0f;

            struct rr_renderer_context_state res_st;
            rr_renderer_context_state_init(r, &res_st);
            rr_renderer_scale(r, pop);
            rr_renderer_set_global_alpha(r, fade * res_st.global_alpha);

            uint8_t out_petal = (current_petal > 0) ? current_petal : rr_petal_id_fossil;
            draw_forge_petal_slot(r, 0, 0, 44.0f, rr_rarity_id_omega, out_petal, 0.0f);

            rr_renderer_context_state_free(r, &res_st);

            // 3. Text chúc mừng nổi lên phía trên
            if (since_finish < 1.8f)
            {
                float ft_alpha = forge_clamp(1.0f - (since_finish / 1.8f), 0.0f, 1.0f);
                float ft_y = 100.0f - since_finish * 35.0f;
                uint32_t txt_color = ((uint32_t)(ft_alpha * 255.0f) << 24) | 0x00ffffff;
                draw_florr_text(r, "FORGED SUCCESSFULLY! +1 OMEGA PETAL", 0, ft_y, 14.5f, txt_color, 4.0f);
            }
        }
    }

    rr_renderer_context_state_free(r, &st);
}

// ==============================================================================
// 9. BÚA MJÖLNIR & FORGER NPC
// ==============================================================================
static void draw_npc_mjolnir(struct rr_renderer *r, float side_dir, float hammer_ang, float reach, float tgt_x, float tgt_y)
{
    float wx = 31.5f;
    float wy = 3.5f;
    float ang = hammer_ang + 0.30f;

    float grip_y = 13.5f;
    float k_scale = 1.05f;
    float l_arm = (grip_y + 10.0f) * k_scale;

    if (reach > 0.0f)
    {
        float th = M_PI + 0.2f;
        float sx = tgt_x - l_arm * sinf(th);
        float sy = tgt_y + l_arm * cosf(th);
        wx = forge_lerp(wx, sx, reach);
        wy = forge_lerp(wy, sy, reach);
        ang = forge_lerp(ang, th, reach);
    }

    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, side_dir * wx, wy);
    rr_renderer_scale2(r, side_dir, 1.0f);
    rr_renderer_rotate(r, ang);
    rr_renderer_scale(r, k_scale);
    rr_renderer_translate(r, 0, -grip_y);

    // Cán búa bằng gỗ sồi
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -4.5f, -1.5f);
    rr_renderer_line_to(r,  4.5f, -1.5f);
    rr_renderer_line_to(r,  3.8f, 22.5f);
    rr_renderer_line_to(r, -3.8f, 22.5f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff654a19);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, 0xff3a270f);
    rr_renderer_stroke(r);

    // Quấn da cán búa
    rr_renderer_set_line_width(r, 1.4f);
    rr_renderer_set_stroke(r, 0xffa07a3c);
    for (float y_band = 4.0f; y_band < 20.0f; y_band += 3.5f)
    {
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -3.8f, y_band + 1.2f);
        rr_renderer_line_to(r,  3.8f, y_band - 1.2f);
        rr_renderer_stroke(r);
    }

    // Đầu búa Mjölnir bằng thép xám
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -15.5f, -18.5f, 31.0f, 17.0f, 4.0f);
    rr_renderer_set_fill(r, 0xff666666);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_stroke(r, 0xff383838);
    rr_renderer_stroke(r);

    // Mặt trong đầu búa
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -13.5f, -16.5f, 27.0f, 13.0f, 2.5f);
    rr_renderer_set_fill(r, 0xff808080);
    rr_renderer_fill(r);

    // Đĩa tròn trung tâm
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, -10.0f, 6.8f);
    rr_renderer_set_fill(r, 0xff666666);
    rr_renderer_fill(r);

    // Ngôi sao 10 cánh màu ngọc lam rực sáng
    int star_pts = 10;
    rr_renderer_begin_path(r);
    for (int i = 0; i < star_pts * 2; i++)
    {
        float a = ((float)i * M_PI) / (float)star_pts;
        float r_len = (i % 2 == 0) ? 5.6f : 2.7f;
        float sx = cosf(a) * r_len;
        float sy = -10.0f + sinf(a) * r_len;
        if (i == 0) rr_renderer_move_to(r, sx, sy);
        else rr_renderer_line_to(r, sx, sy);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff3df2f2);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 0.8f);
    rr_renderer_set_stroke(r, 0xff00c2c2);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);

    // Bàn tay tròn của Forger NPC nắm cán búa
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, side_dir * wx, wy, 5.6f);
    rr_renderer_set_fill(r, 0xff666666);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.6f);
    rr_renderer_set_stroke(r, 0xff383838);
    rr_renderer_stroke(r);
}

static void draw_forger_npc(struct rr_renderer *r, float x, float y, float radius, float t,
                            float hammer_reach, float strike_angle, float tgt_x, float tgt_y)
{
    float scale = radius / 25.0f;

    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_scale(r, scale);

    // 1. Vành 20 răng cưa tam giác (#535353)
    int teeth = 20;
    float gear_rot = t * 0.8f;
    struct rr_renderer_context_state gear_st;
    rr_renderer_context_state_init(r, &gear_st);
    rr_renderer_rotate(r, gear_rot);

    rr_renderer_begin_path(r);
    for (int i = 0; i < teeth * 2; i++)
    {
        float r_rad = (i % 2 == 0) ? 30.2f : 27.6f;
        float a = ((float)i * M_PI) / (float)teeth;
        float gx = cosf(a) * r_rad;
        float gy = sinf(a) * r_rad;
        if (i == 0) rr_renderer_move_to(r, gx, gy);
        else rr_renderer_line_to(r, gx, gy);
    }
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff535353);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.2f);
    rr_renderer_set_stroke(r, 0xff3b3b3b);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &gear_st);

    // 2. Thân tròn xám (#666666) R = 25.0f
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 25.0f);
    rr_renderer_set_fill(r, 0xff666666);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_set_stroke(r, 0xff404040);
    rr_renderer_stroke(r);

    // 3. Mắt đen giận dữ từ RenderFlower.c
    // Mắt trái
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -7.0f, -5.0f, 3.25f, 6.5f);
    rr_renderer_set_fill(r, 0xff050505);
    rr_renderer_fill(r);

    // Con ngươi trắng mắt trái
    struct rr_renderer_context_state eye_l_st;
    rr_renderer_context_state_init(r, &eye_l_st);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -7.0f, -5.0f, 3.0f, 6.0f);
    rr_renderer_clip(r);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -6.0f, -6.2f, 3.0f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &eye_l_st);

    // Mắt phải
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 7.0f, -5.0f, 3.25f, 6.5f);
    rr_renderer_set_fill(r, 0xff050505);
    rr_renderer_fill(r);

    // Con ngươi trắng mắt phải
    struct rr_renderer_context_state eye_r_st;
    rr_renderer_context_state_init(r, &eye_r_st);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 7.0f, -5.0f, 3.0f, 6.0f);
    rr_renderer_clip(r);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 8.0f, -6.2f, 3.0f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &eye_r_st);

    // Đường miệng giận dữ
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_width(r, 1.85f);
    rr_renderer_set_stroke(r, 0xff050505);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -6.0f, 10.0f);
    rr_renderer_quadratic_curve_to(r, 0, 4.2f, 6.0f, 10.0f);
    rr_renderer_stroke(r);

    // Chân mày tam giác sắc lẹm
    struct rr_renderer_context_state brow_st;
    rr_renderer_context_state_init(r, &brow_st);
    rr_renderer_translate(r, 0, -12.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -12.0f, 0);
    rr_renderer_line_to(r,  12.0f, 0);
    rr_renderer_line_to(r,   0.0f, 6.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff666666);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &brow_st);

    // 4. Tay phải cầm búa Mjölnir
    draw_npc_mjolnir(r, 1.0f, strike_angle, hammer_reach, tgt_x, tgt_y);

    rr_renderer_context_state_free(r, &st);
}

// ==============================================================================
// 10. BẢNG TÊN, NÚT [E] VÀ BONG BÓNG LỜI THOẠI TIẾNG ANH (OVERHEAD CHAT)
// ==============================================================================
static void draw_forger_badge_and_speech(struct rr_renderer *r, float t, uint8_t craft_active, uint8_t near_player)
{
    // 1. Badge tên và nhãn [E]
    float badge_w = near_player ? 142.0f : 88.0f;
    float badge_h = 24.0f;
    float badge_y = -46.0f;

    struct rr_renderer_context_state bg_st;
    rr_renderer_context_state_init(r, &bg_st);
    rr_renderer_translate(r, 0, badge_y);

    // Nền tối bo tròn
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -badge_w * 0.5f, -badge_h * 0.5f, badge_w, badge_h, 6.0f);
    rr_renderer_set_fill(r, 0xdd1a1a1a);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, 0xff555555);
    rr_renderer_stroke(r);

    if (near_player)
    {
        // Phím [E] nổi bật
        float key_w = 17.0f;
        float key_h = 17.0f;
        float key_x = -badge_w * 0.5f + 14.0f;

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, key_x - key_w * 0.5f, -key_h * 0.5f, key_w, key_h, 3.5f);
        rr_renderer_set_fill(r, 0xffe6e6e6);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 1.5f);
        rr_renderer_set_stroke(r, 0xff222222);
        rr_renderer_stroke(r);

        rr_renderer_set_text_align(r, 1);
        rr_renderer_set_text_baseline(r, 1);
        rr_renderer_set_text_size(r, 11.0f);
        rr_renderer_set_fill(r, 0xff1a1a1a);
        rr_renderer_fill_text(r, "E", key_x, 0.5f);

        rr_renderer_set_text_align(r, 0);
        rr_renderer_set_text_size(r, 11.5f);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_fill_text(r, "Press [E] to Forge", key_x + key_w * 0.5f + 7.0f, 0.5f);
    }
    else
    {
        rr_renderer_set_text_align(r, 1);
        rr_renderer_set_text_baseline(r, 1);
        rr_renderer_set_text_size(r, 12.0f);
        rr_renderer_set_fill(r, 0xffe0e0e0);
        rr_renderer_fill_text(r, "Forger", 0, 0);
    }
    rr_renderer_context_state_free(r, &bg_st);

    // 2. Bong bóng thoại tự động trên đầu (Tự động xuống dòng & căn chỉnh kích thước động)
    char dialogue_text[160] = "The anvil is ready! Bring me 5 Hyper petals and I shall forge 1 Omega petal!";
    if (craft_active)
    {
        snprintf(dialogue_text, sizeof(dialogue_text), "Tempering the elements with Mjolnir... Hold steady!");
    }
    else
    {
        int cycle = ((int)(t / 6.0f)) % 5;
        switch (cycle)
        {
            case 0:
                snprintf(dialogue_text, sizeof(dialogue_text),
                         "The anvil is ready! Bring me 5 Hyper petals and I shall forge 1 Omega petal!");
                break;
            case 1:
                snprintf(dialogue_text, sizeof(dialogue_text),
                         "Omega power has limits: you can only forge up to 2 Omega petals of each type.");
                break;
            case 2:
                snprintf(dialogue_text, sizeof(dialogue_text),
                         "The Hell Creek furnace burns bright. Mjolnir will temper your ultimate strength.");
                break;
            case 3:
                snprintf(dialogue_text, sizeof(dialogue_text),
                         "Fossils, bones, or raw ore... in my hands, raw elements become legendary.");
                break;
            case 4:
            default:
                snprintf(dialogue_text, sizeof(dialogue_text),
                         "Step close and press [E] to open the Omega Petal Forge!");
                break;
        }
    }

    char line1[80] = {0};
    char line2[80] = {0};
    size_t len = strlen(dialogue_text);
    float font_size = 11.0f;
    float line_w1 = 0.0f;
    float line_w2 = 0.0f;
    int is_two_lines = 0;

    if (len > 38)
    {
        size_t split = len / 2;
        size_t best_space = 0;
        int min_diff = 999;
        for (size_t i = 12; i < len - 8; ++i)
        {
            if (dialogue_text[i] == ' ')
            {
                int diff = abs((int)i - (int)split);
                if (diff < min_diff)
                {
                    min_diff = diff;
                    best_space = i;
                }
            }
        }
        if (best_space > 0)
        {
            strncpy(line1, dialogue_text, best_space);
            line1[best_space] = '\0';
            strncpy(line2, dialogue_text + best_space + 1, sizeof(line2) - 1);
            is_two_lines = 1;
            line_w1 = rr_renderer_get_text_size(line1) * font_size;
            line_w2 = rr_renderer_get_text_size(line2) * font_size;
        }
        else
        {
            strncpy(line1, dialogue_text, sizeof(line1) - 1);
            line_w1 = rr_renderer_get_text_size(line1) * font_size;
        }
    }
    else
    {
        strncpy(line1, dialogue_text, sizeof(line1) - 1);
        line_w1 = rr_renderer_get_text_size(line1) * font_size;
    }

    float max_text_w = fmaxf(line_w1, line_w2);
    float fallback_w = (float)strlen(is_two_lines ? (strlen(line1) > strlen(line2) ? line1 : line2) : line1) * (font_size * 0.58f);
    if (max_text_w < fallback_w) max_text_w = fallback_w;

    float bubble_w = fmaxf(140.0f, max_text_w + 32.0f);
    float bubble_h = is_two_lines ? 44.0f : 30.0f;
    float bubble_r = 8.5f;
    float bubble_y = (is_two_lines ? -93.0f : -86.0f) + sinf(t * 3.0f) * 1.5f;

    struct rr_renderer_context_state bbl_st;
    rr_renderer_context_state_init(r, &bbl_st);
    rr_renderer_translate(r, 0, bubble_y);

    // Drop shadow
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -bubble_w * 0.5f, -bubble_h * 0.5f + 3.0f, bubble_w, bubble_h, bubble_r);
    rr_renderer_set_fill(r, 0x55000000);
    rr_renderer_fill(r);

    // Bong bóng nền trắng xám chuẩn florr.io
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -bubble_w * 0.5f, -bubble_h * 0.5f, bubble_w, bubble_h, bubble_r);
    rr_renderer_move_to(r, -8, bubble_h * 0.5f);
    rr_renderer_line_to(r,  0, bubble_h * 0.5f + 8.0f);
    rr_renderer_line_to(r,  8, bubble_h * 0.5f);
    rr_renderer_set_fill(r, 0xfffffdf7);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_stroke(r, 0xff333333);
    rr_renderer_stroke(r);

    // Text thoại tiếng Anh
    rr_renderer_set_text_align(r, 1);
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_size(r, font_size);
    rr_renderer_set_fill(r, 0xff222222);

    if (is_two_lines)
    {
        rr_renderer_fill_text(r, line1, 0, -8.0f);
        rr_renderer_fill_text(r, line2, 0,  8.0f);
    }
    else
    {
        rr_renderer_fill_text(r, line1, 0, 0);
    }

    rr_renderer_context_state_free(r, &bbl_st);
}

// ==============================================================================
// 11. API PUBLIC
// ==============================================================================
uint8_t rr_forge_npc_is_near_player(struct rr_game *game, float *out_dist)
{
    if (!game || !game->simulation_ready || !game->player_info ||
        game->player_info->flower_id == RR_NULL_ENTITY)
        return 0;

    struct rr_component_physical *physical =
        rr_simulation_get_physical(game->simulation, game->player_info->flower_id);
    if (!physical)
        return 0;

    float dx = physical->x - (float)RR_FORGE_NPC_WORLD_X;
    float dy = physical->y - (float)RR_FORGE_NPC_WORLD_Y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (out_dist)
        *out_dist = dist;

    return (dist <= RR_FORGE_INTERACT_RADIUS);
}

void rr_forge_npc_draw_avatar(struct rr_renderer *r, float cx, float cy, float radius, float t)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);

    // Nền đĩa tròn avatar
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, radius);
    rr_renderer_set_fill(r, 0xff262626);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.5f);
    rr_renderer_set_stroke(r, 0xff555555);
    rr_renderer_stroke(r);

    // Vẽ Forger NPC nhỏ bên trong
    struct rr_renderer_context_state av_st;
    rr_renderer_context_state_init(r, &av_st);
    rr_renderer_translate(r, cx, cy);
    draw_forger_npc(r, 0, 0, radius * 0.75f, t, 0.0f, 0.0f, 0.0f, 0.0f);
    rr_renderer_context_state_free(r, &av_st);

    rr_renderer_context_state_free(r, &st);
}

void render_forge_npc_zone(struct rr_renderer *r, float world_x, float world_y,
                           float time_sec, struct rr_game *game)
{
    struct rr_renderer_context_state zone_st;
    rr_renderer_context_state_init(r, &zone_st);
    rr_renderer_translate(r, world_x, world_y);

    float z = 1.0f;

    // 0. BACKGROUND KHU LÒ RÈN: SÀN ĐÁ CAVERN, THẢM ĐÁ TRÒN, RÃNH SÀN VÀ ĐÁ VỤN
    draw_cavern_background(r, time_sec, z);

    // 1. Dây leo phía sau bám tường và sàn
    draw_vine_segment(r, -420, -180, -320, -120, 5.0f, 11, time_sec, z);
    draw_vine_segment(r,  420, -180,  320, -120, 5.0f, 12, time_sec, z);
    draw_vine_segment(r, -380,  180, -280,  120, 5.0f, 13, time_sec, z);
    draw_vine_segment(r,  380,  180,  280,  120, 5.0f, 14, time_sec, z);

    // 2. Bốn cột đá cổ khắc rune & dây xích sắt neo vào vách đá
    float pillar_pos[4][2] = {
        { -255.0f, -145.0f },
        {  255.0f, -145.0f },
        { -265.0f,  155.0f },
        {  265.0f,  155.0f }
    };
    float wall_anchor[4][2] = {
        { -410.0f, -225.0f },
        {  410.0f, -225.0f },
        { -420.0f,  210.0f },
        {  420.0f,  210.0f }
    };

    for (int i = 0; i < 4; i++)
    {
        draw_iron_chain(r, wall_anchor[i][0], wall_anchor[i][1], pillar_pos[i][0], pillar_pos[i][1], 9, z);
        draw_stone_pillar(r, pillar_pos[i][0], pillar_pos[i][1], 34.0f, (float)i * 0.7f);
    }

    // 3. Dụng cụ xưởng rèn: Thùng đá nước làm nguội & Cụm đá quặng thô
    draw_stone_quench_trough(r, -235.0f, 12.0f, 0.92f, time_sec);
    draw_raw_ore_stack(r, 235.0f, 16.0f, 0.95f);

    // 4. Bốn trụ nguyên tố ở 4 góc vòng đá lát
    uint8_t craft_active = (game && game->forge_anim.active);
    float rc = 198.0f;
    draw_element_emblem(r, cosf(M_PI * 1.25f) * rc, 32.0f + sinf(M_PI * 1.25f) * rc, 21.0f, 1, time_sec, craft_active); // Fire
    draw_element_emblem(r, cosf(M_PI * 1.75f) * rc, 32.0f + sinf(M_PI * 1.75f) * rc, 21.0f, 0, time_sec, craft_active); // Ice
    draw_element_emblem(r, cosf(M_PI * 0.25f) * rc, 32.0f + sinf(M_PI * 0.25f) * rc, 21.0f, 2, time_sec, craft_active); // Lightning
    draw_element_emblem(r, cosf(M_PI * 0.75f) * rc, 32.0f + sinf(M_PI * 0.75f) * rc, 21.0f, 3, time_sec, craft_active); // Earth

    // 5. Vòm lò nung đá cổ phía Bắc (North Forge Hearth Arch)
    draw_north_forge_hearth_arch(r, 0, -176.0f, 1.08f, time_sec);

    // 6. Bàn đe rèn trung tâm & 5 khe Petal (Altar & Anvil) — Đúng 100% vị trí cy + 38.0f trong file gốc
    float anvil_y = 38.0f;
    draw_detailed_forge_altar_and_anvil(r, 0, anvil_y, 1.25f, time_sec, game);

    // Dây leo bò quanh thềm bàn đe (chuẩn vị trí theo bàn đe)
    draw_vine_segment(r, -110, anvil_y + 80, -40, anvil_y + 115, 4.5f, 21, time_sec, z);
    draw_vine_segment(r,   40, anvil_y + 115, 110, anvil_y + 80, 4.5f, 22, time_sec, z);

    // 7. Forger NPC đứng trên bệ đá phía trước vòm lò
    float strike_angle = 0.0f;
    float hammer_reach = 0.0f;
    float hammer_slide = 0.0f;
    float since_finish = (game) ? (game->daily_streak.local_timer - s_last_finish_time) : 999.0f;

    if (craft_active && game)
    {
        float elapsed = game->daily_streak.local_timer - game->forge_anim.start_time;
        if (elapsed < 0.5f)
        {
            strike_angle = forge_lerp(0.0f, -0.45f, elapsed / 0.5f);
        }
        else if (elapsed < 2.82f)
        {
            float tremble = sinf(elapsed * 16.0f) * 0.05f * forge_clamp((elapsed - 0.5f) / 1.0f, 0.0f, 1.0f);
            float windup = forge_clamp((elapsed - 2.0f) / 0.82f, 0.0f, 1.0f) * 0.2f;
            strike_angle = -0.45f + tremble - windup;
            if (elapsed >= 2.0f)
                hammer_reach = 0.8f * forge_ease_out((elapsed - 2.0f) / 0.82f);
        }
        else if (elapsed <= 3.0f)
        {
            strike_angle = forge_lerp(-0.65f, 1.72f, forge_clamp((elapsed - 2.82f) / 0.18f, 0.0f, 1.0f));
            hammer_reach = forge_lerp(0.8f, 1.0f, forge_clamp((elapsed - 2.82f) / 0.18f, 0.0f, 1.0f));
        }
        else
        {
            game->forge_anim.active = 0;
        }
    }
    else if (since_finish >= 0.0f && since_finish < 2.6f)
    {
        // Sau khi rèn: búa đặt trên đe và trượt sang phải để lộ cánh hoa Omega
        hammer_slide = forge_clamp(since_finish / 0.35f, 0.0f, 1.0f);
        hammer_slide = hammer_slide * hammer_slide * (3.0f - 2.0f * hammer_slide);
        hammer_reach = (since_finish < 1.7f) ? 1.0f : (1.0f - forge_clamp((since_finish - 1.7f) / 0.8f, 0.0f, 1.0f));
        strike_angle = (since_finish < 0.7f) ? forge_lerp(1.72f, 0.0f, forge_ease_out(since_finish / 0.7f))
                                             : (sinf(time_sec * 2.4f) * 0.08f);
    }
    else
    {
        strike_angle = sinf(time_sec * 2.4f) * 0.08f;
        hammer_reach = 0.0f;
        hammer_slide = 0.0f;
    }

    float npc_y = -118.0f;
    float s_npc = 46.0f / 25.0f;
    float tgt_x = 30.0f * hammer_slide;
    float tgt_y = (anvil_y - npc_y) / s_npc; // (38 - (-118)) / s_npc = 156 / s_npc

    draw_forger_npc(r, 0, npc_y, 46.0f, time_sec, hammer_reach, strike_angle, tgt_x, tgt_y);

    // 8. Bảng tên, nút [E] và bong bóng chat tự động
    float dist = 9999.0f;
    uint8_t near_player = rr_forge_npc_is_near_player(game, &dist);
    struct rr_renderer_context_state ui_st;
    rr_renderer_context_state_init(r, &ui_st);
    rr_renderer_translate(r, 0, npc_y);
    draw_forger_badge_and_speech(r, time_sec, craft_active, near_player);
    rr_renderer_context_state_free(r, &ui_st);

    rr_renderer_context_state_free(r, &zone_st);
}
