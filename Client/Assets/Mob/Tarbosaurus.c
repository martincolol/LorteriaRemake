#include <Client/Assets/Mob/Tarbosaurus.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Bảng màu chuẩn Tarbosaurus Mob (Florr.io Prehistoric Crimson Palette)
#define TARBO_PAL_L 0xffc4493d // Đỏ đất nung sáng / Crimson Terracotta
#define TARBO_PAL_D 0xff9b372e // Đỏ sẫm viền & vảy / Deep Crimson
#define TARBO_PAL_M 0xffb04036 // Vằn hổ đỏ thẫm / Mid-tone Crimson stripes

#define TAIL_PIVOT -116.0f
#define HEAD_PIVOT  100.0f
#define HEAD_OFF    50.0f
#define LEG_X      -26.0f

static float tarbo_torso_half(float x)
{
    float t = (x + 26.7f) / 92.0f;
    return (fabsf(t) < 1.0f) ? 54.0f * sqrtf(1.0f - t * t) : 0.0f;
}

static float tarbo_neck_half(float x)
{
    if (x < -12.24f)
        return 0.0f;
    if (x <= 83.84f)
        return 35.8f * 0.86f;
    if (x < 119.65f)
    {
        float term = (x - 83.84f) / 35.81f;
        return (35.8f * 0.86f) * sqrtf(fmaxf(0.0f, 1.0f - term * term));
    }
    return 0.0f;
}

static float tarbo_tail_half(float x)
{
    float u = (x - 74.57f) / 42.9f;
    float e = (fabsf(u) < 1.0f) ? 37.2f * sqrtf(1.0f - u * u) : 0.0f;
    float t = (x > -120.0f && x < 63.0f) ? 35.8f * (x + 120.0f) / 183.0f : 0.0f;
    return fmaxf(e, t);
}

static void tarbo_draw_crescents(struct rr_renderer *renderer, float xHi, float xLo,
                                 float (*halfFn)(float), float k)
{
    rr_renderer_set_fill(renderer, TARBO_PAL_M);
    float xc = xHi;
    int const N = 14;
    while (xc > xLo)
    {
        float A = halfFn(xc) * k - 1.5f;
        if (A < 3.0f)
            break;
        float Bf = A * -0.4f; // Cong vát ngược bám theo cơ bắp giống mẫu HTML
        float Tk = A * 0.3f;
        if (Tk < 3.0f)
            Tk = 3.0f;

        rr_renderer_begin_path(renderer);
        for (int i = 0; i <= N; ++i)
        {
            float u = -1.0f + 2.0f * (float)i / (float)N;
            float q = 1.0f - u * u;
            float px = xc + Bf * q;
            float py = u * A;
            if (i == 0)
                rr_renderer_move_to(renderer, px, py);
            else
                rr_renderer_line_to(renderer, px, py);
        }
        for (int i = N; i >= 0; --i)
        {
            float u = -1.0f + 2.0f * (float)i / (float)N;
            float q = 1.0f - u * u;
            float px = xc + Bf * q - Tk * q;
            float py = u * A;
            rr_renderer_line_to(renderer, px, py);
        }
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        xc -= Tk * 2.2f + 6.0f; // Khoảng cách vằn gap = 6 cho Tarbosaurus
    }
}

void rr_tarbosaurus_tail_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -74.0f, 0.0f);

    // 1. Thân đuôi ngoài D
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 61.13f, 52.17f);
    rr_renderer_line_to(renderer, -120.35f, 16.27f);
    rr_renderer_line_to(renderer, -120.35f, -16.27f);
    rr_renderer_line_to(renderer, 61.13f, -52.17f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 2. Thùy gốc đuôi D
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 74.55f, -53.7f);
    rr_renderer_bezier_curve_to(renderer, 108.77f, -53.7f, 136.51f, -29.66f, 136.51f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 136.51f, 14.24f, 129.98f, 27.9f, 118.36f, 37.97f);
    rr_renderer_bezier_curve_to(renderer, 106.74f, 48.04f, 90.98f, 53.7f, 74.55f, 53.7f);
    rr_renderer_bezier_curve_to(renderer, 40.33f, 53.7f, 12.59f, 29.66f, 12.59f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 12.59f, -29.66f, 40.33f, -53.7f, 74.55f, -53.7f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 3. Khối giữa TAIL_MID D
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 74.57f, -37.18f);
    rr_renderer_bezier_curve_to(renderer, 98.25f, -37.18f, 117.45f, -20.54f, 117.45f, -0.01f);
    rr_renderer_bezier_curve_to(renderer, 117.45f, 9.85f, 112.93f, 19.3f, 104.89f, 26.27f);
    rr_renderer_bezier_curve_to(renderer, 96.85f, 33.24f, 85.94f, 37.16f, 74.57f, 37.16f);
    rr_renderer_bezier_curve_to(renderer, 50.88f, 37.16f, 31.68f, 20.51f, 31.68f, -0.01f);
    rr_renderer_bezier_curve_to(renderer, 31.68f, -20.54f, 50.88f, -37.18f, 74.57f, -37.18f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 4. Khối tam giác TAIL_TRI D
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 63.12f, 35.81f);
    rr_renderer_line_to(renderer, -120.06f, -0.01f);
    rr_renderer_line_to(renderer, 63.12f, -35.82f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 5. Khối giữa TAIL_MID L
    rr_renderer_set_fill(renderer, TARBO_PAL_L);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 74.57f, -37.18f);
    rr_renderer_bezier_curve_to(renderer, 98.25f, -37.18f, 117.45f, -20.54f, 117.45f, -0.01f);
    rr_renderer_bezier_curve_to(renderer, 117.45f, 9.85f, 112.93f, 19.3f, 104.89f, 26.27f);
    rr_renderer_bezier_curve_to(renderer, 96.85f, 33.24f, 85.94f, 37.16f, 74.57f, 37.16f);
    rr_renderer_bezier_curve_to(renderer, 50.88f, 37.16f, 31.68f, 20.51f, 31.68f, -0.01f);
    rr_renderer_bezier_curve_to(renderer, 31.68f, -20.54f, 50.88f, -37.18f, 74.57f, -37.18f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 6. Khối tam giác TAIL_TRI L
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 63.12f, 35.81f);
    rr_renderer_line_to(renderer, -120.06f, -0.01f);
    rr_renderer_line_to(renderer, 63.12f, -35.82f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Hoa văn vằn đuôi (Pattern)
    tarbo_draw_crescents(renderer, 100.0f, -100.0f, tarbo_tail_half, 0.72f);

    // 7. Chóp đuôi bo tròn D
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, -112.0f, 0.0f, 17.0f, 16.4f);
    rr_renderer_fill(renderer);

    // Rãnh sống đuôi D
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -115.0f, -6.6f, 191.0f, 13.2f, 6.6f);
    rr_renderer_fill(renderer);

    // 8. Gai sống đuôi (Tail Spines)
    float tail_spines_x[6] = { 50.0f, 22.0f, -6.0f, -34.0f, -62.0f, -84.0f };
    float tail_spines_l[6] = {  8.5f,  8.0f,  7.5f,   7.0f,   6.2f,   5.5f };
    float tail_spines_w[6] = {  4.2f,  3.9f,  3.6f,   3.3f,   2.9f,   2.5f };
    for (int i = 0; i < 6; ++i)
    {
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, tail_spines_x[i], 0.0f, tail_spines_l[i], tail_spines_w[i]);
        rr_renderer_fill(renderer);
    }

    rr_renderer_context_state_free(renderer, &state);
}

void rr_tarbosaurus_leg_draw(struct rr_renderer *renderer)
{
    // Móng vuốt sau D
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 23.81f, -69.44f);
    rr_renderer_bezier_curve_to(renderer, 27.6f, -71.16f, 32.01f, -71.88f, 38.38f, -72.46f);
    rr_renderer_bezier_curve_to(renderer, 44.74f, -73.04f, 54.91f, -73.65f, 61.99f, -72.94f);
    rr_renderer_bezier_curve_to(renderer, 69.07f, -72.23f, 79.1f, -69.47f, 80.88f, -68.21f);
    rr_renderer_bezier_curve_to(renderer, 82.66f, -66.94f, 74.47f, -66.09f, 72.67f, -65.34f);
    rr_renderer_bezier_curve_to(renderer, 70.87f, -64.58f, 70.11f, -64.19f, 70.07f, -63.65f);
    rr_renderer_bezier_curve_to(renderer, 70.03f, -63.11f, 70.31f, -63.17f, 72.42f, -62.09f);
    rr_renderer_bezier_curve_to(renderer, 74.53f, -61.02f, 83.11f, -58.53f, 82.73f, -57.19f);
    rr_renderer_bezier_curve_to(renderer, 82.34f, -55.86f, 75.93f, -55.69f, 70.12f, -54.08f);
    rr_renderer_bezier_curve_to(renderer, 64.31f, -52.47f, 54.53f, -49.98f, 47.88f, -47.52f);
    rr_renderer_bezier_curve_to(renderer, 41.23f, -45.07f, 34.44f, -41.55f, 30.24f, -39.37f);
    rr_renderer_bezier_curve_to(renderer, 26.04f, -37.2f, 25.18f, -32.92f, 22.67f, -34.48f);
    rr_renderer_bezier_curve_to(renderer, 20.16f, -36.04f, 16.37f, -44.12f, 15.19f, -48.73f);
    rr_renderer_bezier_curve_to(renderer, 14.02f, -53.34f, 14.2f, -58.7f, 15.64f, -62.15f);
    rr_renderer_bezier_curve_to(renderer, 17.07f, -65.6f, 20.02f, -67.72f, 23.81f, -69.44f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Móng vuốt trong L
    rr_renderer_set_fill(renderer, TARBO_PAL_L);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 26.64f, -65.18f);
    rr_renderer_bezier_curve_to(renderer, 29.82f, -66.58f, 34.37f, -67.5f, 39.64f, -68.22f);
    rr_renderer_bezier_curve_to(renderer, 44.91f, -68.94f, 53.51f, -69.49f, 58.26f, -69.5f);
    rr_renderer_bezier_curve_to(renderer, 63.0f, -69.5f, 66.82f, -68.84f, 68.1f, -68.24f);
    rr_renderer_bezier_curve_to(renderer, 69.38f, -67.64f, 66.34f, -66.85f, 65.94f, -65.91f);
    rr_renderer_bezier_curve_to(renderer, 65.55f, -64.97f, 65.29f, -63.56f, 65.73f, -62.62f);
    rr_renderer_bezier_curve_to(renderer, 66.18f, -61.68f, 67.86f, -60.92f, 68.62f, -60.25f);
    rr_renderer_bezier_curve_to(renderer, 69.38f, -59.57f, 71.16f, -59.09f, 70.28f, -58.55f);
    rr_renderer_bezier_curve_to(renderer, 69.41f, -58.01f, 66.99f, -57.88f, 63.36f, -57.0f);
    rr_renderer_bezier_curve_to(renderer, 59.73f, -56.11f, 53.56f, -54.92f, 48.49f, -53.22f);
    rr_renderer_bezier_curve_to(renderer, 43.42f, -51.52f, 37.07f, -48.57f, 32.93f, -46.79f);
    rr_renderer_bezier_curve_to(renderer, 28.79f, -45.01f, 25.77f, -41.91f, 23.66f, -42.53f);
    rr_renderer_bezier_curve_to(renderer, 21.54f, -43.15f, 20.75f, -47.61f, 20.24f, -50.49f);
    rr_renderer_bezier_curve_to(renderer, 19.73f, -53.36f, 19.51f, -57.36f, 20.58f, -59.8f);
    rr_renderer_bezier_curve_to(renderer, 21.64f, -62.25f, 23.47f, -63.77f, 26.64f, -65.18f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Khối đùi hông L
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -42.66f, 9.34f);
    rr_renderer_bezier_curve_to(renderer, -21.94f, 9.34f, -5.14f, 25.81f, -5.14f, 46.14f);
    rr_renderer_bezier_curve_to(renderer, -5.14f, 55.9f, -9.09f, 65.26f, -16.13f, 72.16f);
    rr_renderer_bezier_curve_to(renderer, -23.16f, 79.06f, -32.71f, 82.94f, -42.66f, 82.94f);
    rr_renderer_bezier_curve_to(renderer, -63.38f, 82.94f, -80.18f, 66.46f, -80.18f, 46.14f);
    rr_renderer_bezier_curve_to(renderer, -80.18f, 25.81f, -63.38f, 9.34f, -42.66f, 9.34f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Vành đùi ngoài D với lỗ khoét
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -42.66f, 4.38f);
    rr_renderer_bezier_curve_to(renderer, -19.14f, 4.38f, -0.08f, 23.07f, -0.08f, 46.14f);
    rr_renderer_bezier_curve_to(renderer, -0.08f, 57.22f, -4.57f, 67.84f, -12.55f, 75.67f);
    rr_renderer_bezier_curve_to(renderer, -20.54f, 83.51f, -31.37f, 87.91f, -42.66f, 87.91f);
    rr_renderer_bezier_curve_to(renderer, -66.18f, 87.91f, -85.25f, 69.21f, -85.25f, 46.14f);
    rr_renderer_bezier_curve_to(renderer, -85.25f, 23.07f, -66.18f, 4.38f, -42.66f, 4.38f);
    rr_renderer_move_to(renderer, -42.66f, 15.97f);
    rr_renderer_bezier_curve_to(renderer, -59.78f, 15.97f, -73.66f, 29.48f, -73.66f, 46.14f);
    rr_renderer_bezier_curve_to(renderer, -73.66f, 62.81f, -59.78f, 76.32f, -42.66f, 76.32f);
    rr_renderer_bezier_curve_to(renderer, -25.55f, 76.32f, -11.67f, 62.81f, -11.67f, 46.14f);
    rr_renderer_bezier_curve_to(renderer, -11.67f, 29.48f, -25.55f, 15.97f, -42.66f, 15.97f);
    rr_renderer_fill(renderer);

    // Hai cung cơ bắp đùi uốn tròn
    rr_renderer_set_stroke(renderer, TARBO_PAL_D);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_partial_arc(renderer, -42.66f, 46.14f, 22.0f, (float)M_PI * 0.85f, (float)M_PI * 1.5f, 0);
    rr_renderer_stroke(renderer);

    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_partial_arc(renderer, -42.66f, 46.14f, 10.0f, (float)M_PI * 1.0f, (float)M_PI * 1.4f, 0);
    rr_renderer_stroke(renderer);
}

void rr_tarbosaurus_arm_draw(struct rr_renderer *renderer)
{
    float armLen = 15.0f; // Tarbosaurus chi trước tiêu giảm ngắn 15px
    float clawL = 4.0f;   // Móng vuốt nhỏ 4px

    // Viền ngoài D
    rr_renderer_set_stroke(renderer, TARBO_PAL_D);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_set_line_width(renderer, 8.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 0.0f);
    rr_renderer_line_to(renderer, armLen * 0.55f, 5.0f);
    rr_renderer_line_to(renderer, armLen, 1.5f);
    rr_renderer_stroke(renderer);

    // Lõi trong L
    rr_renderer_set_stroke(renderer, TARBO_PAL_L);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 0.0f);
    rr_renderer_line_to(renderer, armLen * 0.55f, 5.0f);
    rr_renderer_line_to(renderer, armLen, 1.5f);
    rr_renderer_stroke(renderer);

    // 2 móng vuốt
    rr_renderer_set_stroke(renderer, TARBO_PAL_D);
    rr_renderer_set_line_width(renderer, 2.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, armLen, 1.5f);
    rr_renderer_line_to(renderer, armLen + clawL, -1.5f);
    rr_renderer_move_to(renderer, armLen, 1.5f);
    rr_renderer_line_to(renderer, armLen + clawL * 0.9f, clawL);
    rr_renderer_stroke(renderer);
}

void rr_tarbosaurus_body_draw(struct rr_renderer *renderer)
{
    // 1. Thân chính L
    rr_renderer_set_fill(renderer, TARBO_PAL_L);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -26.71f, -61.57f);
    rr_renderer_bezier_curve_to(renderer, 25.76f, -61.57f, 68.29f, -34.01f, 68.29f, -0.01f);
    rr_renderer_bezier_curve_to(renderer, 68.29f, 16.32f, 58.28f, 31.98f, 40.47f, 43.53f);
    rr_renderer_bezier_curve_to(renderer, 22.65f, 55.07f, -1.51f, 61.56f, -26.71f, 61.56f);
    rr_renderer_bezier_curve_to(renderer, -79.17f, 61.56f, -121.7f, 34.0f, -121.7f, -0.01f);
    rr_renderer_bezier_curve_to(renderer, -121.7f, -34.01f, -79.17f, -61.57f, -26.71f, -61.57f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 2. Viền thân D
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -26.72f, -69.86f);
    rr_renderer_bezier_curve_to(renderer, 32.83f, -69.86f, 81.09f, -38.58f, 81.09f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 81.09f, 18.53f, 69.74f, 36.3f, 49.52f, 49.4f);
    rr_renderer_bezier_curve_to(renderer, 29.3f, 62.51f, 1.88f, 69.87f, -26.72f, 69.87f);
    rr_renderer_bezier_curve_to(renderer, -86.26f, 69.87f, -134.52f, 38.59f, -134.52f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, -134.52f, -38.58f, -86.26f, -69.86f, -26.72f, -69.86f);
    rr_renderer_move_to(renderer, -26.72f, -54.01f);
    rr_renderer_bezier_curve_to(renderer, -77.5f, -54.01f, -118.67f, -29.83f, -118.67f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, -118.67f, 29.83f, -77.5f, 54.01f, -26.72f, 54.01f);
    rr_renderer_bezier_curve_to(renderer, 24.07f, 54.01f, 65.24f, 29.83f, 65.24f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 65.24f, -29.83f, 24.07f, -54.01f, -26.72f, -54.01f);
    rr_renderer_fill(renderer);

    // 3. Cổ ngoài D (Tarbosaurus thon hẹp hơn T-Rex)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 84.69f, -42.88f);
    rr_renderer_bezier_curve_to(renderer, 112.21f, -42.88f, 134.52f, -23.69f, 134.52f, -0.03f);
    rr_renderer_bezier_curve_to(renderer, 134.52f, 11.33f, 129.27f, 22.24f, 119.93f, 30.27f);
    rr_renderer_bezier_curve_to(renderer, 110.58f, 38.31f, 97.91f, 42.83f, 84.69f, 42.83f);
    rr_renderer_line_to(renderer, 42.0f, 42.83f);
    rr_renderer_bezier_curve_to(renderer, 18.0f, 42.83f, -2.0f, 23.69f, -2.0f, -0.03f);
    rr_renderer_bezier_curve_to(renderer, -2.0f, -23.69f, 18.0f, -42.88f, 42.0f, -42.88f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 4. Cổ trong L (Tarbosaurus)
    rr_renderer_set_fill(renderer, TARBO_PAL_L);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 83.84f, -30.83f);
    rr_renderer_bezier_curve_to(renderer, 103.62f, -30.83f, 119.65f, -17.04f, 119.65f, -0.03f);
    rr_renderer_bezier_curve_to(renderer, 119.65f, 8.14f, 115.88f, 15.97f, 109.16f, 21.75f);
    rr_renderer_bezier_curve_to(renderer, 102.45f, 27.53f, 93.34f, 30.77f, 83.84f, 30.77f);
    rr_renderer_line_to(renderer, 15.0f, 30.77f);
    rr_renderer_bezier_curve_to(renderer, -2.0f, 30.77f, -16.0f, 17.04f, -16.0f, -0.03f);
    rr_renderer_bezier_curve_to(renderer, -16.0f, -17.04f, -2.0f, -30.83f, 15.0f, -30.83f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Vằn hổ trên cổ và thân
    tarbo_draw_crescents(renderer, 108.0f, 8.0f, tarbo_neck_half, 0.72f);
    tarbo_draw_crescents(renderer, -14.0f, -112.0f, tarbo_torso_half, 0.74f);

    // 5. Đường rãnh sống lưng giữa D
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, 6.31f, -6.65f, 54.33f, 13.26f, 6.63f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -97.01f, -6.65f, 104.97f, 13.26f, 6.63f);
    rr_renderer_fill(renderer);

    // 6. Gai sống lưng (Dorsal Spines)
    float scutes_x[7] = { 50.0f, 26.0f, 0.0f, -26.0f, -52.0f, -78.0f, -98.0f };
    float scutes_l[7] = {  8.5f,  9.5f, 10.5f, 10.5f,   9.5f,   8.0f,   6.5f };
    float scutes_w[7] = {  4.0f,  4.4f,  4.8f,  4.8f,   4.4f,   3.8f,   3.2f };
    for (int i = 0; i < 7; ++i)
    {
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, scutes_x[i], 0.0f, scutes_l[i], scutes_w[i]);
        rr_renderer_fill(renderer);
    }
}

void rr_tarbosaurus_head_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, HEAD_OFF, 0.0f);
    rr_renderer_scale2(renderer, 1.1f, 0.9f);

    // 1. Khung mõm D
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 43.46f, -38.24f);
    rr_renderer_bezier_curve_to(renderer, 64.57f, -38.24f, 81.69f, -21.12f, 81.69f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 81.69f, 10.14f, 77.66f, 19.87f, 70.49f, 27.04f);
    rr_renderer_bezier_curve_to(renderer, 63.32f, 34.21f, 53.6f, 38.24f, 43.46f, 38.24f);
    rr_renderer_line_to(renderer, 18.73f, 38.24f);
    rr_renderer_bezier_curve_to(renderer, -2.39f, 38.24f, -19.51f, 21.12f, -19.51f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, -19.51f, -21.12f, -2.39f, -38.24f, 18.73f, -38.24f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 2. Hộp sọ sau L
    rr_renderer_set_fill(renderer, TARBO_PAL_L);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -22.97f, -50.75f);
    rr_renderer_bezier_curve_to(renderer, 5.6f, -50.75f, 28.77f, -28.03f, 28.77f, -0.01f);
    rr_renderer_bezier_curve_to(renderer, 28.77f, 13.45f, 23.32f, 26.36f, 13.61f, 35.88f);
    rr_renderer_bezier_curve_to(renderer, 3.91f, 45.39f, -9.25f, 50.74f, -22.97f, 50.74f);
    rr_renderer_bezier_curve_to(renderer, -51.55f, 50.74f, -74.71f, 28.02f, -74.71f, -0.01f);
    rr_renderer_bezier_curve_to(renderer, -74.71f, -28.03f, -51.55f, -50.75f, -22.97f, -50.75f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 3. Viền sọ sau D
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -22.98f, -57.59f);
    rr_renderer_bezier_curve_to(renderer, 9.45f, -57.59f, 35.74f, -31.81f, 35.74f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 35.74f, 15.27f, 29.55f, 29.92f, 18.54f, 40.72f);
    rr_renderer_bezier_curve_to(renderer, 7.53f, 51.52f, -7.4f, 57.59f, -22.98f, 57.59f);
    rr_renderer_bezier_curve_to(renderer, -55.4f, 57.59f, -81.69f, 31.81f, -81.69f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, -81.69f, -31.81f, -55.4f, -57.59f, -22.98f, -57.59f);
    rr_renderer_move_to(renderer, -22.98f, -41.61f);
    rr_renderer_bezier_curve_to(renderer, -46.58f, -41.61f, -65.71f, -22.98f, -65.71f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, -65.71f, 22.98f, -46.58f, 41.61f, -22.98f, 41.61f);
    rr_renderer_bezier_curve_to(renderer, 0.62f, 41.61f, 19.76f, 22.98f, 19.76f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 19.76f, -22.98f, 0.62f, -41.61f, -22.98f, -41.61f);
    rr_renderer_fill(renderer);

    // 4. Lõi trong mõm L
    rr_renderer_set_fill(renderer, TARBO_PAL_L);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 44.84f, -22.78f);
    rr_renderer_bezier_curve_to(renderer, 57.42f, -22.78f, 67.61f, -12.58f, 67.61f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 67.61f, 6.04f, 65.21f, 11.83f, 60.94f, 16.1f);
    rr_renderer_bezier_curve_to(renderer, 56.67f, 20.38f, 50.88f, 22.78f, 44.84f, 22.78f);
    rr_renderer_line_to(renderer, 3.26f, 22.78f);
    rr_renderer_bezier_curve_to(renderer, -9.31f, 22.78f, -19.51f, 12.58f, -19.51f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, -19.51f, -12.58f, -9.31f, -22.78f, 3.26f, -22.78f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 5. Trang trí đầu (Head Decor)
    // Lỗ mũi D & M
    rr_renderer_set_fill(renderer, TARBO_PAL_D);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 58.0f, 0.0f, 5.5f, 9.5f);
    rr_renderer_fill(renderer);

    rr_renderer_set_fill(renderer, TARBO_PAL_M);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 56.0f, 0.0f, 3.2f, 6.5f);
    rr_renderer_fill(renderer);

    // Đường rãnh sống mũi
    rr_renderer_set_stroke(renderer, TARBO_PAL_D);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -2.0f, 0.0f);
    rr_renderer_line_to(renderer, 54.0f, 0.0f);
    rr_renderer_stroke(renderer);

    // 3 vảy sống mũi
    float scutes_nose[3][3] = {
        { 12.0f, 6.5f, 2.8f },
        { 28.0f, 7.5f, 3.2f },
        { 42.0f, 6.0f, 2.5f }
    };
    for (int i = 0; i < 3; ++i)
    {
        rr_renderer_set_fill(renderer, TARBO_PAL_D);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, scutes_nose[i][0], 0.0f, scutes_nose[i][1], scutes_nose[i][2]);
        rr_renderer_fill(renderer);

        rr_renderer_set_fill(renderer, TARBO_PAL_M);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, scutes_nose[i][0], 0.0f, scutes_nose[i][1] - 1.6f, scutes_nose[i][2] - 0.9f);
        rr_renderer_fill(renderer);
    }

    // 2 cặp sừng góc đầu (Hornlets)
    for (int sign = -1; sign <= 1; sign += 2)
    {
        float s = (float)sign;
        // Hornlet 1
        struct rr_renderer_context_state sh1;
        rr_renderer_context_state_init(renderer, &sh1);
        rr_renderer_translate(renderer, -30.0f, s * 39.0f);
        rr_renderer_rotate(renderer, s * 0.45f);
        rr_renderer_set_fill(renderer, TARBO_PAL_D);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 9.0f, 4.5f);
        rr_renderer_fill(renderer);
        rr_renderer_set_fill(renderer, TARBO_PAL_M);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 7.0f, 3.3f);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &sh1);

        // Hornlet 2
        struct rr_renderer_context_state sh2;
        rr_renderer_context_state_init(renderer, &sh2);
        rr_renderer_translate(renderer, -44.0f, s * 35.0f);
        rr_renderer_rotate(renderer, s * 0.35f);
        rr_renderer_set_fill(renderer, TARBO_PAL_D);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 7.5f, 4.0f);
        rr_renderer_fill(renderer);
        rr_renderer_set_fill(renderer, TARBO_PAL_M);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 5.5f, 2.8f);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &sh2);
    }

    // ĐẶC TRƯNG RIÊNG CỦA TARBOSAURUS: Cặp gờ sừng trước mắt (Lacrimal Crests)
    for (int sign = -1; sign <= 1; sign += 2)
    {
        float s = (float)sign;
        struct rr_renderer_context_state slc;
        rr_renderer_context_state_init(renderer, &slc);
        rr_renderer_translate(renderer, 14.0f, s * 26.0f);
        rr_renderer_rotate(renderer, s * -0.22f);

        rr_renderer_set_fill(renderer, TARBO_PAL_D);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 7.5f, 3.8f);
        rr_renderer_fill(renderer);

        rr_renderer_set_fill(renderer, TARBO_PAL_M);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 5.0f, 2.2f);
        rr_renderer_fill(renderer);

        rr_renderer_context_state_free(renderer, &slc);
    }

    // Đốm vằn trên đỉnh đầu (Head Stripes)
    rr_renderer_set_fill(renderer, TARBO_PAL_M);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, -16.0f, 0.0f, 4.5f, 11.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, -32.0f, 0.0f, 5.5f, 14.0f);
    rr_renderer_fill(renderer);

    // 6. Mắt và cung mày (Head Half, đối xứng hai bên)
    for (int sign = 1; sign >= -1; sign -= 2)
    {
        struct rr_renderer_context_state eye_state;
        rr_renderer_context_state_init(renderer, &eye_state);
        if (sign == -1)
            rr_renderer_scale2(renderer, 1.0f, -1.0f);

        // Mảng sáng L quanh mắt
        rr_renderer_set_fill(renderer, TARBO_PAL_L);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 3.25f, 32.84f);
        rr_renderer_bezier_curve_to(renderer, -1.55f, 26.59f, 2.46f, 19.27f, 12.21f, 16.48f);
        rr_renderer_bezier_curve_to(renderer, 21.97f, 13.7f, 33.77f, 16.51f, 38.58f, 22.75f);
        rr_renderer_bezier_curve_to(renderer, 24.58f, 21.96f, 11.21f, 25.78f, 3.25f, 32.84f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        // Hốc mắt D
        rr_renderer_set_fill(renderer, TARBO_PAL_D);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 11.61f, 46.48f);
        rr_renderer_bezier_curve_to(renderer, 7.66f, 41.35f, 10.96f, 35.33f, 18.98f, 33.04f);
        rr_renderer_bezier_curve_to(renderer, 27.0f, 30.75f, 36.71f, 33.05f, 40.66f, 38.18f);
        rr_renderer_bezier_curve_to(renderer, 29.16f, 37.58f, 18.2f, 40.71f, 11.61f, 46.48f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        // Cung xương mày D
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -24.95f, 21.11f);
        rr_renderer_bezier_curve_to(renderer, -16.46f, 11.31f, -4.15f, 5.68f, 8.8f, 5.65f);
        rr_renderer_line_to(renderer, 8.83f, 19.0f);
        rr_renderer_bezier_curve_to(renderer, -0.26f, 19.02f, -8.9f, 22.98f, -14.86f, 29.85f);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        // Con ngươi mắt 1 D
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 8.89f, 12.22f, 6.63f);
        rr_renderer_fill(renderer);

        // Con ngươi mắt 2 D
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, -19.86f, 25.5f, 6.64f);
        rr_renderer_fill(renderer);

        rr_renderer_context_state_free(renderer, &eye_state);
    }

    rr_renderer_context_state_free(renderer, &state);
}

void rr_tarbosaurus_draw(struct rr_renderer *renderer, float raw_time)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    float w = raw_time * 3.4f;

    // 1. Đuôi quẫy (pos 0)
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, TAIL_PIVOT, 0.0f);
    rr_renderer_rotate(renderer, 0.15f * sinf(w));
    rr_tarbosaurus_tail_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // 2. Chân sau bước đều (pos 1)
    for (int sign = 1; sign >= -1; sign -= 2)
    {
        float d = (float)sign;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, LEG_X + d * 15.0f * sinf(w), 0.0f);
        rr_renderer_scale2(renderer, 1.0f, d);
        rr_renderer_rotate(renderer, d * 0.07f * sinf(w));
        rr_tarbosaurus_leg_draw(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }

    // 3. Chi trước đung đưa (pos 2)
    for (int sign = 1; sign >= -1; sign -= 2)
    {
        float d = (float)sign;
        float armSwing = sinf(w + 1.2f) * 0.15f;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 26.0f, d * 29.0f);
        rr_renderer_scale2(renderer, 1.0f, d);
        rr_renderer_rotate(renderer, 0.36f + armSwing);
        rr_tarbosaurus_arm_draw(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }

    // 4. Thân & Cổ & Gai lưng (pos 3)
    rr_tarbosaurus_body_draw(renderer);

    // 5. Đầu chuyển động nhịp nhàng (pos 4)
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, HEAD_PIVOT, 0.0f);
    rr_renderer_rotate(renderer, 0.07f * sinf(w * 0.5f + 0.8f));
    rr_tarbosaurus_head_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_tarbosaurus_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 0.36f);
    rr_tarbosaurus_draw(renderer, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}
