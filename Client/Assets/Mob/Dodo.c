#include <Client/Assets/Mob/Dodo.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define DODO_PAL_BODY         0xffe2caae
#define DODO_PAL_BODY_BORDER  0xffb5a089
#define DODO_PAL_FEATHER      0xffc2ab92
#define DODO_PAL_WING         0xffd6bda1
#define DODO_PAL_WING_BORDER  0xffa8937c
#define DODO_PAL_TAIL         0xffebe3d7
#define DODO_PAL_TAIL_BORDER  0xffb5a089
#define DODO_PAL_HEAD         0xff827b6d
#define DODO_PAL_HEAD_BORDER  0xff575146
#define DODO_PAL_BEAK         0xffc79541
#define DODO_PAL_BEAK_BORDER  0xff876223
#define DODO_PAL_EYE_MARK     0xff38322a

static void draw_dodo_body_path(struct rr_renderer *renderer)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 28.0f, 0.0f);
    // 1. Cổ trước thu gọn
    rr_renderer_bezier_curve_to(renderer, 28.0f, -21.0f, 16.0f, -38.0f, -4.0f, -50.0f);
    // 2. Thân sườn thon gọn vừa vặn
    rr_renderer_bezier_curve_to(renderer, -24.0f, -58.0f, -52.0f, -56.0f, -74.0f, -43.0f);
    // 3. Mông thuôn về đuôi
    rr_renderer_bezier_curve_to(renderer, -86.0f, -32.0f, -94.0f, -16.0f, -96.0f, 0.0f);
    // Nửa dưới đối xứng
    rr_renderer_bezier_curve_to(renderer, -94.0f, 16.0f, -86.0f, 32.0f, -74.0f, 43.0f);
    rr_renderer_bezier_curve_to(renderer, -52.0f, 56.0f, -24.0f, 58.0f, -4.0f, 50.0f);
    rr_renderer_bezier_curve_to(renderer, 16.0f, 38.0f, 28.0f, 21.0f, 28.0f, 0.0f);
    rr_renderer_close_path(renderer);
}

static void draw_dodo_tail(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_fill(renderer, DODO_PAL_TAIL);
    rr_renderer_set_stroke(renderer, DODO_PAL_TAIL_BORDER);
    rr_renderer_set_line_width(renderer, 4.0f);

    struct { float x, y, rx, ry; } tufts[5] = {
        { -93.0f,   0.0f, 15.0f, 13.0f },
        {-102.0f,  11.0f, 12.0f, 10.0f },
        {-102.0f, -11.0f, 12.0f, 10.0f },
        {-110.0f,   5.0f, 10.0f,  9.0f },
        {-110.0f,  -5.0f, 10.0f,  9.0f }
    };

    for (int i = 0; i < 5; ++i)
    {
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, tufts[i].x, tufts[i].y, tufts[i].rx, tufts[i].ry);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);
    }
    rr_renderer_context_state_free(renderer, &state);
}

static void draw_dodo_feathers(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_stroke(renderer, DODO_PAL_FEATHER);
    rr_renderer_set_line_width(renderer, 2.8f);
    rr_renderer_set_line_cap(renderer, 1);

    // Dãy hoa văn vảy lông vũ trên thân
    float xs[6] = { 12.0f, -8.0f, -28.0f, -48.0f, -68.0f, -82.0f };
    float ws[6] = { 15.0f, 16.0f,  18.0f,  18.0f,  16.0f,  14.0f };
    float hs[6] = {  9.0f, 10.0f,  11.0f,  11.0f,   9.0f,   8.0f };
    int y_counts[6] = { 1, 2, 3, 3, 2, 1 };
    float ys[6][3] = {
        { 0.0f, 0.0f, 0.0f },
        { -14.0f, 14.0f, 0.0f },
        { -24.0f, 0.0f, 24.0f },
        { -22.0f, 0.0f, 22.0f },
        { -14.0f, 14.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }
    };

    for (int r = 0; r < 6; ++r)
    {
        float hrx = ws[r] * 0.5f;
        float hry = hs[r] * 0.5f;
        for (int i = 0; i < y_counts[r]; ++i)
        {
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, xs[r], ys[r][i], hrx, hry);
            rr_renderer_stroke(renderer);
        }
    }
    rr_renderer_context_state_free(renderer, &state);
}

void rr_dodo_body_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Chùm lông đuôi
    draw_dodo_tail(renderer);

    // 2. Thân chính
    rr_renderer_set_fill(renderer, DODO_PAL_BODY);
    rr_renderer_set_stroke(renderer, DODO_PAL_BODY_BORDER);
    rr_renderer_set_line_width(renderer, 8.5f);
    draw_dodo_body_path(renderer);
    rr_renderer_fill(renderer);

    // 3. Hoa văn vảy lông vũ trên thân
    draw_dodo_feathers(renderer);

    // Viền thân ngoài
    draw_dodo_body_path(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &state);
}

// Cánh đơn có gốc xoay tại (0, 0)
void rr_dodo_wing_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state s;
    rr_renderer_context_state_init(renderer, &s);
    rr_renderer_translate(renderer, -5.0f, -40.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Cánh chính
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 5.0f, 40.0f);
    rr_renderer_bezier_curve_to(renderer, -15.0f, 68.0f, -55.0f, 66.0f, -80.0f, 44.0f);
    rr_renderer_bezier_curve_to(renderer, -65.0f, 30.0f, -30.0f, 34.0f, 5.0f, 40.0f);
    rr_renderer_close_path(renderer);

    rr_renderer_set_fill(renderer, DODO_PAL_WING);
    rr_renderer_set_stroke(renderer, DODO_PAL_WING_BORDER);
    rr_renderer_set_line_width(renderer, 5.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Nét lông cánh tầng 1
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -10.0f, 44.0f);
    rr_renderer_bezier_curve_to(renderer, -32.0f, 56.0f, -58.0f, 52.0f, -72.0f, 40.0f);
    rr_renderer_set_stroke(renderer, DODO_PAL_WING_BORDER);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_stroke(renderer);

    // 3. Nét lông cánh tầng 2
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -25.0f, 38.0f);
    rr_renderer_bezier_curve_to(renderer, -44.0f, 46.0f, -62.0f, 42.0f, -70.0f, 35.0f);
    rr_renderer_set_line_width(renderer, 2.2f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &s);
}

static void draw_dodo_beak(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 25.0f, -14.0f);
    rr_renderer_bezier_curve_to(renderer, 46.0f, -14.0f, 68.0f, -9.0f, 78.0f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 68.0f, 9.0f, 46.0f, 14.0f, 25.0f, 14.0f);
    rr_renderer_close_path(renderer);

    rr_renderer_set_fill(renderer, DODO_PAL_BEAK);
    rr_renderer_set_stroke(renderer, DODO_PAL_BEAK_BORDER);
    rr_renderer_set_line_width(renderer, 5.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &state);
}

static void draw_dodo_head_base(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_fill(renderer, DODO_PAL_HEAD);
    rr_renderer_set_stroke(renderer, DODO_PAL_HEAD_BORDER);
    rr_renderer_set_line_width(renderer, 8.5f);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 36.0f, 31.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &state);
}

static void draw_dodo_eyes(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_fill(renderer, DODO_PAL_EYE_MARK);
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        struct rr_renderer_context_state s;
        rr_renderer_context_state_init(renderer, &s);
        rr_renderer_translate(renderer, 2.0f, dir * 20.0f);
        rr_renderer_rotate(renderer, -dir * 0.22f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 7.2f, 3.7f);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &s);
    }
    rr_renderer_context_state_free(renderer, &state);
}

void rr_dodo_head_draw(struct rr_renderer *renderer)
{
    // 1. Mỏ cong
    draw_dodo_beak(renderer);

    // 2. Đầu oval
    draw_dodo_head_base(renderer);

    // 3. Hai vết mắt
    draw_dodo_eyes(renderer);
}

void rr_dodo_draw(struct rr_renderer *renderer, float raw_time)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // Căn trọng tâm thân vào giữa (0, 0)
    rr_renderer_translate(renderer, 15.0f, 0.0f);

    // 1. Thân chính + Đuôi + Hoa văn lông
    rr_dodo_body_draw(renderer);

    // 2. Hai cánh lắc nhẹ
    float wingFlutter = 0.085f * sinf(raw_time * 4.4f);
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        struct rr_renderer_context_state s;
        rr_renderer_context_state_init(renderer, &s);
        rr_renderer_translate(renderer, 5.0f, dir * 40.0f);
        rr_renderer_scale2(renderer, 1.0f, dir);
        rr_renderer_rotate(renderer, wingFlutter);
        rr_dodo_wing_draw(renderer);
        rr_renderer_context_state_free(renderer, &s);
    }

    // 3. Đầu + Mỏ + Mắt
    struct rr_renderer_context_state head_st;
    rr_renderer_context_state_init(renderer, &head_st);
    rr_renderer_translate(renderer, 40.0f, 0.0f);
    rr_dodo_head_draw(renderer);
    rr_renderer_context_state_free(renderer, &head_st);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_dodo_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 0.95f);
    rr_dodo_draw(renderer, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}
