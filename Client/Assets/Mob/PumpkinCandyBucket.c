#include <Client/Assets/Mob/PumpkinCandyBucket.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Palette
#define PAL_BODY_FILL          0xfffa8136
#define PAL_BODY_STROKE        0xffba5c21
#define PAL_BODY_SHADOW        0xffe06b22
#define PAL_CAVITY_WALL        0xff7a3512
#define PAL_CAVITY_DEEP        0xff2d1408
#define PAL_STEM_FILL          0xff63b325
#define PAL_STEM_STROKE        0xff42761a
#define PAL_HANDLE_FILL        0xff4a2e1b
#define PAL_HANDLE_STROKE      0xff2a180d
#define PAL_CARVE_DARK         0xff2d1408
#define PAL_CARVE_GLOW         0xffffe14a
#define PAL_CARVE_GLOW_STROKE  0xff8f3f12

// Candy colors
#define CANDY_WHITE            0xfffffdf7
#define CANDY_STICK_BASE       0xff9e8c7a
#define CANDY_CORN_WHITE       0xfffff8eb
#define CANDY_CORN_YELLOW      0xffffe14a
#define CANDY_CORN_STROKE      0xff9e4716
#define CANDY_BONE_FILL        0xfff5f0e6
#define CANDY_BONE_STROKE      0xff9e9589

static void apply_carve_style(struct rr_renderer *renderer, uint8_t glowing, float thin_stroke)
{
    if (glowing)
    {
        rr_renderer_set_fill(renderer, PAL_CARVE_GLOW);
        rr_renderer_set_stroke(renderer, PAL_CARVE_GLOW_STROKE);
        rr_renderer_set_line_width(renderer, thin_stroke ? 3.2f : 4.0f);
    }
    else
    {
        rr_renderer_set_fill(renderer, PAL_CARVE_DARK);
        rr_renderer_set_stroke(renderer, PAL_CARVE_DARK);
        rr_renderer_set_line_width(renderer, thin_stroke ? 2.2f : 3.2f);
    }
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

// 1. Kẹo bọc giấy xoắn 2 đầu (Wrapped Twist Candy)
static void draw_wrapped_candy(struct rr_renderer *renderer, float x, float y, float rot,
                               uint32_t fill_col, uint32_t stroke_col, uint32_t stripe_col, float scale)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, scale);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 2 đầu giấy xoắn
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, dir * 10.0f, 0.0f);
        rr_renderer_line_to(renderer, dir * 22.0f, -9.0f);
        rr_renderer_quadratic_curve_to(renderer, dir * 25.0f, 0.0f, dir * 22.0f, 9.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, fill_col);
        rr_renderer_fill(renderer);
        rr_renderer_set_line_width(renderer, 4.2f);
        rr_renderer_set_stroke(renderer, stroke_col);
        rr_renderer_stroke(renderer);
    }

    // Viên kẹo bầu dục
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 13.5f, 9.8f);
    rr_renderer_set_fill(renderer, fill_col);
    rr_renderer_fill(renderer);

    // Sọc trang trí
    rr_renderer_set_stroke(renderer, stripe_col);
    rr_renderer_set_line_width(renderer, 3.2f);
    for (int s = -5; s <= 5; s += 10)
    {
        float sx = (float)s;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, sx - 2.0f, -8.0f);
        rr_renderer_quadratic_curve_to(renderer, sx + 2.0f, 0.0f, sx - 2.0f, 8.0f);
        rr_renderer_stroke(renderer);
    }

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 13.5f, 9.8f);
    rr_renderer_set_line_width(renderer, 4.4f);
    rr_renderer_set_stroke(renderer, stroke_col);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cs);
}

// 2. Kẹo mút tròn xoắn ốc có que cắm (Swirl Lollipop)
static void draw_lollipop(struct rr_renderer *renderer, float x, float y, float rot,
                          uint32_t base_col, uint32_t swirl_col, uint32_t stroke_col, float scale)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, scale);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Que kẹo mút cắm xuống dưới
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 12.0f);
    rr_renderer_line_to(renderer, 0.0f, 42.0f);
    rr_renderer_set_line_width(renderer, 7.5f);
    rr_renderer_set_stroke(renderer, CANDY_STICK_BASE);
    rr_renderer_stroke(renderer);
    rr_renderer_set_line_width(renderer, 3.8f);
    rr_renderer_set_stroke(renderer, CANDY_WHITE);
    rr_renderer_stroke(renderer);

    // Đầu kẹo tròn
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, 0.0f, 16.5f);
    rr_renderer_set_fill(renderer, base_col);
    rr_renderer_fill(renderer);

    // Đường xoắn ốc
    rr_renderer_begin_path(renderer);
    for (float a = 0.0f; a <= 3.2f * (float)M_PI; a += 0.25f)
    {
        float r = a * 1.5f;
        float px = cosf(a) * r;
        float py = sinf(a) * r;
        if (a < 0.01f)
            rr_renderer_move_to(renderer, px, py);
        else
            rr_renderer_line_to(renderer, px, py);
    }
    rr_renderer_set_stroke(renderer, swirl_col);
    rr_renderer_set_line_width(renderer, 3.6f);
    rr_renderer_stroke(renderer);

    // Viền kẹo mút
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, 0.0f, 16.5f);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_set_stroke(renderer, stroke_col);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cs);
}

// 3. Kẹo bắp Halloween 3 màu (Candy Corn)
static void draw_candy_corn(struct rr_renderer *renderer, float x, float y, float rot, float scale)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, scale);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Thân cam
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -16.0f);
    rr_renderer_quadratic_curve_to(renderer, 12.0f, 6.0f, 10.0f, 13.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, 17.0f, -10.0f, 13.0f);
    rr_renderer_quadratic_curve_to(renderer, -12.0f, 6.0f, 0.0f, -16.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BODY_FILL);
    rr_renderer_fill(renderer);

    // Chóp trắng
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -16.0f);
    rr_renderer_quadratic_curve_to(renderer, 6.0f, -8.0f, 5.0f, -6.0f);
    rr_renderer_line_to(renderer, -5.0f, -6.0f);
    rr_renderer_quadratic_curve_to(renderer, -6.0f, -8.0f, 0.0f, -16.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, CANDY_CORN_WHITE);
    rr_renderer_fill(renderer);

    // Đáy vàng
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -9.0f, 6.0f);
    rr_renderer_line_to(renderer, 9.0f, 6.0f);
    rr_renderer_quadratic_curve_to(renderer, 10.0f, 13.0f, 0.0f, 17.0f);
    rr_renderer_quadratic_curve_to(renderer, -10.0f, 13.0f, -9.0f, 6.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, CANDY_CORN_YELLOW);
    rr_renderer_fill(renderer);

    // Viền kẹo bắp
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -16.0f);
    rr_renderer_quadratic_curve_to(renderer, 12.0f, 6.0f, 10.0f, 13.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, 17.0f, -10.0f, 13.0f);
    rr_renderer_quadratic_curve_to(renderer, -12.0f, 6.0f, 0.0f, -16.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_line_width(renderer, 4.2f);
    rr_renderer_set_stroke(renderer, CANDY_CORN_STROKE);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cs);
}

// 4. Kẹo khúc xương trắng (Spooky Bone Candy cho Dạng 2)
static void draw_bone_candy(struct rr_renderer *renderer, float x, float y, float rot, float scale)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, scale);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -14.0f, -5.0f);
    rr_renderer_line_to(renderer, 14.0f, -5.0f);
    rr_renderer_quadratic_curve_to(renderer, 22.0f, -12.0f, 22.0f, -4.0f);
    rr_renderer_quadratic_curve_to(renderer, 24.0f, 0.0f, 22.0f, 4.0f);
    rr_renderer_quadratic_curve_to(renderer, 22.0f, 12.0f, 14.0f, 5.0f);
    rr_renderer_line_to(renderer, -14.0f, 5.0f);
    rr_renderer_quadratic_curve_to(renderer, -22.0f, 12.0f, -22.0f, 4.0f);
    rr_renderer_quadratic_curve_to(renderer, -24.0f, 0.0f, -22.0f, -4.0f);
    rr_renderer_quadratic_curve_to(renderer, -22.0f, -12.0f, -14.0f, -5.0f);
    rr_renderer_close_path(renderer);

    rr_renderer_set_fill(renderer, CANDY_BONE_FILL);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 4.2f);
    rr_renderer_set_stroke(renderer, CANDY_BONE_STROKE);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cs);
}

// 5. Kẹo viên tròn / Kẹo nhãn cầu
static void draw_round_candy(struct rr_renderer *renderer, float x, float y, float r,
                             uint32_t fill_col, uint32_t stroke_col, uint32_t inner_col)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, x, y);

    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, 0.0f, r);
    rr_renderer_set_fill(renderer, fill_col);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 4.2f);
    rr_renderer_set_stroke(renderer, stroke_col);
    rr_renderer_stroke(renderer);

    if (inner_col != 0)
    {
        // Tròng mắt
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0.0f, -1.0f, r * 0.52f);
        rr_renderer_set_fill(renderer, inner_col);
        rr_renderer_fill(renderer);

        // Đồng tử
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0.0f, -1.0f, r * 0.24f);
        rr_renderer_set_fill(renderer, 0xff2b1638);
        rr_renderer_fill(renderer);
    }

    rr_renderer_context_state_free(renderer, &cs);
}

// Quai xách & lòng rổ chứa đầy kẹo
static void draw_bucket_back_and_candies(struct rr_renderer *renderer, uint8_t variant, float t)
{
    float candy_bob = sinf(t * 3.8f) * 1.8f;

    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Quai xách vòm phía trên rổ
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -54.0f, -36.0f);
    rr_renderer_bezier_curve_to(renderer, -60.0f, -108.0f, 60.0f, -108.0f, 54.0f, -36.0f);
    rr_renderer_set_stroke(renderer, PAL_HANDLE_STROKE);
    rr_renderer_set_line_width(renderer, 14.5f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_HANDLE_FILL);
    rr_renderer_set_line_width(renderer, 7.5f);
    rr_renderer_stroke(renderer);

    // Lá bí & tua xoắn xanh bên chân quai trái
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -48.0f, -40.0f);
    rr_renderer_bezier_curve_to(renderer, -66.0f, -54.0f, -76.0f, -42.0f, -68.0f, -32.0f);
    rr_renderer_bezier_curve_to(renderer, -62.0f, -26.0f, -54.0f, -32.0f, -60.0f, -39.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 8.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 3.8f);
    rr_renderer_stroke(renderer);

    // 2. Miệng rổ bí khoét mở (lớp sau)
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, -40.0f, 49.0f, 15.0f);
    rr_renderer_set_fill(renderer, PAL_CAVITY_WALL);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 6.8f);
    rr_renderer_set_stroke(renderer, PAL_BODY_STROKE);
    rr_renderer_stroke(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, -38.0f, 43.0f, 11.5f);
    rr_renderer_set_fill(renderer, PAL_CAVITY_DEEP);
    rr_renderer_fill(renderer);

    // 3. Các viên kẹo đung đưa
    struct rr_renderer_context_state candy_cs;
    rr_renderer_context_state_init(renderer, &candy_cs);
    rr_renderer_translate(renderer, 0.0f, candy_bob);

    if (variant == 1)
    {
        // Dạng 1: Kẹo Ngọt Rực Rỡ (Lollipop Đỏ-Vàng, Kẹo Xoắn Hồng & Xanh, Kẹo Bắp, Kẹo Viên)
        draw_lollipop(renderer, -18.0f, -62.0f, -0.28f, 0xffff5e7e, 0xffffe14a, 0xffad2e48, 0.95f);
        draw_candy_corn(renderer, 26.0f, -54.0f, 0.35f, 1.0f);
        draw_round_candy(renderer, 2.0f, -55.0f, 11.5f, 0xff7eef6d, 0xff439936, 0);
        draw_wrapped_candy(renderer, 16.0f, -42.0f, 0.22f, 0xff47d1ff, 0xff1f7fa3, 0xfffffdf7, 0.92f);
        draw_wrapped_candy(renderer, -22.0f, -40.0f, -0.18f, 0xffff73b5, 0xffb0356f, 0xffffe14a, 0.95f);
        draw_candy_corn(renderer, -2.0f, -41.0f, -0.08f, 0.95f);
        draw_round_candy(renderer, 33.0f, -39.0f, 9.5f, 0xffffe14a, 0xffb5891b, 0);
    }
    else
    {
        // Dạng 2: Kẹo Ma Quái (Kẹo Khúc Xương, Lollipop Tím Ma Thuật, Kẹo Nhãn Cầu, Kẹo Tím & Cam)
        draw_bone_candy(renderer, 18.0f, -58.0f, 0.45f, 0.96f);
        draw_lollipop(renderer, -19.0f, -63.0f, -0.25f, 0xffb359ff, 0xffffe14a, 0xff61229e, 0.95f);
        draw_candy_corn(renderer, -2.0f, -54.0f, 0.08f, 0.95f);
        draw_wrapped_candy(renderer, -23.0f, -41.0f, -0.22f, 0xff7eef6d, 0xff3b8c2e, 0xff2d1408, 0.94f);
        draw_round_candy(renderer, 4.0f, -42.0f, 12.0f, 0xfff5f0e6, 0xff8b7d99, 0xffb359ff);
        draw_wrapped_candy(renderer, 24.0f, -40.0f, 0.25f, 0xffff8533, 0xff9e3d0e, 0xff2d1408, 0.90f);
    }

    rr_renderer_context_state_free(renderer, &candy_cs);
    rr_renderer_context_state_free(renderer, &cs);
}

// Thân rổ bí ngô phía trước
static void draw_bucket_front_body(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Đường bao thân rổ bí ngô 3 múi
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -49.0f, -40.0f);
    rr_renderer_bezier_curve_to(renderer, -28.0f, -28.0f, 28.0f, -28.0f, 49.0f, -40.0f);
    rr_renderer_bezier_curve_to(renderer, 64.0f, -32.0f, 78.0f, -6.0f, 75.0f, 24.0f);
    rr_renderer_bezier_curve_to(renderer, 72.0f, 42.0f, 54.0f, 52.0f, 36.0f, 53.0f);
    rr_renderer_bezier_curve_to(renderer, 22.0f, 54.0f, 10.0f, 50.0f, 0.0f, 49.0f);
    rr_renderer_bezier_curve_to(renderer, -10.0f, 50.0f, -22.0f, 54.0f, -36.0f, 53.0f);
    rr_renderer_bezier_curve_to(renderer, -54.0f, 52.0f, -72.0f, 42.0f, -75.0f, 24.0f);
    rr_renderer_bezier_curve_to(renderer, -78.0f, -6.0f, -64.0f, -32.0f, -49.0f, -40.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BODY_FILL);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, PAL_BODY_STROKE);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_stroke(renderer);

    // 2 rãnh múi bí mặt trước
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, dir * 25.0f, -31.0f);
        rr_renderer_bezier_curve_to(renderer, dir * 38.0f, -8.0f, dir * 38.0f, 22.0f, dir * 25.0f, 45.0f);
        rr_renderer_stroke(renderer);
    }

    // Đinh tán chốt quai hai bên
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, dir * 52.0f, -35.0f, 6.2f);
        rr_renderer_set_fill(renderer, 0xffffe14a);
        rr_renderer_fill(renderer);
        rr_renderer_set_line_width(renderer, 4.2f);
        rr_renderer_set_stroke(renderer, PAL_HANDLE_STROKE);
        rr_renderer_stroke(renderer);
    }

    // Lá bí nhỏ vắt bên phải
    struct rr_renderer_context_state leaf_cs;
    rr_renderer_context_state_init(renderer, &leaf_cs);
    rr_renderer_translate(renderer, 44.0f, -38.0f);
    rr_renderer_rotate(renderer, 0.32f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 13.0f, -12.0f, 25.0f, -4.0f);
    rr_renderer_quadratic_curve_to(renderer, 19.0f, 6.0f, 10.0f, 7.0f);
    rr_renderer_quadratic_curve_to(renderer, 4.0f, 6.0f, 0.0f, 0.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STEM_FILL);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 5.5f);
    rr_renderer_stroke(renderer);
    rr_renderer_context_state_free(renderer, &leaf_cs);

    rr_renderer_context_state_free(renderer, &cs);
}

// Khuôn mặt rổ bí ngô cho 2 dạng
static void draw_bucket_face(struct rr_renderer *renderer, uint8_t variant, float t)
{
    struct rr_renderer_context_state cs;
    rr_renderer_context_state_init(renderer, &cs);
    rr_renderer_translate(renderer, 0.0f, 4.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    float blink_wave = sinf(t * 2.3f);
    float blink = (blink_wave > 0.94f) ? fmaxf(0.12f, (1.0f - blink_wave) * 14.0f) : 1.0f;
    float look_x = sinf(t * 1.9f) * 2.0f;
    float look_y = cosf(t * 2.5f) * 1.0f;

    if (variant == 1)
    {
        // Dạng 1: Cheerful Jack Face
        float laugh_y = sinf(t * 4.8f) * 1.6f;
        for (int d = -1; d <= 1; d += 2)
        {
            float dir = (float)d;
            struct rr_renderer_context_state s;
            rr_renderer_context_state_init(renderer, &s);
            rr_renderer_translate(renderer, dir * 23.0f + look_x * 0.8f, -10.0f + look_y);
            rr_renderer_scale2(renderer, 1.0f, blink);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0.0f, -10.0f);
            rr_renderer_quadratic_curve_to(renderer, dir * 11.0f, 0.0f, dir * 11.0f, 7.5f);
            rr_renderer_quadratic_curve_to(renderer, 0.0f, 9.5f, -dir * 10.0f, 6.5f);
            rr_renderer_close_path(renderer);
            apply_carve_style(renderer, 0, 0);
            rr_renderer_context_state_free(renderer, &s);
        }

        // Mũi nhỏ
        struct rr_renderer_context_state nose_s;
        rr_renderer_context_state_init(renderer, &nose_s);
        rr_renderer_translate(renderer, 0.0f, 2.0f + laugh_y * 0.35f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 5.2f, 4.0f);
        apply_carve_style(renderer, 0, 1);
        rr_renderer_context_state_free(renderer, &nose_s);

        // Miệng cười rộng truyền thống
        struct rr_renderer_context_state mouth_s;
        rr_renderer_context_state_init(renderer, &mouth_s);
        rr_renderer_translate(renderer, 0.0f, 23.0f + laugh_y * 0.5f);
        rr_renderer_scale2(renderer, 1.0f - 0.04f * sinf(t * 4.8f), 1.0f + 0.14f * sinf(t * 4.8f));
        rr_renderer_translate(renderer, 0.0f, -23.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -33.0f, 13.0f);
        rr_renderer_quadratic_curve_to(renderer, -18.0f, 20.0f, -12.0f, 19.0f);
        rr_renderer_line_to(renderer, -10.0f, 25.0f);
        rr_renderer_line_to(renderer, -3.0f, 25.0f);
        rr_renderer_line_to(renderer, -2.0f, 19.0f);
        rr_renderer_line_to(renderer, 10.0f, 19.0f);
        rr_renderer_quadratic_curve_to(renderer, 22.0f, 19.0f, 33.0f, 13.0f);
        rr_renderer_quadratic_curve_to(renderer, 24.0f, 33.0f, 8.0f, 33.0f);
        rr_renderer_line_to(renderer, 7.0f, 27.0f);
        rr_renderer_line_to(renderer, 1.0f, 27.0f);
        rr_renderer_line_to(renderer, 0.0f, 33.0f);
        rr_renderer_quadratic_curve_to(renderer, -23.0f, 33.0f, -33.0f, 13.0f);
        rr_renderer_close_path(renderer);
        apply_carve_style(renderer, 0, 0);
        rr_renderer_context_state_free(renderer, &mouth_s);
    }
    else
    {
        // Dạng 2: Spooky Fanged Monster Face
        float snarl = sinf(t * 5.2f);
        for (int d = -1; d <= 1; d += 2)
        {
            float dir = (float)d;
            struct rr_renderer_context_state s;
            rr_renderer_context_state_init(renderer, &s);
            rr_renderer_translate(renderer, dir * 24.0f + look_x * 0.5f, -9.0f + snarl * 0.9f);
            rr_renderer_rotate(renderer, dir * snarl * 0.08f);
            rr_renderer_scale2(renderer, 1.0f, blink);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -dir * 12.0f, 4.0f);
            rr_renderer_quadratic_curve_to(renderer, -dir * 2.0f, -10.5f, dir * 13.0f, -7.5f);
            rr_renderer_quadratic_curve_to(renderer, dir * 10.0f, 6.5f, -dir * 12.0f, 4.0f);
            rr_renderer_close_path(renderer);
            apply_carve_style(renderer, 0, 0);
            rr_renderer_context_state_free(renderer, &s);
        }

        // Mũi tam giác ngược
        struct rr_renderer_context_state nose_s;
        rr_renderer_context_state_init(renderer, &nose_s);
        rr_renderer_translate(renderer, 0.0f, 2.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 0.0f, -4.0f);
        rr_renderer_line_to(renderer, 5.5f, 4.0f);
        rr_renderer_line_to(renderer, -5.5f, 4.0f);
        rr_renderer_close_path(renderer);
        apply_carve_style(renderer, 0, 1);
        rr_renderer_context_state_free(renderer, &nose_s);

        // Miệng nhe nanh nhọn
        struct rr_renderer_context_state mouth_s;
        rr_renderer_context_state_init(renderer, &mouth_s);
        rr_renderer_translate(renderer, 0.0f, 23.0f);
        rr_renderer_scale2(renderer, 1.0f + 0.04f * snarl, 1.0f + 0.18f * snarl);
        rr_renderer_translate(renderer, 0.0f, -23.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -34.0f, 13.0f);
        rr_renderer_quadratic_curve_to(renderer, -22.0f, 18.0f, -17.0f, 18.0f);
        rr_renderer_line_to(renderer, -13.0f, 28.0f);
        rr_renderer_line_to(renderer, -8.0f, 18.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 19.0f, 8.0f, 18.0f);
        rr_renderer_line_to(renderer, 13.0f, 28.0f);
        rr_renderer_line_to(renderer, 17.0f, 18.0f);
        rr_renderer_quadratic_curve_to(renderer, 22.0f, 18.0f, 34.0f, 13.0f);
        rr_renderer_quadratic_curve_to(renderer, 22.0f, 34.0f, 0.0f, 34.0f);
        rr_renderer_quadratic_curve_to(renderer, -22.0f, 34.0f, -34.0f, 13.0f);
        rr_renderer_close_path(renderer);
        apply_carve_style(renderer, 0, 0);
        rr_renderer_context_state_free(renderer, &mouth_s);
    }

    rr_renderer_context_state_free(renderer, &cs);
}

void rr_pumpkin_candy_bucket_draw(struct rr_renderer *renderer, float raw_time, uint8_t variant)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    uint8_t v = (variant == 2) ? 2 : 1;

    // 1. Quai xách, lòng rổ và kẹo
    draw_bucket_back_and_candies(renderer, v, raw_time);

    // 2. Thân rổ mặt trước
    draw_bucket_front_body(renderer);

    // 3. Biểu cảm khuôn mặt
    draw_bucket_face(renderer, v, raw_time);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_pumpkin_candy_bucket_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.4f);
    rr_pumpkin_candy_bucket_draw(renderer, 0.0f, 1);
    rr_renderer_context_state_free(renderer, &state);
}
