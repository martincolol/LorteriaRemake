#include <Client/Assets/Mob/Spinosaurus.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// =====================================================================
// Bảng màu chuẩn Spinosaurus Mob (florr.io top-down flat vector)
// =====================================================================
#define SPINO_PAL_BODY   0xff6d8d49 // Thân xanh lá đất (#6D8D49)
#define SPINO_PAL_BORDER 0xff59733c // Viền thân tối hơn 18% (#59733C)
#define SPINO_PAL_HEAD   0xff6d8d49 // Đầu cùng màu thân
#define SPINO_PAL_SAIL   0xffbf7a36 // Dải sống lưng & mào cam đất (#BF7A36)
#define SPINO_PAL_SAIL_B 0xff99622b // Viền sống lưng tối hơn 20% (#99622B)
#define SPINO_PAL_MARK   0xff627f42 // Họa tiết lưỡi liềm (#627F42)

struct spino_pt {
    float x;
    float w;
};

static float eval_spino_profile(float x, const struct spino_pt *pts, int n)
{
    if (x <= pts[0].x) return pts[0].w;
    if (x >= pts[n - 1].x) return pts[n - 1].w;
    int i = 0;
    while (x > pts[i + 1].x && i < n - 2) i++;
    float x0 = pts[i].x;
    float h = pts[i + 1].x - x0;
    if (h <= 0.0001f) return pts[i].w;
    float t = (x - x0) / h;
    float t2 = t * t;
    float t3 = t2 * t;

    float m0 = (i == 0) ? (pts[1].w - pts[0].w) / h : (pts[i + 1].w - pts[i - 1].w) / (pts[i + 1].x - pts[i - 1].x);
    float m1 = (i == n - 2) ? (pts[n - 1].w - pts[n - 2].w) / h : (pts[i + 2].w - pts[i].w) / (pts[i + 2].x - pts[i].x);

    float v = (2.0f * t3 - 3.0f * t2 + 1.0f) * pts[i].w + (t3 - 2.0f * t2 + t) * h * m0
            + (-2.0f * t3 + 3.0f * t2) * pts[i + 1].w + (t3 - t2) * h * m1;
    return v < 0.0f ? 0.0f : v;
}

// Đuôi 8 điểm (chiều dài 336px)
static const struct spino_pt SPINO_TAIL_PROFILE[] = {
    {0.0f, 46.0f}, {60.0f, 42.0f}, {120.0f, 34.0f}, {186.0f, 26.0f},
    {252.0f, 17.0f}, {306.0f, 8.0f}, {326.4f, 4.0f}, {336.0f, 0.0f}
};
#define SPINO_TAIL_PT_COUNT 8

// Cổ 7 điểm (x từ 43 đến 225)
static const struct spino_pt SPINO_NECK_PROFILE[] = {
    {43.0f, 0.0f}, {47.0f, 20.0f}, {59.0f, 31.0f}, {81.0f, 35.0f},
    {135.0f, 31.0f}, {185.0f, 27.0f}, {225.0f, 25.0f}
};
#define SPINO_NECK_PT_COUNT 7

// Sống lưng 8 điểm
static const struct spino_pt SPINO_SAIL_PROFILE[] = {
    {-133.6f, 0.0f}, {-124.0f, 10.8f}, {-85.6f, 25.2f}, {-23.2f, 32.4f},
    {36.8f, 33.6f}, {84.8f, 26.4f}, {113.6f, 13.2f}, {125.6f, 0.0f}
};
#define SPINO_SAIL_PT_COUNT 8

// Đầu 14 điểm (mõm kéo dài thêm 34%, -34 đến 223)
static const struct spino_pt SPINO_HEAD_PROFILE[] = {
    {-34.0f, 0.0f}, {-30.0f, 16.0f}, {-18.0f, 32.0f}, {0.0f, 42.0f},
    {24.0f, 43.0f}, {46.0f, 38.0f}, {78.2f, 32.0f}, {118.4f, 26.0f},
    {158.6f, 22.0f}, {185.4f, 21.0f}, {201.4f, 20.0f}, {212.2f, 15.0f},
    {218.9f, 8.0f}, {223.0f, 0.0f}
};
#define SPINO_HEAD_PT_COUNT 14

// Mào mũi 6 điểm (34 đến 161.2)
static const struct spino_pt SPINO_CREST_PROFILE[] = {
    {34.0f, 0.0f}, {44.0f, 3.5f}, {84.9f, 5.5f}, {125.0f, 4.5f},
    {150.5f, 2.5f}, {161.2f, 0.0f}
};
#define SPINO_CREST_PT_COUNT 6

static inline float spino_smooth(float t)
{
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

// Bán kính thân thùng siêu elip (TP = 2.7, TAPER = 0.12)
static inline float spino_torso_half(float x)
{
    float t = (x - (-8.0f)) / 151.0f;
    float abs_t = fabsf(t);
    if (abs_t >= 1.0f) return 0.0f;
    float term = 1.0f - powf(abs_t, 2.7f);
    if (term <= 0.0f) return 0.0f;
    float w = 77.0f * powf(term, 1.0f / 2.7f);
    float taper = 1.0f - 0.12f * spino_smooth((t + 0.2f) / 1.2f);
    return w * taper;
}

// Vệt lưỡi liềm
static void spino_draw_crescent(struct rr_renderer *renderer, float x, float y, float w)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -0.50f * w, -0.66f * w);
    rr_renderer_quadratic_curve_to(renderer, 0.42f * w, 0.0f, -0.50f * w, 0.66f * w);
    rr_renderer_quadratic_curve_to(renderer, 0.02f * w, 0.0f, -0.50f * w, -0.66f * w);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, SPINO_PAL_MARK);
    rr_renderer_fill(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

// Taper path nối 2 khớp tròn
static void spino_taper_path(struct rr_renderer *r, float x1, float y1, float r1,
                             float x2, float y2, float r2)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float L = sqrtf(dx * dx + dy * dy);
    if (L <= 0.0001f)
    {
        rr_renderer_ellipse(r, x1, y1, r1, r1);
        return;
    }
    float th = atan2f(dy, dx);
    float ratio = (r1 - r2) / L;
    if (ratio > 1.0f) ratio = 1.0f;
    if (ratio < -1.0f) ratio = -1.0f;
    float al = acosf(ratio);

    rr_renderer_partial_arc(r, x2, y2, r2, th - al, th + al, 0);
    rr_renderer_partial_arc(r, x1, y1, r1, th + al, th + 2.0f * (float)M_PI - al, 0);
    rr_renderer_close_path(r);
}

// Spike path ngón chân / ngón tay
static void spino_spike_path(struct rr_renderer *r, float bx, float by, float r0,
                             float len, float aDeg, float s, float grow)
{
    float a = aDeg * (float)M_PI / 180.0f;
    float apex_x = bx + (len + grow * 0.9f) * cosf(a);
    float apex_y = by + s * (len + grow * 0.9f) * sinf(a);
    spino_taper_path(r, bx, by, r0 + grow, apex_x, apex_y, 0.01f);
}

// -------------------------------------------------------------
// Part 0: Tail (Đuôi tách rời, pivot tại 0,0 hướng về -X)
// -------------------------------------------------------------
void rr_spinosaurus_tail_draw(struct rr_renderer *renderer)
{
    int const N = 45;
    float lx[50], ly[50];
    float rx[50], ry[50];

    for (int i = 0; i <= N; ++i) {
        float d = 336.0f * (float)i / (float)N;
        float w = eval_spino_profile(d, SPINO_TAIL_PROFILE, SPINO_TAIL_PT_COUNT);
        lx[i] = -d; ly[i] = w;
        rx[i] = -d; ry[i] = -w;
    }

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, lx[0], ly[0]);
    for (int i = 1; i <= N; ++i) rr_renderer_line_to(renderer, lx[i], ly[i]);
    for (int i = N; i >= 0; --i) rr_renderer_line_to(renderer, rx[i], ry[i]);
    rr_renderer_close_path(renderer);

    rr_renderer_set_fill(renderer, SPINO_PAL_BODY);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_stroke(renderer);

    // Họa tiết lưỡi liềm dọc đuôi
    for (float d = 51.0f; d <= 300.0f; d += 34.0f) {
        float w = eval_spino_profile(d, SPINO_TAIL_PROFILE, SPINO_TAIL_PT_COUNT);
        if (w < 14.0f) break;
        spino_draw_crescent(renderer, -d, 0.0f, w);
    }
}

// -------------------------------------------------------------
// Part 1: Hind Leg (Chân sau, pivot đùi tại 0,0)
// LK = 0.805f (+15% so với bản trước)
// -------------------------------------------------------------
void rr_spinosaurus_leg_draw(struct rr_renderer *renderer)
{
    float const LK = 0.805f;
    float ankle_x = 42.0f * LK;
    float ankle_y = 28.0f * LK;
    float ball_x = ankle_x + 22.0f * LK;
    float ball_y = ankle_y;
    float const SP = 28.0f;

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Lớp 1: Viền bao ngoài (Border)
    rr_renderer_set_stroke(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_fill(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 13.0f);

    // Đùi
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 43.7f, 40.3f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Cẳng
    rr_renderer_begin_path(renderer);
    spino_taper_path(renderer, 0.0f, 0.0f, 28.8f, ankle_x, ankle_y, 13.8f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Gót
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, ankle_x, ankle_y, 13.8f, 11.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Bàn chân
    rr_renderer_begin_path(renderer);
    spino_taper_path(renderer, ankle_x, ankle_y, 10.4f, ball_x, ball_y, 9.2f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3 ngón nhọn viền (grow = 5.6f)
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, ball_x, ball_y, 7.5f, 38.0f * LK, -SP, 1.0f, 5.6f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, ball_x, ball_y, 7.5f, 46.0f * LK, 0.0f, 1.0f, 5.6f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, ball_x, ball_y, 7.5f, 38.0f * LK, SP, 1.0f, 5.6f);
    rr_renderer_fill(renderer);

    // Lớp 2: Fill ruột màu xanh lá đất (đè lên viền trong)
    rr_renderer_set_fill(renderer, SPINO_PAL_BODY);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 43.7f, 40.3f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    spino_taper_path(renderer, 0.0f, 0.0f, 28.8f, ankle_x, ankle_y, 13.8f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, ankle_x, ankle_y, 13.8f, 11.5f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    spino_taper_path(renderer, ankle_x, ankle_y, 10.4f, ball_x, ball_y, 9.2f);
    rr_renderer_fill(renderer);

    // 3 ngón nhọn ruột (grow = 0.0f)
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, ball_x, ball_y, 7.5f, 38.0f * LK, -SP, 1.0f, 0.0f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, ball_x, ball_y, 7.5f, 46.0f * LK, 0.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, ball_x, ball_y, 7.5f, 38.0f * LK, SP, 1.0f, 0.0f);
    rr_renderer_fill(renderer);

    // Cung cơ đùi
    rr_renderer_set_stroke(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 4.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_partial_arc(renderer, 0.0f, 0.0f, 24.0f, 0.2f * (float)M_PI, 0.8f * (float)M_PI, 0);
    rr_renderer_stroke(renderer);
}

// -------------------------------------------------------------
// Part 2: Arm (Chi trước, pivot vai tại 0,0)
// a1 = 6 deg, a2 = -14 deg
// -------------------------------------------------------------
void rr_spinosaurus_arm_draw(struct rr_renderer *renderer)
{
    float elbow_x = 25.86f;
    float elbow_y = 2.72f;
    float wrist_x = 49.15f;
    float wrist_y = -3.09f;
    float hand_x  = 54.97f;
    float hand_y  = -4.54f;

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Lớp 1: Viền bao ngoài (Border)
    rr_renderer_set_stroke(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_fill(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 12.0f);

    // Cánh tay trên
    rr_renderer_begin_path(renderer);
    spino_taper_path(renderer, 0.0f, 0.0f, 16.0f, elbow_x, elbow_y, 13.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Cẳng tay
    rr_renderer_begin_path(renderer);
    spino_taper_path(renderer, elbow_x, elbow_y, 13.0f, wrist_x, wrist_y, 10.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Bàn tay
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, wrist_x + 3.0f, wrist_y + 1.2f, 11.0f, 9.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3 ngón tay viền (grow = 4.6f)
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, hand_x, hand_y, 6.2f, 28.0f, -40.0f, 1.0f, 4.6f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, hand_x, hand_y, 6.2f, 35.0f, -14.0f, 1.0f, 4.6f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, hand_x, hand_y, 6.2f, 28.0f, 12.0f, 1.0f, 4.6f);
    rr_renderer_fill(renderer);

    // Lớp 2: Fill ruột màu xanh lá đất
    rr_renderer_set_fill(renderer, SPINO_PAL_BODY);

    rr_renderer_begin_path(renderer);
    spino_taper_path(renderer, 0.0f, 0.0f, 16.0f, elbow_x, elbow_y, 13.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    spino_taper_path(renderer, elbow_x, elbow_y, 13.0f, wrist_x, wrist_y, 10.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, wrist_x + 3.0f, wrist_y + 1.2f, 11.0f, 9.0f);
    rr_renderer_fill(renderer);

    // 3 ngón tay ruột (grow = 0.0f)
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, hand_x, hand_y, 6.2f, 28.0f, -40.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, hand_x, hand_y, 6.2f, 35.0f, -14.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    spino_spike_path(renderer, hand_x, hand_y, 6.2f, 28.0f, 12.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);
}

// -------------------------------------------------------------
// Part 3: Body (Thân thùng + Cổ thon + Dải sống lưng + Họa tiết)
// -------------------------------------------------------------
void rr_spinosaurus_body_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Thân thùng (Torso)
    int const N_torso = 96;
    float tlx[100], tly[100];
    float trx[100], try_pt[100];
    for (int i = 0; i <= N_torso; ++i)
    {
        float theta = (float)M_PI * (float)i / (float)N_torso;
        float x = -8.0f - 151.0f * cosf(theta);
        float w = spino_torso_half(x);
        tlx[i] = x; tly[i] = w;
        trx[i] = x; try_pt[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, tlx[0], tly[0]);
    for (int i = 1; i <= N_torso; ++i) rr_renderer_line_to(renderer, tlx[i], tly[i]);
    for (int i = N_torso; i >= 0; --i) rr_renderer_line_to(renderer, trx[i], try_pt[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, SPINO_PAL_BODY);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_stroke(renderer);

    // 2. Cổ thon riêng (Neck, x: 43 -> 225)
    int const N_neck = 60;
    float nlx[65], nly[65];
    float nrx[65], nry[65];
    for (int i = 0; i <= N_neck; ++i)
    {
        float x = 43.0f + (225.0f - 43.0f) * (float)i / (float)N_neck;
        float w = eval_spino_profile(x, SPINO_NECK_PROFILE, SPINO_NECK_PT_COUNT);
        nlx[i] = x; nly[i] = w;
        nrx[i] = x; nry[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, nlx[0], nly[0]);
    for (int i = 1; i <= N_neck; ++i) rr_renderer_line_to(renderer, nlx[i], nly[i]);
    for (int i = N_neck; i >= 0; --i) rr_renderer_line_to(renderer, nrx[i], nry[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, SPINO_PAL_BODY);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_stroke(renderer);

    // 3. Vệt lưỡi liềm trên thân và cổ
    for (float x = 30.0f; x >= -140.0f; x -= 34.0f) {
        float w = spino_torso_half(x);
        spino_draw_crescent(renderer, x, 0.0f, w);
    }
    for (float x = 83.0f; x <= 185.0f; x += 34.0f) {
        float w = eval_spino_profile(x, SPINO_NECK_PROFILE, SPINO_NECK_PT_COUNT);
        spino_draw_crescent(renderer, x, 0.0f, w);
    }

    // 4. Dải sống lưng (Sail)
    int const N_sail = 60;
    float slx[65], sly[65];
    float srx[65], sry[65];
    for (int i = 0; i <= N_sail; ++i)
    {
        float x = -133.6f + (125.6f - (-133.6f)) * (float)i / (float)N_sail;
        float w = eval_spino_profile(x, SPINO_SAIL_PROFILE, SPINO_SAIL_PT_COUNT);
        slx[i] = x; sly[i] = w;
        srx[i] = x; sry[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, slx[0], sly[0]);
    for (int i = 1; i <= N_sail; ++i) rr_renderer_line_to(renderer, slx[i], sly[i]);
    for (int i = N_sail; i >= 0; --i) rr_renderer_line_to(renderer, srx[i], sry[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, SPINO_PAL_SAIL);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, SPINO_PAL_SAIL_B);
    rr_renderer_set_line_width(renderer, 8.0f);
    rr_renderer_stroke(renderer);

    // 5. Gai sườn chữ V trên sống lưng
    rr_renderer_set_stroke(renderer, SPINO_PAL_SAIL_B);
    rr_renderer_set_line_width(renderer, 6.0f);
    for (float x = -110.0f; x <= 84.0f; x += 26.0f)
    {
        float hw = eval_spino_profile(x - 20.0f, SPINO_SAIL_PROFILE, SPINO_SAIL_PT_COUNT);
        if (hw < 10.0f) continue;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, x - 20.0f, -hw - 2.0f);
        rr_renderer_line_to(renderer, x + 11.0f, 0.0f);
        rr_renderer_line_to(renderer, x - 20.0f, hw + 2.0f);
        rr_renderer_stroke(renderer);
    }
}

// -------------------------------------------------------------
// Part 4: Head (Đầu Spinosaurus: mõm hình nêm + mào mũi + mắt)
// -------------------------------------------------------------
void rr_spinosaurus_head_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_scale(renderer, 0.9f);

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Gờ sừng nhỏ nhô ra ở sau sọ
    for (int d = -1; d <= 1; d += 2)
    {
        struct rr_renderer_context_state s;
        rr_renderer_context_state_init(renderer, &s);
        rr_renderer_translate(renderer, -10.0f, (float)d * 38.0f);
        rr_renderer_rotate(renderer, (float)d * 0.45f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 10.0f, 5.5f);
        rr_renderer_set_fill(renderer, SPINO_PAL_HEAD);
        rr_renderer_fill(renderer);
        rr_renderer_set_stroke(renderer, SPINO_PAL_BORDER);
        rr_renderer_set_line_width(renderer, 6.0f);
        rr_renderer_stroke(renderer);
        rr_renderer_context_state_free(renderer, &s);
    }

    // 2. Khối đầu hình nêm (-34 đến 223)
    int const N_head = 70;
    float hlx[75], hly[75];
    float hrx[75], hry[75];
    for (int i = 0; i <= N_head; ++i)
    {
        float x = -34.0f + (223.0f - (-34.0f)) * (float)i / (float)N_head;
        float w = eval_spino_profile(x, SPINO_HEAD_PROFILE, SPINO_HEAD_PT_COUNT);
        hlx[i] = x; hly[i] = w;
        hrx[i] = x; hry[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, hlx[0], hly[0]);
    for (int i = 1; i <= N_head; ++i) rr_renderer_line_to(renderer, hlx[i], hly[i]);
    for (int i = N_head; i >= 0; --i) rr_renderer_line_to(renderer, hrx[i], hry[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, SPINO_PAL_HEAD);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, SPINO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_stroke(renderer);

    // 3. Mào mũi mảnh cam chạy dọc sống mõm (34 đến 161.2)
    int const N_crest = 30;
    float clx[35], cly[35];
    float crx[35], cry[35];
    for (int i = 0; i <= N_crest; ++i)
    {
        float x = 34.0f + (161.2f - 34.0f) * (float)i / (float)N_crest;
        float w = eval_spino_profile(x, SPINO_CREST_PROFILE, SPINO_CREST_PT_COUNT);
        clx[i] = x; cly[i] = w;
        crx[i] = x; cry[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, clx[0], cly[0]);
    for (int i = 1; i <= N_crest; ++i) rr_renderer_line_to(renderer, clx[i], cly[i]);
    for (int i = N_crest; i >= 0; --i) rr_renderer_line_to(renderer, crx[i], cry[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, SPINO_PAL_SAIL);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, SPINO_PAL_SAIL_B);
    rr_renderer_set_line_width(renderer, 5.0f);
    rr_renderer_stroke(renderer);

    // 4. 2 mắt nghiêng vào trong
    for (int d = -1; d <= 1; d += 2)
    {
        struct rr_renderer_context_state s;
        rr_renderer_context_state_init(renderer, &s);
        rr_renderer_translate(renderer, 20.0f, (float)d * 25.0f);
        rr_renderer_rotate(renderer, -(float)d * 0.22f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 12.0f, 5.5f);
        rr_renderer_set_fill(renderer, SPINO_PAL_BORDER);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &s);
    }

    rr_renderer_context_state_free(renderer, &state);
}

// -------------------------------------------------------------
// Composite draw for static preview / tooltip
// -------------------------------------------------------------
void rr_spinosaurus_draw(struct rr_renderer *renderer, float raw_time)
{
    float w = raw_time * 3.4f;

    // Tail (pos 0)
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -123.0f, 0.0f);
    rr_renderer_rotate(renderer, 0.12f * sinf(w * 0.5f));
    rr_spinosaurus_tail_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // Hind Legs (pos 1)
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -87.0f + 15.0f * sinf(w), 76.0f);
    rr_renderer_scale2(renderer, 1.0f, 1.0f);
    rr_renderer_rotate(renderer, 0.07f * sinf(w));
    rr_spinosaurus_leg_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -87.0f - 15.0f * sinf(w), -76.0f);
    rr_renderer_scale2(renderer, 1.0f, -1.0f);
    rr_renderer_rotate(renderer, -0.07f * sinf(w));
    rr_spinosaurus_leg_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // Arms (pos 2)
    float armSwing = sinf(w + 1.2f) * 0.12f;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 100.0f, 55.0f);
    rr_renderer_scale2(renderer, 1.0f, 1.0f);
    rr_renderer_rotate(renderer, armSwing);
    rr_spinosaurus_arm_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 100.0f, -55.0f);
    rr_renderer_scale2(renderer, 1.0f, -1.0f);
    rr_renderer_rotate(renderer, -armSwing);
    rr_spinosaurus_arm_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // Body (pos 3)
    rr_spinosaurus_body_draw(renderer);

    // Head (pos 4)
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 225.0f, 0.0f);
    rr_renderer_rotate(renderer, 0.045f * sinf(w * 0.5f + 0.6f));
    rr_spinosaurus_head_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_spinosaurus_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 0.25f);
    rr_spinosaurus_draw(renderer, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}
