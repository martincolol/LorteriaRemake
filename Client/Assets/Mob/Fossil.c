#include <Client/Assets/Mob/Fossil.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Bảng màu hóa thạch sọ khủng long chuẩn (Florr.io Prehistoric Fossil Bone Palette)
#define FOSSIL_COL_BONE   0xffcccccc // Xương trắng ngà hóa thạch (#CCCCCC)
#define FOSSIL_COL_STROKE 0xffaaaaaa // Viền hóa thạch xám sẫm (#AAAAAA)
#define FOSSIL_COL_SOCKET 0xffa3a3a3 // Hốc sọ rỗng lõm sâu (#A3A3A3)

static void draw_fossil_tooth(struct rr_renderer *r, float x, float y, float angle, float w, float h, float stroke_w)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, angle);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -w * 0.5f, 0.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, h * 1.15f, w * 0.5f, 0.0f);
    rr_renderer_close_path(r);

    rr_renderer_set_fill(r, FOSSIL_COL_BONE);
    rr_renderer_fill(r);

    rr_renderer_set_line_width(r, stroke_w);
    rr_renderer_set_stroke(r, FOSSIL_COL_STROKE);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

// ============================================================================
// MẪU 1: HỘP SỌ KHỦNG LONG BẠO CHÚA (Apex Theropod Skull)
// ============================================================================
static void trace_upper_cranium(struct rr_renderer *r)
{
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -58.0f, 6.0f);
    rr_renderer_bezier_curve_to(r, -64.0f, -14.0f, -48.0f, -36.0f, -24.0f, -36.0f);
    rr_renderer_bezier_curve_to(r, -8.0f, -36.0f, 12.0f, -29.0f, 34.0f, -24.0f);
    rr_renderer_bezier_curve_to(r, 52.0f, -20.0f, 58.0f, -8.0f, 52.0f, -1.0f);
    rr_renderer_bezier_curve_to(r, 32.0f, 2.0f, 4.0f, 4.0f, -22.0f, 6.0f);
    rr_renderer_bezier_curve_to(r, -40.0f, 8.0f, -52.0f, 12.0f, -58.0f, 6.0f);
    rr_renderer_close_path(r);
}

static void trace_mandible(struct rr_renderer *r)
{
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -48.0f, 20.0f);
    rr_renderer_bezier_curve_to(r, -48.0f, 5.0f, -24.0f, 3.0f, -6.0f, 10.0f);
    rr_renderer_bezier_curve_to(r, 14.0f, 13.0f, 36.0f, 11.0f, 52.0f, 11.0f);
    rr_renderer_bezier_curve_to(r, 60.0f, 11.0f, 61.0f, 22.0f, 50.0f, 27.0f);
    rr_renderer_bezier_curve_to(r, 28.0f, 34.0f, -8.0f, 38.0f, -32.0f, 36.0f);
    rr_renderer_bezier_curve_to(r, -45.0f, 35.0f, -49.0f, 28.0f, -48.0f, 20.0f);
    rr_renderer_close_path(r);
}

void rr_fossil_var0_draw(struct rr_renderer *r)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_rotate(r, -0.62f);

    // Răng trên
    draw_fossil_tooth(r, 43.0f, -1.0f, 0.12f, 11.5f, 16.5f, 4.2f);
    draw_fossil_tooth(r, 24.0f, 1.0f, 0.08f, 12.5f, 18.5f, 4.2f);
    draw_fossil_tooth(r, 5.0f, 3.0f, 0.05f, 11.5f, 16.0f, 4.2f);
    draw_fossil_tooth(r, -13.0f, 4.0f, 0.02f, 10.0f, 13.5f, 4.0f);

    // Thân hộp sọ trên
    trace_upper_cranium(r);
    rr_renderer_set_fill(r, FOSSIL_COL_BONE);
    rr_renderer_fill(r);

    // Hốc sọ chìm
    struct rr_renderer_context_state clip_st;
    rr_renderer_context_state_init(r, &clip_st);
    trace_upper_cranium(r);
    rr_renderer_clip(r);

    // Hốc 1: Khuyết sau
    struct rr_renderer_context_state sock_st1;
    rr_renderer_context_state_init(r, &sock_st1);
    rr_renderer_translate(r, -44.0f, -10.0f);
    rr_renderer_rotate(r, 0.25f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 6.2f, 9.0f);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &sock_st1);

    // Hốc 2: Hốc mắt tròn
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -21.0f, -14.0f, 12.2f);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);

    // Hốc 3: Hốc trước ổ mắt
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -18.0f);
    rr_renderer_quadratic_curve_to(r, 10.0f, -22.0f, 16.0f, -13.0f);
    rr_renderer_quadratic_curve_to(r, 8.0f, -7.0f, -1.0f, -10.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);

    // Hốc 4: Lỗ mũi
    struct rr_renderer_context_state sock_st4;
    rr_renderer_context_state_init(r, &sock_st4);
    rr_renderer_translate(r, 33.0f, -13.0f);
    rr_renderer_rotate(r, 0.20f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 6.5f, 5.0f);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &sock_st4);

    // Vết nứt sọ
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -9.0f, -35.0f);
    rr_renderer_line_to(r, -13.0f, -28.0f);
    rr_renderer_line_to(r, -8.0f, -24.0f);
    rr_renderer_set_stroke(r, FOSSIL_COL_STROKE);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &clip_st);

    // Viền ngoài sọ trên
    trace_upper_cranium(r);
    rr_renderer_set_line_width(r, 6.5f);
    rr_renderer_set_stroke(r, FOSSIL_COL_STROKE);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    // Hàm dưới hé mở
    struct rr_renderer_context_state jaw_st;
    rr_renderer_context_state_init(r, &jaw_st);
    rr_renderer_translate(r, -34.0f, 16.0f);
    rr_renderer_rotate(r, 0.46f);
    rr_renderer_translate(r, 34.0f, -16.0f);

    // Răng dưới
    draw_fossil_tooth(r, 44.0f, 12.0f, -0.10f, 10.5f, -15.5f, 4.0f);
    draw_fossil_tooth(r, 26.0f, 12.0f, -0.05f, 11.5f, -17.0f, 4.2f);
    draw_fossil_tooth(r, 8.0f, 12.0f, 0.00f, 10.5f, -14.5f, 4.0f);

    trace_mandible(r);
    rr_renderer_set_fill(r, FOSSIL_COL_BONE);
    rr_renderer_fill(r);

    struct rr_renderer_context_state jaw_clip;
    rr_renderer_context_state_init(r, &jaw_clip);
    trace_mandible(r);
    rr_renderer_clip(r);

    struct rr_renderer_context_state jaw_sock;
    rr_renderer_context_state_init(r, &jaw_sock);
    rr_renderer_translate(r, -18.0f, 22.0f);
    rr_renderer_rotate(r, -0.12f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 9.5f, 5.2f);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &jaw_sock);

    rr_renderer_context_state_free(r, &jaw_clip);

    trace_mandible(r);
    rr_renderer_set_line_width(r, 6.5f);
    rr_renderer_set_stroke(r, FOSSIL_COL_STROKE);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &jaw_st);

    rr_renderer_context_state_free(r, &st);
}

// ============================================================================
// MẪU 2: HỘP SỌ KHỦNG LONG 3 SỪNG (Triceratops Horned Skull)
// ============================================================================
static void trace_ceratopsian_skull(struct rr_renderer *r)
{
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -38.0f, 18.0f);
    rr_renderer_bezier_curve_to(r, -64.0f, 14.0f, -70.0f, -14.0f, -54.0f, -36.0f);
    rr_renderer_bezier_curve_to(r, -38.0f, -54.0f, -12.0f, -46.0f, -4.0f, -24.0f);
    rr_renderer_line_to(r, 16.0f, -16.0f);
    rr_renderer_quadratic_curve_to(r, 26.0f, -33.0f, 33.0f, -29.0f);
    rr_renderer_quadratic_curve_to(r, 35.0f, -20.0f, 31.0f, -12.0f);
    rr_renderer_bezier_curve_to(r, 46.0f, -8.0f, 56.0f, 3.0f, 50.0f, 12.0f);
    rr_renderer_quadratic_curve_to(r, 42.0f, 13.0f, 34.0f, 6.0f);
    rr_renderer_bezier_curve_to(r, 16.0f, 8.0f, -2.0f, 10.0f, -14.0f, 20.0f);
    rr_renderer_quadratic_curve_to(r, -22.0f, 27.0f, -28.0f, 18.0f);
    rr_renderer_quadratic_curve_to(r, -33.0f, 19.0f, -38.0f, 18.0f);
    rr_renderer_close_path(r);
}

void rr_fossil_var1_draw(struct rr_renderer *r)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, 2.0f, 0.0f);
    rr_renderer_rotate(r, -0.56f);

    // 1. Sừng trán trên (Brow horn 1 - background)
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -8.0f, -22.0f);
    rr_renderer_quadratic_curve_to(r, 18.0f, -48.0f, 48.0f, -44.0f);
    rr_renderer_quadratic_curve_to(r, 28.0f, -28.0f, 2.0f, -14.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, FOSSIL_COL_BONE);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 6.2f);
    rr_renderer_set_stroke(r, FOSSIL_COL_STROKE);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    // 2. Hàm dưới
    struct rr_renderer_context_state jaw_st;
    rr_renderer_context_state_init(r, &jaw_st);
    rr_renderer_translate(r, -14.0f, 20.0f);
    rr_renderer_rotate(r, 0.32f);
    rr_renderer_translate(r, 14.0f, -20.0f);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -22.0f, 20.0f);
    rr_renderer_bezier_curve_to(r, -10.0f, 12.0f, 16.0f, 13.0f, 40.0f, 13.0f);
    rr_renderer_quadratic_curve_to(r, 49.0f, 13.0f, 46.0f, 22.0f);
    rr_renderer_bezier_curve_to(r, 34.0f, 32.0f, 4.0f, 34.0f, -16.0f, 31.0f);
    rr_renderer_quadratic_curve_to(r, -24.0f, 29.0f, -22.0f, 20.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, FOSSIL_COL_BONE);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 6.2f);
    rr_renderer_set_stroke(r, FOSSIL_COL_STROKE);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &jaw_st);

    // 3. Hộp sọ & vành sọ Ceratopsian
    trace_ceratopsian_skull(r);
    rr_renderer_set_fill(r, FOSSIL_COL_BONE);
    rr_renderer_fill(r);

    struct rr_renderer_context_state clip_st;
    rr_renderer_context_state_init(r, &clip_st);
    trace_ceratopsian_skull(r);
    rr_renderer_clip(r);

    // Hốc vành xòe
    struct rr_renderer_context_state frill_st;
    rr_renderer_context_state_init(r, &frill_st);
    rr_renderer_translate(r, -38.0f, -24.0f);
    rr_renderer_rotate(r, -0.35f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 12.0f, 7.2f);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &frill_st);

    // Hốc thái dương
    struct rr_renderer_context_state temp_st;
    rr_renderer_context_state_init(r, &temp_st);
    rr_renderer_translate(r, -44.0f, -2.0f);
    rr_renderer_rotate(r, -0.15f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 10.5f, 6.5f);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &temp_st);

    // Hốc mắt
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -6.0f, -8.0f, 9.0f);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);

    // Hốc trước ổ mắt
    struct rr_renderer_context_state ant_st;
    rr_renderer_context_state_init(r, &ant_st);
    rr_renderer_translate(r, 21.0f, -3.0f);
    rr_renderer_rotate(r, 0.15f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 0.0f, 8.2f, 5.5f);
    rr_renderer_set_fill(r, FOSSIL_COL_SOCKET);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &ant_st);

    rr_renderer_context_state_free(r, &clip_st);

    // Viền sọ
    trace_ceratopsian_skull(r);
    rr_renderer_set_line_width(r, 6.5f);
    rr_renderer_set_stroke(r, FOSSIL_COL_STROKE);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    // 4. Sừng trán trước (Brow horn 2 - foreground)
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -10.0f, -16.0f);
    rr_renderer_bezier_curve_to(r, 10.0f, -34.0f, 34.0f, -38.0f, 52.0f, -31.0f);
    rr_renderer_bezier_curve_to(r, 34.0f, -19.0f, 14.0f, -14.0f, -4.0f, -6.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, FOSSIL_COL_BONE);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 6.2f);
    rr_renderer_set_stroke(r, FOSSIL_COL_STROKE);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

void rr_fossil_draw(struct rr_renderer *renderer, float raw_time, uint32_t seed)
{
    (void)raw_time;
    uint32_t variant = seed % 2;
    if (variant == 0)
        rr_fossil_var0_draw(renderer);
    else
        rr_fossil_var1_draw(renderer);
}

void rr_fossil_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.45f);
    rr_fossil_var0_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);
}
