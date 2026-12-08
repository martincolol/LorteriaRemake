#include <Client/Assets/Mob/HalloweenSpider.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SPIDER_HEAD_ANGLE (-0.745f)
static const float SPIDER_REST_OFFSETS[4] = {0.55f, 1.07f, 1.59f, 2.11f};
static const float SPIDER_TEETH_ANGLES[6] = {3.03f, 2.73f, 2.44f, 2.15f, 1.86f, 1.57f};

// Trace closed body hull of Halloween Spider
static void trace_spider_body(struct rr_renderer *renderer)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_partial_arc(renderer, 0.0f, 0.0f, 30.5f, -0.3779f, 4.9704f, 0);
    rr_renderer_partial_arc(renderer, 23.5f, -26.5f, 16.0f, 3.3296f, 1.2629f, 1);
    rr_renderer_close_path(renderer);
}

// 1. Kẹo mút xoắn CandyH Lollipop (đầu kẹo hồng viền mận, xoắn ốc vàng, que gỗ có nơ tím)
static void draw_candy_lollipop(struct rr_renderer *renderer, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, sc);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Que kẹo (Stick)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 18.0f);
    rr_renderer_line_to(renderer, 0.0f, 62.0f);
    rr_renderer_set_stroke(renderer, 0xff9e8e7b);
    rr_renderer_set_line_width(renderer, 14.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, 0xfffffdf7);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_stroke(renderer);

    // Đầu kẹo tròn
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, -12.0f, 35.0f);
    rr_renderer_set_fill(renderer, 0xffff5983);
    rr_renderer_fill(renderer);

    // Xoắn ốc vàng
    rr_renderer_begin_path(renderer);
    int first = 1;
    for (float a = 0.0f; a <= 3.5f * (float)M_PI; a += 0.15f)
    {
        float r = a * 3.15f;
        float px = cosf(a) * r;
        float py = -12.0f + sinf(a) * r;
        if (first)
        {
            rr_renderer_move_to(renderer, px, py);
            first = 0;
        }
        else
        {
            rr_renderer_line_to(renderer, px, py);
        }
    }
    rr_renderer_set_stroke(renderer, 0xffffe14a);
    rr_renderer_set_line_width(renderer, 8.0f);
    rr_renderer_stroke(renderer);

    // Viền đầu kẹo
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, -12.0f, 35.0f);
    rr_renderer_set_stroke(renderer, 0xffad2b4d);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_stroke(renderer);

    // Nơ tím ở cổ que kẹo
    for (int dir = -1; dir <= 1; dir += 2)
    {
        float d = (float)dir;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 0.0f, 26.0f);
        rr_renderer_line_to(renderer, d * 16.0f, 19.0f);
        rr_renderer_line_to(renderer, d * 14.0f, 33.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, 0xff9b4dff);
        rr_renderer_fill(renderer);
        rr_renderer_set_stroke(renderer, 0xff5e24a8);
        rr_renderer_set_line_width(renderer, 4.8f);
        rr_renderer_stroke(renderer);
    }

    rr_renderer_context_state_free(renderer, &cs);
}

// 2. Kẹo bắp CandyH Candy Corn (3 tầng màu chuẩn Halloween)
static void draw_candy_corn(struct rr_renderer *renderer, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, sc);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Thân cam (#FA8136)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -50.0f);
    rr_renderer_bezier_curve_to(renderer, 20.0f, -24.0f, 41.0f, 16.0f, 35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, 29.0f, 48.0f, -29.0f, 48.0f, -35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, -41.0f, 16.0f, -20.0f, -24.0f, 0.0f, -50.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xfffa8136);
    rr_renderer_fill(renderer);

    // Đỉnh chóp trắng (#FFF8EB)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -50.0f);
    rr_renderer_bezier_curve_to(renderer, 12.0f, -35.0f, 21.0f, -22.0f, 25.0f, -16.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, -10.0f, -25.0f, -16.0f);
    rr_renderer_bezier_curve_to(renderer, -21.0f, -22.0f, -12.0f, -35.0f, 0.0f, -50.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xfffff8eb);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xffba5c21);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_stroke(renderer);

    // Đáy vàng (#FFE14A)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -31.0f, 15.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, 22.0f, 31.0f, 15.0f);
    rr_renderer_bezier_curve_to(renderer, 35.0f, 25.0f, 35.0f, 35.0f, 35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, 29.0f, 48.0f, -29.0f, 48.0f, -35.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, -35.0f, 35.0f, -35.0f, 25.0f, -31.0f, 15.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xffffe14a);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xffba5c21);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_stroke(renderer);

    // Viền đậm ngoài cùng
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

// 3. Kẹo bọc giấy xoắn CandyH Wrapped Candy (thân cam sọc tím vàng, 2 tai giấy tím)
static void draw_candy_wrapped(struct rr_renderer *renderer, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, sc);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    uint32_t bodyCol = 0xfffa8136;
    uint32_t bodyStroke = 0xff9e3e14;
    uint32_t wrapCol = 0xff9b4dff;
    uint32_t wrapStroke = 0xff5e24a8;
    uint32_t stripeCol = 0xffffe14a;

    // Hai tai giấy gói kẹo 2 bên
    for (int dir = -1; dir <= 1; dir += 2)
    {
        float d = (float)dir;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, d * 22.0f, 0.0f);
        rr_renderer_line_to(renderer, d * 48.0f, -21.0f);
        rr_renderer_quadratic_curve_to(renderer, d * 54.0f, -7.0f, d * 46.0f, 0.0f);
        rr_renderer_quadratic_curve_to(renderer, d * 54.0f, 7.0f, d * 48.0f, 21.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, wrapCol);
        rr_renderer_fill(renderer);
        rr_renderer_set_stroke(renderer, wrapStroke);
        rr_renderer_set_line_width(renderer, 6.8f);
        rr_renderer_stroke(renderer);

        // Gân giấy xoắn
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, d * 29.0f, 0.0f);
        rr_renderer_line_to(renderer, d * 42.0f, 0.0f);
        rr_renderer_set_stroke(renderer, wrapStroke);
        rr_renderer_set_line_width(renderer, 4.2f);
        rr_renderer_stroke(renderer);
    }

    // Thân kẹo hình oval
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 30.0f, 22.0f);
    rr_renderer_set_fill(renderer, bodyCol);
    rr_renderer_fill(renderer);

    // Sọc tím 2 bên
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

    // Sọc vàng ở giữa
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -21.0f);
    rr_renderer_quadratic_curve_to(renderer, 6.0f, 0.0f, 0.0f, 21.0f);
    rr_renderer_set_stroke(renderer, stripeCol);
    rr_renderer_set_line_width(renderer, 5.5f);
    rr_renderer_stroke(renderer);

    // Viền thân kẹo
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 30.0f, 22.0f);
    rr_renderer_set_stroke(renderer, bodyStroke);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cs);
}

static void draw_spider_leg_internal(struct rr_renderer *renderer, float bendDir)
{
    struct rr_renderer_context_state leg_s;
    rr_renderer_context_state_init(renderer, &leg_s);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Thân chân đen
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 27.0f, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 47.5f, bendDir * 5.2f, 67.4f, 0.0f);
    rr_renderer_set_stroke(renderer, 0xff323032);
    rr_renderer_set_line_width(renderer, 5.6f);
    rr_renderer_stroke(renderer);

    // 2. Dây leo đỏ quấn dọc chân
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 24.0f, bendDir * 2.0f);
    rr_renderer_quadratic_curve_to(renderer, 34.0f, bendDir * 4.0f, 42.0f, bendDir * 1.5f);
    rr_renderer_quadratic_curve_to(renderer, 50.0f, bendDir * 8.5f, 58.0f, bendDir * 2.0f);
    rr_renderer_set_stroke(renderer, 0xff8e1616);
    rr_renderer_set_line_width(renderer, 3.6f);
    rr_renderer_stroke(renderer);

    rr_renderer_set_stroke(renderer, 0xffad1717);
    rr_renderer_set_line_width(renderer, 2.0f);
    rr_renderer_stroke(renderer);

    // Gai / lá ở x = 38
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 38.0f, bendDir * 1.5f);
    rr_renderer_quadratic_curve_to(renderer, 41.0f, -bendDir * 4.5f, 45.0f, -bendDir * 2.5f);
    rr_renderer_quadratic_curve_to(renderer, 42.0f, bendDir * 1.0f, 38.0f, bendDir * 1.5f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xffad1717);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xff8e1616);
    rr_renderer_set_line_width(renderer, 1.2f);
    rr_renderer_stroke(renderer);

    // Gai / lá ở x = 48
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 48.0f, bendDir * 6.5f);
    rr_renderer_quadratic_curve_to(renderer, 53.0f, bendDir * 11.0f, 57.0f, bendDir * 7.5f);
    rr_renderer_quadratic_curve_to(renderer, 52.0f, bendDir * 5.0f, 48.0f, bendDir * 6.5f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xffad1717);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xff8e1616);
    rr_renderer_set_line_width(renderer, 1.2f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &leg_s);
}

void rr_halloween_spider_leg_pos_draw(struct rr_renderer *renderer)
{
    draw_spider_leg_internal(renderer, 1.0f);
}

void rr_halloween_spider_leg_neg_draw(struct rr_renderer *renderer)
{
    draw_spider_leg_internal(renderer, -1.0f);
}

void rr_halloween_spider_body_draw(struct rr_renderer *renderer)
{
    // ------------------------------------------------------------------------
    // LAYER 2: THÂN NHỆN (#4F412E)
    // ------------------------------------------------------------------------
    trace_spider_body(renderer);
    rr_renderer_set_fill(renderer, 0xff4f412e);
    rr_renderer_fill(renderer);

    // ------------------------------------------------------------------------
    // LAYER 3: MẠNG NHỆN MỜ Ở ĐUÔI SAU (CLIPPED TRONG BODY)
    // ------------------------------------------------------------------------
    struct rr_renderer_context_state web_clip_s;
    rr_renderer_context_state_init(renderer, &web_clip_s);
    trace_spider_body(renderer);
    rr_renderer_clip(renderer);

    struct rr_renderer_context_state web_s;
    rr_renderer_context_state_init(renderer, &web_s);
    rr_renderer_rotate(renderer, SPIDER_HEAD_ANGLE);
    float webOriginX = -30.0f, webOriginY = 0.0f;
    rr_renderer_set_stroke(renderer, 0x47ffffff); // rgba(255, 255, 255, 0.28)
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_set_line_cap(renderer, 1);

    float webRayAngles[5] = {-1.0f, -0.5f, 0.0f, 0.5f, 1.0f};
    for (int a_idx = 0; a_idx < 5; ++a_idx)
    {
        float a = webRayAngles[a_idx];
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, webOriginX, webOriginY);
        rr_renderer_line_to(renderer, webOriginX + cosf(a) * 30.0f, webOriginY + sinf(a) * 30.0f);
        rr_renderer_stroke(renderer);
    }
    float webArcs[2] = {11.0f, 20.0f};
    for (int r_idx = 0; r_idx < 2; ++r_idx)
    {
        float r = webArcs[r_idx];
        rr_renderer_begin_path(renderer);
        rr_renderer_partial_arc(renderer, webOriginX, webOriginY, r, -1.05f, 1.05f, 0);
        rr_renderer_stroke(renderer);
    }
    rr_renderer_context_state_free(renderer, &web_s);
    rr_renderer_context_state_free(renderer, &web_clip_s);

    // ------------------------------------------------------------------------
    // LAYER 4: KẸO TRÊN LƯNG NHỆN (CLIPPED TRONG BODY)
    // ------------------------------------------------------------------------
    struct rr_renderer_context_state candy_clip_s;
    rr_renderer_context_state_init(renderer, &candy_clip_s);
    trace_spider_body(renderer);
    rr_renderer_clip(renderer);

    draw_candy_corn(renderer, -8.0f, 5.0f, -0.40f, 0.19f);
    draw_candy_wrapped(renderer, 8.0f, 8.0f, 0.45f, 0.18f);
    draw_candy_lollipop(renderer, -4.0f, -8.0f, 0.28f, 0.17f);

    rr_renderer_context_state_free(renderer, &candy_clip_s);

    // ------------------------------------------------------------------------
    // LAYER 5: VIỀN ĐẬM (#433727) BAO QUANH BODY VÀ HỐC MIỆNG
    // ------------------------------------------------------------------------
    trace_spider_body(renderer);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_set_stroke(renderer, 0xff433727);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_stroke(renderer);

    // ------------------------------------------------------------------------
    // LAYER 6: 6 RĂNG ĐỎ (#A80C1D) NẰM NỔI BẬT, SẮC NHỌN TRONG HỐC MIỆNG
    // Vẽ sau viền ngoài để răng không bị nét stroke 6px đè che khuất!
    // ------------------------------------------------------------------------
    float mx = 23.5f, my = -26.5f;
    for (int i = 0; i < 6; ++i)
    {
        float a = SPIDER_TEETH_ANGLES[i];
        float rBase = 15.8f;
        float rTip = 6.0f;
        float halfSpread = 0.11f;

        float x1 = mx + cosf(a - halfSpread) * rBase;
        float y1 = my + sinf(a - halfSpread) * rBase;
        float x2 = mx + cosf(a + halfSpread) * rBase;
        float y2 = my + sinf(a + halfSpread) * rBase;
        float xt = mx + cosf(a) * rTip;
        float yt = my + sinf(a) * rTip;

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, x1, y1);
        rr_renderer_line_to(renderer, xt, yt);
        rr_renderer_line_to(renderer, x2, y2);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, 0xffa80c1d);
        rr_renderer_fill(renderer);
        rr_renderer_set_stroke(renderer, 0xff66040e);
        rr_renderer_set_line_width(renderer, 1.2f);
        rr_renderer_stroke(renderer);
    }
}

// Internal base draw function for Spider
static void draw_spider_internal(struct rr_renderer *renderer, float raw_time)
{
    float s = sinf(raw_time * 7.5f) * 0.10f;
    float c = cosf(raw_time * 7.5f) * 0.10f;
    float leftOsc[4] = {s, c, -s, c};
    float rightOsc[4] = {-s, -c, -s, -c};

    // 1. 8 Chân nhện
    for (int side = -1; side <= 1; side += 2)
    {
        for (int i = 0; i < 4; ++i)
        {
            float osc = (side == -1) ? leftOsc[i] : rightOsc[i];
            float angle = SPIDER_HEAD_ANGLE + (float)side * SPIDER_REST_OFFSETS[i] + osc;
            int bendPos = ((i < 2) ? -side : side) > 0;

            struct rr_renderer_context_state leg_s;
            rr_renderer_context_state_init(renderer, &leg_s);
            rr_renderer_rotate(renderer, angle);
            if (bendPos)
                rr_halloween_spider_leg_pos_draw(renderer);
            else
                rr_halloween_spider_leg_neg_draw(renderer);
            rr_renderer_context_state_free(renderer, &leg_s);
        }
    }

    // 2. Thân nhện
    rr_halloween_spider_body_draw(renderer);
}

// In-game live draw: rotated +0.745 rad so head points forward (+x)
void rr_halloween_spider_draw(struct rr_renderer *renderer, float raw_time)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_rotate(renderer, -SPIDER_HEAD_ANGLE);
    draw_spider_internal(renderer, raw_time);
    rr_renderer_context_state_free(renderer, &state);
}

// Static card / spritesheet draw: matches original HTML diagonal card orientation
void rr_halloween_spider_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.4f);
    draw_spider_internal(renderer, 0.8f);
    rr_renderer_context_state_free(renderer, &state);
}
