#include <Client/Assets/Mob/Ghost.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Mã màu chuẩn 100% trích xuất từ mẫu Florr.io Ghost Mob
#define GHOST_COL_BODY   0xffffe767 // Thân ma vàng sáng dịu
#define GHOST_COL_BORDER 0xffdac558 // Viền ma sẫm
#define GHOST_COL_FOLD   0xffeed75e // Vệt bóng nếp vải

static void trace_ghost_shroud(struct rr_renderer *renderer, float w1, float w2, float w3)
{
    rr_renderer_begin_path(renderer);
    // Vòm đầu ma hơi nhô chóp mũ trùm mềm mại ở đỉnh (0, -56)
    rr_renderer_move_to(renderer, 0.0f, -56.0f);
    rr_renderer_bezier_curve_to(renderer, 26.0f, -56.0f, 38.0f, -32.0f, 41.0f, 2.0f);
    rr_renderer_bezier_curve_to(renderer, 43.0f, 22.0f, 44.0f, 38.0f, 39.0f + w1 * 0.4f, 48.0f);

    // Tà áo 1 (Ngoài cùng bên phải) -> Hõm 1
    rr_renderer_bezier_curve_to(renderer, 36.0f + w1 * 0.4f, 56.0f, 26.0f + w1 * 0.3f, 56.0f, 23.0f + w1 * 0.2f, 44.0f);
    rr_renderer_bezier_curve_to(renderer, 21.0f, 34.0f, 15.0f, 34.0f, 13.0f + w2 * 0.2f, 45.0f);

    // Tà áo 2 (Giữa phải, dài hơn một chút) -> Hõm giữa
    rr_renderer_bezier_curve_to(renderer, 11.0f + w2 * 0.3f, 59.0f, -1.0f + w2 * 0.3f, 59.0f, -3.0f + w2 * 0.2f, 46.0f);
    rr_renderer_bezier_curve_to(renderer, -5.0f, 35.0f, -12.0f, 35.0f, -14.0f + w3 * 0.2f, 45.0f);

    // Tà áo 3 (Giữa trái) -> Hõm trái
    rr_renderer_bezier_curve_to(renderer, -16.0f + w3 * 0.3f, 56.0f, -26.0f + w3 * 0.3f, 55.0f, -28.0f + w3 * 0.2f, 43.0f);
    rr_renderer_bezier_curve_to(renderer, -29.0f, 34.0f, -34.0f, 34.0f, -35.0f - w1 * 0.2f, 43.0f);

    // Tà áo 4 (Ngoài cùng bên trái) vòng lên sườn trái & đỉnh đầu
    rr_renderer_bezier_curve_to(renderer, -37.0f - w1 * 0.3f, 53.0f, -44.0f - w1 * 0.3f, 49.0f, -43.0f - w1 * 0.2f, 36.0f);
    rr_renderer_bezier_curve_to(renderer, -42.0f, 18.0f, -40.0f, -32.0f, -26.0f, -50.0f);
    rr_renderer_bezier_curve_to(renderer, -18.0f, -55.0f, -9.0f, -56.0f, 0.0f, -56.0f);
    rr_renderer_close_path(renderer);
}

void rr_ghost_arm_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state arm_state;
    rr_renderer_context_state_init(renderer, &arm_state);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, GHOST_COL_BODY);
    rr_renderer_set_stroke(renderer, GHOST_COL_BORDER);
    rr_renderer_set_line_width(renderer, 7.0f);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -10.0f);
    rr_renderer_bezier_curve_to(renderer, 16.0f, -12.0f, 26.0f, -3.0f, 24.0f, 6.0f);
    rr_renderer_bezier_curve_to(renderer, 21.0f, 14.0f, 8.0f, 12.0f, 0.0f, 8.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &arm_state);
}

void rr_ghost_body_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Shroud
    trace_ghost_shroud(renderer, 0.0f, 0.0f, 0.0f);
    rr_renderer_set_fill(renderer, GHOST_COL_BODY);
    rr_renderer_fill(renderer);

    // 2. Folds
    rr_renderer_set_stroke(renderer, GHOST_COL_FOLD);
    rr_renderer_set_line_width(renderer, 5.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 22.0f, 12.0f);
    rr_renderer_quadratic_curve_to(renderer, 25.0f, 32.0f, 22.0f, 46.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -13.0f, 16.0f);
    rr_renderer_quadratic_curve_to(renderer, -14.0f, 32.0f, -13.0f, 46.0f);
    rr_renderer_stroke(renderer);

    // Outer stroke
    trace_ghost_shroud(renderer, 0.0f, 0.0f, 0.0f);
    rr_renderer_set_stroke(renderer, GHOST_COL_BORDER);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_stroke(renderer);

    // 3. Eyes
    for (int dir = -1; dir <= 1; dir += 2)
    {
        float fdir = (float)dir;
        struct rr_renderer_context_state eye_state;
        rr_renderer_context_state_init(renderer, &eye_state);
        rr_renderer_translate(renderer, fdir * 13.5f, -18.0f);
        rr_renderer_rotate(renderer, -fdir * 0.28f);

        rr_renderer_set_fill(renderer, GHOST_COL_BORDER);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 8.2f, 5.4f);
        rr_renderer_fill(renderer);

        rr_renderer_context_state_free(renderer, &eye_state);
    }

    // 4. Mouth
    rr_renderer_set_stroke(renderer, GHOST_COL_BORDER);
    rr_renderer_set_line_width(renderer, 5.2f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -11.0f, -3.0f);
    rr_renderer_quadratic_curve_to(renderer, -5.5f, 3.5f, 0.0f, -1.5f);
    rr_renderer_quadratic_curve_to(renderer, 5.5f, 3.5f, 11.0f, -3.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

void rr_ghost_wisp_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_fill(renderer, GHOST_COL_BODY);
    rr_renderer_set_stroke(renderer, GHOST_COL_BORDER);
    rr_renderer_set_line_width(renderer, 4.8f);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -9.0f);
    rr_renderer_quadratic_curve_to(renderer, 6.0f, -1.0f, 5.0f, 4.0f);
    rr_renderer_partial_arc(renderer, 0.0f, 4.0f, 5.0f, 0.0f, (float)M_PI, 0);
    rr_renderer_quadratic_curve_to(renderer, -6.0f, -1.0f, 0.0f, -9.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

void rr_ghost_draw(struct rr_renderer *renderer, float raw_time)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    float bobY = sinf(raw_time * 2.8f) * 9.0f;
    float tilt = sinf(raw_time * 1.9f) * 0.045f;
    float wave = raw_time * 4.2f;

    rr_renderer_translate(renderer, 0.0f, bobY);
    rr_renderer_rotate(renderer, tilt);

    // --- 1. ĐÔI TAY MA TRƠI HAI BÊN ---
    for (int dir = -1; dir <= 1; dir += 2)
    {
        float fdir = (float)dir;
        float armFlap = sinf(wave + (dir == 1 ? 0.5f : 0.0f)) * 0.14f;

        struct rr_renderer_context_state arm_state;
        rr_renderer_context_state_init(renderer, &arm_state);
        rr_renderer_translate(renderer, fdir * 32.0f, -2.0f);
        rr_renderer_scale2(renderer, fdir, 1.0f);
        rr_renderer_rotate(renderer, 0.42f + armFlap);
        rr_ghost_arm_draw(renderer);
        rr_renderer_context_state_free(renderer, &arm_state);
    }

    // --- 2. THÂN MA ---
    rr_ghost_body_draw(renderer);

    // --- 3. ĐỐM LỬA MA TRƠI ---
    float wispY = sinf(raw_time * 3.6f + 1.2f) * 4.5f;
    for (int dir = -1; dir <= 1; dir += 2)
    {
        float fdir = (float)dir;
        struct rr_renderer_context_state wisp_state;
        rr_renderer_context_state_init(renderer, &wisp_state);
        rr_renderer_translate(renderer, fdir * 58.0f, -22.0f + fdir * wispY);
        rr_ghost_wisp_draw(renderer);
        rr_renderer_context_state_free(renderer, &wisp_state);
    }

    rr_renderer_context_state_free(renderer, &state);
}

void rr_ghost_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_global_alpha(renderer, 0.80f);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.35f);
    rr_ghost_draw(renderer, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}
