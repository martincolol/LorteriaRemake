#include <Client/Assets/Mob/Velociraptor.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Bảng màu chuẩn Velociraptor Mob (florr.io top-down flat vector)
#define VELO_PAL_BODY    0xff6e857b // Thân xám xanh (#6E857B)
#define VELO_PAL_BORDER  0xff586a62 // Viền tối hơn 20% (#586A62)
#define VELO_PAL_STRIPE  0xff52635c // Sọc tối sống lưng (#52635C)
#define VELO_PAL_MARK    0xff63776e // Họa tiết nhạt (#63776E)

struct velo_pt {
    float x;
    float w;
};

static float eval_velo_profile(float x, const struct velo_pt *pts, int n)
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

static const struct velo_pt VELO_TAIL_PROFILE[] = {
    {0.0f, 26.0f}, {50.0f, 23.0f}, {110.0f, 18.0f}, {170.0f, 12.0f},
    {220.0f, 6.0f}, {242.0f, 3.0f}, {250.0f, 0.0f}
};
#define VELO_TAIL_PT_COUNT 7

static const struct velo_pt VELO_NECK_PROFILE[] = {
    {40.0f, 0.0f}, {43.0f, 10.0f}, {52.0f, 18.0f}, {70.0f, 18.0f},
    {100.0f, 14.0f}, {120.0f, 12.0f}
};
#define VELO_NECK_PT_COUNT 6

static const struct velo_pt VELO_STRIPE_PROFILE[] = {
    {-88.0f, 0.0f}, {-78.0f, 4.5f}, {-40.0f, 9.0f}, {20.0f, 10.0f},
    {60.0f, 8.0f}, {100.0f, 5.0f}, {130.0f, 3.5f}, {138.0f, 0.0f}
};
#define VELO_STRIPE_PT_COUNT 8

static const struct velo_pt VELO_HEAD_PROFILE[] = {
    {-20.0f, 0.0f}, {-17.0f, 11.0f}, {-9.0f, 19.0f}, {2.0f, 24.0f},
    {16.0f, 24.0f}, {32.0f, 20.0f}, {50.0f, 15.0f}, {70.0f, 12.0f},
    {88.0f, 10.0f}, {100.0f, 8.0f}, {110.0f, 4.0f}, {116.0f, 0.0f}
};
#define VELO_HEAD_PT_COUNT 12

// -------------------------------------------------------------
// Part 0: Tail (Đuôi dài mảnh, pivot tại 0,0 hướng về -X)
// -------------------------------------------------------------
void rr_velociraptor_tail_draw(struct rr_renderer *renderer)
{
    int const N = 35;
    float lx[40], ly[40];
    float rx[40], ry[40];

    for (int i = 0; i <= N; ++i) {
        float d = 250.0f * (float)i / (float)N;
        float w = eval_velo_profile(d, VELO_TAIL_PROFILE, VELO_TAIL_PT_COUNT);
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

    rr_renderer_set_fill(renderer, VELO_PAL_BODY);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, VELO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_stroke(renderer);

    // Sọc tối dọc sống đuôi
    float slx[40], sly[40];
    float srx[40], sry[40];
    for (int i = 0; i <= N; ++i) {
        float d = 4.0f + (225.0f - 4.0f) * (float)i / (float)N;
        float w = eval_velo_profile(d, VELO_TAIL_PROFILE, VELO_TAIL_PT_COUNT) * 0.34f;
        slx[i] = -d; sly[i] = w;
        srx[i] = -d; sry[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, slx[0], sly[0]);
    for (int i = 1; i <= N; ++i) rr_renderer_line_to(renderer, slx[i], sly[i]);
    for (int i = N; i >= 0; --i) rr_renderer_line_to(renderer, srx[i], sry[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, VELO_PAL_STRIPE);
    rr_renderer_fill(renderer);
}

// Taper path nối 2 khớp tròn
static void velo_taper_path(struct rr_renderer *r, float x1, float y1, float r1,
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

// Spike path móng vuốt
static void velo_spike_path(struct rr_renderer *r, float bx, float by, float r0,
                             float len, float aDeg, float s, float grow)
{
    float a = aDeg * (float)M_PI / 180.0f;
    float apex_x = bx + (len + grow * 0.9f) * cosf(a);
    float apex_y = by + s * (len + grow * 0.9f) * sinf(a);
    velo_taper_path(r, bx, by, r0 + grow, apex_x, apex_y, 0.01f);
}

// -------------------------------------------------------------
// Part 1: Hind Leg (Chân sau thon dài, móng vuốt liềm sickle claw)
// -------------------------------------------------------------
void rr_velociraptor_leg_draw(struct rr_renderer *renderer)
{
    float const ankle_x = 26.0f;
    float const ankle_y = 16.0f;
    float const ball_x  = 40.0f;
    float const ball_y  = 13.0f;

    // Lớp 1: Viền bao ngoài (Border)
    rr_renderer_set_fill(renderer, VELO_PAL_BORDER);

    // Đùi
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 24.2f, 20.2f);
    rr_renderer_fill(renderer);

    // Cẳng chân
    rr_renderer_begin_path(renderer);
    velo_taper_path(renderer, 0.0f, 0.0f, 18.2f, ankle_x, ankle_y, 11.2f);
    rr_renderer_fill(renderer);

    // Khớp gót / cổ chân
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, ankle_x, ankle_y, 11.2f, 10.2f);
    rr_renderer_fill(renderer);

    // Bàn chân
    rr_renderer_begin_path(renderer);
    velo_taper_path(renderer, ankle_x, ankle_y, 10.2f, ball_x, ball_y, 8.2f);
    rr_renderer_fill(renderer);

    // Móng ngoài (ngón 3)
    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, ball_x, ball_y, 4.5f, 19.0f, -16.0f, 1.0f, 4.0f);
    rr_renderer_fill(renderer);

    // Móng giữa (ngón 2)
    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, ball_x, ball_y, 4.8f, 24.0f, 3.0f, 1.0f, 4.0f);
    rr_renderer_fill(renderer);

    // Móng vuốt liềm sickle claw nổi tiếng của raptor (ngón 1)
    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, ball_x, ball_y, 5.2f, 27.0f, 27.0f, 1.0f, 4.4f);
    rr_renderer_fill(renderer);

    // Lớp 2: Fill ruột màu xám xanh
    rr_renderer_set_fill(renderer, VELO_PAL_BODY);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, 20.0f, 16.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_taper_path(renderer, 0.0f, 0.0f, 14.0f, ankle_x, ankle_y, 7.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, ankle_x, ankle_y, 7.0f, 6.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_taper_path(renderer, ankle_x, ankle_y, 6.0f, ball_x, ball_y, 4.2f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, ball_x, ball_y, 4.5f, 19.0f, -16.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, ball_x, ball_y, 4.8f, 24.0f, 3.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, ball_x, ball_y, 5.2f, 27.0f, 27.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);

    // Cung cơ đùi (partial arc tự nhiên, không phải vòng tròn khép kín)
    rr_renderer_set_stroke(renderer, VELO_PAL_BORDER);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_partial_arc(renderer, 0.0f, 0.0f, 12.0f, 0.25f * (float)M_PI, 0.85f * (float)M_PI, 0);
    rr_renderer_stroke(renderer);
}

// -------------------------------------------------------------
// Part 2: Arm (Chi trước linh hoạt, 3 móng vuốt săn mồi)
// -------------------------------------------------------------
void rr_velociraptor_arm_draw(struct rr_renderer *renderer)
{
    float const elbow_x = 16.0f;
    float const elbow_y = 10.0f;
    float const wrist_x = 29.0f;
    float const wrist_y = 4.0f;
    float const hand_x  = 33.0f;
    float const hand_y  = 2.8f;

    // Lớp 1: Viền bao ngoài (Border)
    rr_renderer_set_fill(renderer, VELO_PAL_BORDER);

    // Cánh tay trên
    rr_renderer_begin_path(renderer);
    velo_taper_path(renderer, 0.0f, 0.0f, 10.5f, elbow_x, elbow_y, 8.5f);
    rr_renderer_fill(renderer);

    // Cẳng tay
    rr_renderer_begin_path(renderer);
    velo_taper_path(renderer, elbow_x, elbow_y, 8.5f, wrist_x, wrist_y, 7.0f);
    rr_renderer_fill(renderer);

    // Bàn tay
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, hand_x, hand_y, 7.5f, 6.5f);
    rr_renderer_fill(renderer);

    // 3 móng vuốt viền
    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, hand_x, hand_y, 3.8f, 14.0f, -22.0f, 1.0f, 3.4f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, hand_x, hand_y, 4.0f, 18.0f, -4.0f, 1.0f, 3.4f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, hand_x, hand_y, 3.8f, 15.0f, 16.0f, 1.0f, 3.4f);
    rr_renderer_fill(renderer);

    // Lớp 2: Fill ruột màu xám xanh
    rr_renderer_set_fill(renderer, VELO_PAL_BODY);

    rr_renderer_begin_path(renderer);
    velo_taper_path(renderer, 0.0f, 0.0f, 7.0f, elbow_x, elbow_y, 5.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_taper_path(renderer, elbow_x, elbow_y, 5.0f, wrist_x, wrist_y, 3.8f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, hand_x, hand_y, 4.2f, 3.4f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, hand_x, hand_y, 3.8f, 14.0f, -22.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, hand_x, hand_y, 4.0f, 18.0f, -4.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    velo_spike_path(renderer, hand_x, hand_y, 3.8f, 15.0f, 16.0f, 1.0f, 0.0f);
    rr_renderer_fill(renderer);
}

// -------------------------------------------------------------
// Part 3: Body (Thân thon gọn, cổ & sọc sống lưng)
// -------------------------------------------------------------
void rr_velociraptor_body_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Thân bầu dục thon gọn (TORSO: cx = -8, rx = 84, ry = 46)
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, -8.0f, 0.0f, 84.0f, 46.0f);
    rr_renderer_set_fill(renderer, VELO_PAL_BODY);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, VELO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_stroke(renderer);

    // 2. Cổ (ribbon từ x = 40 tới 120)
    int const neck_n = 25;
    float nlx[30], nly[30];
    float nrx[30], nry[30];
    for (int i = 0; i <= neck_n; ++i) {
        float x = 40.0f + (120.0f - 40.0f) * (float)i / (float)neck_n;
        float w = eval_velo_profile(x, VELO_NECK_PROFILE, VELO_NECK_PT_COUNT);
        nlx[i] = x; nly[i] = w;
        nrx[i] = x; nry[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, nlx[0], nly[0]);
    for (int i = 1; i <= neck_n; ++i) rr_renderer_line_to(renderer, nlx[i], nly[i]);
    for (int i = neck_n; i >= 0; --i) rr_renderer_line_to(renderer, nrx[i], nry[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, VELO_PAL_BODY);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, VELO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_stroke(renderer);

    // 3. Sọc tối dọc sống lưng từ -88 tới 138
    int const stripe_n = 30;
    float slx[35], sly[35];
    float srx[35], sry[35];
    for (int i = 0; i <= stripe_n; ++i) {
        float x = -88.0f + (138.0f - (-88.0f)) * (float)i / (float)stripe_n;
        float w = eval_velo_profile(x, VELO_STRIPE_PROFILE, VELO_STRIPE_PT_COUNT);
        slx[i] = x; sly[i] = w;
        srx[i] = x; sry[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, slx[0], sly[0]);
    for (int i = 1; i <= stripe_n; ++i) rr_renderer_line_to(renderer, slx[i], sly[i]);
    for (int i = stripe_n; i >= 0; --i) rr_renderer_line_to(renderer, srx[i], sry[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, VELO_PAL_STRIPE);
    rr_renderer_fill(renderer);
}

// -------------------------------------------------------------
// Part 4: Head (Đầu thon dài, sọ gọn, mõm nhọn)
// -------------------------------------------------------------
void rr_velociraptor_head_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Gờ sừng nhỏ sau sọ
    for (int d = -1; d <= 1; d += 2) {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, -6.0f, dir * 21.0f, 8.0f, 4.5f);
        rr_renderer_set_fill(renderer, VELO_PAL_BODY);
        rr_renderer_fill(renderer);
        rr_renderer_set_stroke(renderer, VELO_PAL_BORDER);
        rr_renderer_set_line_width(renderer, 5.0f);
        rr_renderer_stroke(renderer);
    }

    // 2. Hộp sọ & mõm dài (headW từ -20 tới 116)
    int const head_n = 30;
    float hlx[35], hly[35];
    float hrx[35], hry[35];
    for (int i = 0; i <= head_n; ++i) {
        float x = -20.0f + (116.0f - (-20.0f)) * (float)i / (float)head_n;
        float w = eval_velo_profile(x, VELO_HEAD_PROFILE, VELO_HEAD_PT_COUNT);
        hlx[i] = x; hly[i] = w;
        hrx[i] = x; hry[i] = -w;
    }
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, hlx[0], hly[0]);
    for (int i = 1; i <= head_n; ++i) rr_renderer_line_to(renderer, hlx[i], hly[i]);
    for (int i = head_n; i >= 0; --i) rr_renderer_line_to(renderer, hrx[i], hry[i]);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, VELO_PAL_BODY);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, VELO_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_stroke(renderer);

    // 3. Vảy sừng sọc sống mõm
    float plates[3][3] = { {38.0f, 8.0f, 3.2f}, {60.0f, 7.0f, 2.7f}, {80.0f, 6.0f, 2.2f} };
    for (int i = 0; i < 3; ++i) {
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, plates[i][0], 0.0f, plates[i][1], plates[i][2]);
        rr_renderer_set_fill(renderer, VELO_PAL_BORDER);
        rr_renderer_fill(renderer);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, plates[i][0], 0.0f, plates[i][1] - 1.6f, plates[i][2] - 1.0f);
        rr_renderer_set_fill(renderer, VELO_PAL_MARK);
        rr_renderer_fill(renderer);
    }

    // Gờ trước mắt
    for (int d = -1; d <= 1; d += 2) {
        float dir = (float)d;
        struct rr_renderer_context_state pstate;
        rr_renderer_context_state_init(renderer, &pstate);
        rr_renderer_translate(renderer, 24.0f, dir * 17.0f);
        rr_renderer_rotate(renderer, -dir * 0.25f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 8.0f, 3.6f);
        rr_renderer_set_fill(renderer, VELO_PAL_BORDER);
        rr_renderer_fill(renderer);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 6.4f, 2.6f);
        rr_renderer_set_fill(renderer, VELO_PAL_MARK);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &pstate);
    }

    // Họa tiết đỉnh sọ
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, -10.0f, 0.0f, 3.5f, 10.0f);
    rr_renderer_set_fill(renderer, VELO_PAL_MARK);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, -1.0f, 0.0f, 3.0f, 6.0f);
    rr_renderer_fill(renderer);

    // 4. Hai vết mắt florr đặc
    for (int d = -1; d <= 1; d += 2) {
        float dir = (float)d;
        struct rr_renderer_context_state estate;
        rr_renderer_context_state_init(renderer, &estate);
        rr_renderer_translate(renderer, 9.0f, dir * 13.0f);
        rr_renderer_rotate(renderer, -dir * 0.22f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 8.0f, 3.6f);
        rr_renderer_set_fill(renderer, VELO_PAL_BORDER);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &estate);
    }
}

// -------------------------------------------------------------
// Composite draw for static preview / tooltip
// -------------------------------------------------------------
void rr_velociraptor_draw(struct rr_renderer *renderer, float raw_time)
{
    float w = raw_time * 3.4f;

    // Tail (pos 0)
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -80.0f, 0.0f);
    rr_renderer_rotate(renderer, 0.10f * sinf(w * 0.5f));
    rr_velociraptor_tail_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // Legs (pos 1)
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -46.0f + 14.0f * sinf(w), 34.0f);
    rr_renderer_rotate(renderer, 0.08f * sinf(w));
    rr_velociraptor_leg_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -46.0f - 14.0f * sinf(w), -34.0f);
    rr_renderer_scale2(renderer, 1.0f, -1.0f);
    rr_renderer_rotate(renderer, -0.08f * sinf(w));
    rr_velociraptor_leg_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // Arms (pos 2)
    float armSwing = sinf(w + 1.2f) * 0.15f;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 56.0f, 26.0f);
    rr_renderer_rotate(renderer, 0.25f + armSwing);
    rr_velociraptor_arm_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 56.0f, -26.0f);
    rr_renderer_scale2(renderer, 1.0f, -1.0f);
    rr_renderer_rotate(renderer, 0.25f - armSwing);
    rr_velociraptor_arm_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // Body (pos 3)
    rr_velociraptor_body_draw(renderer);

    // Head (pos 4)
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 120.0f, 0.0f);
    rr_renderer_rotate(renderer, 0.06f * sinf(w * 0.5f + 0.6f));
    rr_velociraptor_head_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_velociraptor_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 0.35f);
    rr_velociraptor_draw(renderer, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}
