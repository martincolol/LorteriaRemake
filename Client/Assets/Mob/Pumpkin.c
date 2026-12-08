#include <Client/Assets/Mob/Pumpkin.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define PAL_BODY_FILL          0xfffa8136
#define PAL_BODY_SHADE         0xffe56e24
#define PAL_BODY_STROKE        0xffba5c21
#define PAL_STEM_FILL          0xff63b325
#define PAL_STEM_STROKE        0xff42761a
#define PAL_CARVE_DARK         0xff2d1408
#define PAL_CARVE_RIM          0xff78310e
#define PAL_CARVE_GLOW         0xffffe14a

static void apply_carve_style(struct rr_renderer *renderer, uint8_t glowing, float thin_stroke)
{
    if (glowing)
    {
        rr_renderer_set_fill(renderer, PAL_CARVE_GLOW);
        rr_renderer_set_stroke(renderer, PAL_CARVE_RIM);
        rr_renderer_set_line_width(renderer, thin_stroke ? 3.2f : 4.5f);
    }
    else
    {
        rr_renderer_set_fill(renderer, PAL_CARVE_DARK);
        rr_renderer_set_stroke(renderer, PAL_CARVE_RIM);
        rr_renderer_set_line_width(renderer, thin_stroke ? 2.2f : 3.8f);
    }
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

// 1. Cuống lá và mầm dây leo trên đỉnh bí ngô
static void draw_stem_and_leaf(struct rr_renderer *renderer, float raw_time)
{
    float leaf_sway = sinf(raw_time * 3.2f) * 0.06f;
    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Dây leo xoắn nhỏ
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -8.0f, -48.0f);
    rr_renderer_bezier_curve_to(renderer, -28.0f, -64.0f, -44.0f, -50.0f, -36.0f, -38.0f);
    rr_renderer_bezier_curve_to(renderer, -30.0f, -30.0f, -20.0f, -38.0f, -27.0f, -46.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 9.5f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 4.2f);
    rr_renderer_stroke(renderer);

    // 2. Cuống gỗ chính
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -14.0f, -45.0f);
    rr_renderer_quadratic_curve_to(renderer, -10.0f, -70.0f, 7.0f, -80.0f);
    rr_renderer_quadratic_curve_to(renderer, 17.0f, -83.0f, 21.0f, -73.0f);
    rr_renderer_quadratic_curve_to(renderer, 11.0f, -62.0f, 14.0f, -45.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, -38.0f, -14.0f, -45.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STEM_FILL);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3. Lá mầm đung đưa
    struct rr_renderer_context_state leaf_state;
    rr_renderer_context_state_init(renderer, &leaf_state);
    rr_renderer_translate(renderer, 13.0f, -48.0f);
    rr_renderer_rotate(renderer, 0.28f + leaf_sway);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 16.0f, -15.0f, 31.0f, -6.0f);
    rr_renderer_quadratic_curve_to(renderer, 24.0f, 7.0f, 13.0f, 9.0f);
    rr_renderer_quadratic_curve_to(renderer, 5.0f, 8.0f, 0.0f, 0.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STEM_FILL);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_context_state_free(renderer, &leaf_state);

    rr_renderer_context_state_free(renderer, &cstate);
}

// 2. Thân quả bí ngô tròn múi Halloween
static void draw_pumpkin_hull(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Silhouette quả bí 3 múi
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -48.0f);
    rr_renderer_bezier_curve_to(renderer, 18.0f, -56.0f, 52.0f, -54.0f, 68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, 83.0f, -2.0f, 80.0f, 32.0f, 58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, 41.0f, 58.0f, 19.0f, 54.0f, 0.0f, 50.0f);
    rr_renderer_bezier_curve_to(renderer, -19.0f, 54.0f, -41.0f, 58.0f, -58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, -80.0f, 32.0f, -83.0f, -2.0f, -68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, -52.0f, -54.0f, -18.0f, -56.0f, 0.0f, -48.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BODY_FILL);
    rr_renderer_fill(renderer);

    // Viền chính thân bí
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -48.0f);
    rr_renderer_bezier_curve_to(renderer, 18.0f, -56.0f, 52.0f, -54.0f, 68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, 83.0f, -2.0f, 80.0f, 32.0f, 58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, 41.0f, 58.0f, 19.0f, 54.0f, 0.0f, 50.0f);
    rr_renderer_bezier_curve_to(renderer, -19.0f, 54.0f, -41.0f, 58.0f, -58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, -80.0f, 32.0f, -83.0f, -2.0f, -68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, -52.0f, -54.0f, -18.0f, -56.0f, 0.0f, -48.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_stroke(renderer, PAL_BODY_STROKE);
    rr_renderer_set_line_width(renderer, 7.4f);
    rr_renderer_stroke(renderer);

    // Múi dọc hai bên
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, dir * 24.0f, -47.0f);
        rr_renderer_bezier_curve_to(renderer, dir * 40.0f, -18.0f, dir * 40.0f, 20.0f, dir * 26.0f, 44.0f);
        rr_renderer_set_stroke(renderer, PAL_BODY_STROKE);
        rr_renderer_set_line_width(renderer, 6.8f);
        rr_renderer_stroke(renderer);
    }

    rr_renderer_context_state_free(renderer, &cstate);
}

// 3. Mặt quỷ dữ kinh điển (Fierce Pumpkin Face)
static void draw_fierce_pumpkin_face(struct rr_renderer *renderer, float raw_time, uint8_t glowing)
{
    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    float blink_wave = sinf(raw_time * 2.4f);
    float blink = (blink_wave > 0.95f) ? fmaxf(0.15f, (1.0f - blink_wave) * 15.0f) : 1.0f;

    // Đôi mắt tam giác
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        struct rr_renderer_context_state s;
        rr_renderer_context_state_init(renderer, &s);
        rr_renderer_translate(renderer, dir * 25.0f, -11.0f);
        rr_renderer_rotate(renderer, dir * 0.14f);
        rr_renderer_scale2(renderer, 1.0f, blink);

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -dir * 13.0f, 6.0f);
        rr_renderer_line_to(renderer, -dir * 2.0f, -13.0f);
        rr_renderer_line_to(renderer, dir * 14.0f, 4.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 9.0f, -dir * 13.0f, 6.0f);
        rr_renderer_close_path(renderer);
        apply_carve_style(renderer, glowing, 0);
        rr_renderer_context_state_free(renderer, &s);
    }

    // Mũi tam giác
    struct rr_renderer_context_state nose_s;
    rr_renderer_context_state_init(renderer, &nose_s);
    rr_renderer_translate(renderer, 0.0f, 3.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -6.0f);
    rr_renderer_line_to(renderer, 7.0f, 5.0f);
    rr_renderer_line_to(renderer, -7.0f, 5.0f);
    rr_renderer_close_path(renderer);
    apply_carve_style(renderer, glowing, 1);
    rr_renderer_context_state_free(renderer, &nose_s);

    // Miệng cười răng cưa
    struct rr_renderer_context_state mouth_s;
    rr_renderer_context_state_init(renderer, &mouth_s);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -38.0f, 12.0f);
    rr_renderer_line_to(renderer, -24.0f, 19.0f);
    rr_renderer_line_to(renderer, -18.0f, 13.0f);
    rr_renderer_line_to(renderer, -9.0f, 20.0f);
    rr_renderer_line_to(renderer, 0.0f, 14.0f);
    rr_renderer_line_to(renderer, 9.0f, 20.0f);
    rr_renderer_line_to(renderer, 18.0f, 13.0f);
    rr_renderer_line_to(renderer, 24.0f, 19.0f);
    rr_renderer_line_to(renderer, 38.0f, 12.0f);
    rr_renderer_quadratic_curve_to(renderer, 30.0f, 34.0f, 18.0f, 35.0f);
    rr_renderer_line_to(renderer, 12.0f, 27.0f);
    rr_renderer_line_to(renderer, 5.0f, 36.0f);
    rr_renderer_line_to(renderer, -5.0f, 36.0f);
    rr_renderer_line_to(renderer, -12.0f, 27.0f);
    rr_renderer_line_to(renderer, -18.0f, 35.0f);
    rr_renderer_quadratic_curve_to(renderer, -30.0f, 34.0f, -38.0f, 12.0f);
    rr_renderer_close_path(renderer);
    apply_carve_style(renderer, glowing, 0);
    rr_renderer_context_state_free(renderer, &mouth_s);

    rr_renderer_context_state_free(renderer, &cstate);
}

// 4. Các biểu cảm khác (nếu face_variant > 0)
static void draw_other_animated_face(struct rr_renderer *renderer, uint8_t face_id, float t, uint8_t glowing)
{
    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    float blink_wave = sinf(t * 2.3f);
    float blink = (blink_wave > 0.94f) ? fmaxf(0.12f, (1.0f - blink_wave) * 14.0f) : 1.0f;
    float look_x = sinf(t * 1.9f) * 2.2f;
    float look_y = cosf(t * 2.5f) * 1.1f;

    if (face_id == 1)
    {
        // Classic Lantern
        float laugh_y = sinf(t * 4.8f) * 1.8f;
        for (int d = -1; d <= 1; d += 2)
        {
            float dir = (float)d;
            struct rr_renderer_context_state s;
            rr_renderer_context_state_init(renderer, &s);
            rr_renderer_translate(renderer, dir * 23.0f + look_x * 0.8f, -11.0f + look_y);
            rr_renderer_scale2(renderer, 1.0f, blink);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0.0f, -11.0f);
            rr_renderer_quadratic_curve_to(renderer, dir * 11.0f, 0.0f, dir * 11.0f, 8.0f);
            rr_renderer_quadratic_curve_to(renderer, 0.0f, 10.0f, -dir * 10.0f, 7.0f);
            rr_renderer_close_path(renderer);
            apply_carve_style(renderer, glowing, 0);
            rr_renderer_context_state_free(renderer, &s);
        }
        struct rr_renderer_context_state nose_s;
        rr_renderer_context_state_init(renderer, &nose_s);
        rr_renderer_translate(renderer, 0.0f, 2.0f + laugh_y * 0.35f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 5.5f, 4.2f);
        apply_carve_style(renderer, glowing, 1);
        rr_renderer_context_state_free(renderer, &nose_s);

        struct rr_renderer_context_state mouth_s;
        rr_renderer_context_state_init(renderer, &mouth_s);
        rr_renderer_translate(renderer, 0.0f, 24.0f + laugh_y * 0.5f);
        rr_renderer_scale2(renderer, 1.0f - 0.05f * sinf(t * 4.8f), 1.0f + 0.16f * sinf(t * 4.8f));
        rr_renderer_translate(renderer, 0.0f, -24.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -34.0f, 14.0f);
        rr_renderer_quadratic_curve_to(renderer, -18.0f, 21.0f, -12.0f, 20.0f);
        rr_renderer_line_to(renderer, -10.0f, 26.0f);
        rr_renderer_line_to(renderer, -3.0f, 26.0f);
        rr_renderer_line_to(renderer, -2.0f, 20.0f);
        rr_renderer_line_to(renderer, 10.0f, 20.0f);
        rr_renderer_quadratic_curve_to(renderer, 22.0f, 20.0f, 34.0f, 14.0f);
        rr_renderer_quadratic_curve_to(renderer, 25.0f, 34.0f, 8.0f, 34.0f);
        rr_renderer_line_to(renderer, 7.0f, 28.0f);
        rr_renderer_line_to(renderer, 1.0f, 28.0f);
        rr_renderer_line_to(renderer, 0.0f, 34.0f);
        rr_renderer_quadratic_curve_to(renderer, -24.0f, 34.0f, -34.0f, 14.0f);
        rr_renderer_close_path(renderer);
        apply_carve_style(renderer, glowing, 0);
        rr_renderer_context_state_free(renderer, &mouth_s);
    }
    else
    {
        // Vampire / Fierce Fangs
        float snarl = sinf(t * 5.2f);
        for (int d = -1; d <= 1; d += 2)
        {
            float dir = (float)d;
            struct rr_renderer_context_state s;
            rr_renderer_context_state_init(renderer, &s);
            rr_renderer_translate(renderer, dir * 24.0f + look_x * 0.5f, -10.0f + snarl * 1.0f);
            rr_renderer_rotate(renderer, dir * snarl * 0.08f);
            rr_renderer_scale2(renderer, 1.0f, blink);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -dir * 12.0f, 4.0f);
            rr_renderer_quadratic_curve_to(renderer, -dir * 2.0f, -11.0f, dir * 13.0f, -8.0f);
            rr_renderer_quadratic_curve_to(renderer, dir * 10.0f, 7.0f, -dir * 12.0f, 4.0f);
            rr_renderer_close_path(renderer);
            apply_carve_style(renderer, glowing, 0);
            rr_renderer_context_state_free(renderer, &s);
        }
        struct rr_renderer_context_state mouth_s;
        rr_renderer_context_state_init(renderer, &mouth_s);
        rr_renderer_translate(renderer, 0.0f, 24.0f);
        rr_renderer_scale2(renderer, 1.0f + 0.04f * snarl, 1.0f + 0.20f * snarl);
        rr_renderer_translate(renderer, 0.0f, -24.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -34.0f, 14.0f);
        rr_renderer_quadratic_curve_to(renderer, -22.0f, 19.0f, -17.0f, 19.0f);
        rr_renderer_line_to(renderer, -13.0f, 29.0f);
        rr_renderer_line_to(renderer, -8.0f, 19.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 20.0f, 8.0f, 19.0f);
        rr_renderer_line_to(renderer, 13.0f, 29.0f);
        rr_renderer_line_to(renderer, 17.0f, 19.0f);
        rr_renderer_quadratic_curve_to(renderer, 22.0f, 19.0f, 34.0f, 14.0f);
        rr_renderer_quadratic_curve_to(renderer, 22.0f, 35.0f, 0.0f, 35.0f);
        rr_renderer_quadratic_curve_to(renderer, -22.0f, 35.0f, -34.0f, 14.0f);
        rr_renderer_close_path(renderer);
        apply_carve_style(renderer, glowing, 0);
        rr_renderer_context_state_free(renderer, &mouth_s);
    }

    rr_renderer_context_state_free(renderer, &cstate);
}

void rr_pumpkin_draw(struct rr_renderer *renderer, float raw_time, uint8_t face_variant)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // 1. Cuống gỗ và mầm lá xanh trên đỉnh bí ngô
    draw_stem_and_leaf(renderer, raw_time);

    // 2. Thân quả bí ngô 3 múi rực rỡ
    draw_pumpkin_hull(renderer);

    // 3. Khuôn mặt biểu cảm đa dạng (nguyên bản mob Pumpkin không cầm vũ khí)
    if (face_variant % 8 == 0)
        draw_fierce_pumpkin_face(renderer, raw_time, 0);
    else
        draw_other_animated_face(renderer, face_variant % 8, raw_time, 0);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_pumpkin_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.4f);
    rr_pumpkin_draw(renderer, 0.0f, 0);
    rr_renderer_context_state_free(renderer, &state);
}
