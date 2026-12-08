#include <Client/Assets/Mob/Diplodocus.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define PAL_BODY_FILL    0xffd89735
#define PAL_BAND_STROKE  0xffbb822c
#define PAL_BEVEL_LIGHT  0xffe3a542
#define PAL_PLATE_MID    0xffc88a2d
#define PAL_FOOT_FILL    0xffc98b2e
#define PAL_CLAW_FILL    0xffe8b85d
#define PAL_EYE_FILL     0xff34200e
#define PAL_SPINE_ORANGE 0xffdf9e3b

#define NECK_START_X  212.0f
#define NECK_END_X    289.2f
#define HEAD_ANCHOR_X 286.2f
#define REF_CX        164.0f
#define CENTER_Y        0.0f

struct knot {
    float x;
    float v;
};

static const struct knot HW_CORE_KNOTS[20] = {
    {  15.0f,  0.45f },
    {  26.0f,  1.45f },
    {  44.0f,  2.85f },
    {  64.0f,  4.35f },
    {  84.0f,  5.95f },
    { 104.0f,  7.55f },
    { 118.0f,  8.65f },
    { 129.0f, 12.80f },
    { 136.0f, 22.80f },
    { 146.0f, 29.00f },
    { 156.0f, 31.40f },
    { 165.0f, 31.80f },
    { 176.0f, 30.30f },
    { 188.0f, 26.30f },
    { 200.0f, 19.60f },
    { 209.0f, 12.10f },
    { 215.0f,  8.35f },
    { 239.5f,  7.40f },
    { 264.0f,  6.45f },
    { 289.2f,  5.65f }
};
#define HW_KNOT_COUNT 20

static float evalSmoothCurve(float x, const struct knot *knots, int n)
{
    if (x <= knots[0].x) return knots[0].v;
    if (x >= knots[n - 1].x) return knots[n - 1].v;

    int i = 0;
    for (; i < n - 1; i++) {
        if (x >= knots[i].x && x <= knots[i + 1].x) break;
    }

    int i0 = (i - 1 > 0) ? (i - 1) : 0;
    int i1 = i;
    int i2 = i + 1;
    int i3 = (i + 2 < n - 1) ? (i + 2) : (n - 1);

    struct knot const p0 = knots[i0];
    struct knot const p1 = knots[i1];
    struct knot const p2 = knots[i2];
    struct knot const p3 = knots[i3];

    float h = p2.x - p1.x;
    if (h == 0.0f) return p1.v;
    float t = (x - p1.x) / h;

    float s0 = (p1.x > p0.x) ? (p1.v - p0.v) / (p1.x - p0.x) : 0.0f;
    float s1 = (p2.v - p1.v) / h;
    float s2 = (p3.x > p2.x) ? (p3.v - p2.v) / (p3.x - p2.x) : 0.0f;

    float m1 = (i == 0) ? s1 : 0.5f * (s0 + s1);
    float m2 = (i == n - 2) ? s1 : 0.5f * (s1 + s2);

    float t2 = t * t;
    float t3 = t2 * t;
    return (2.0f * t3 - 3.0f * t2 + 1.0f) * p1.v
         + (t3 - 2.0f * t2 + t) * h * m1
         + (-2.0f * t3 + 3.0f * t2) * p2.v
         + (t3 - t2) * h * m2;
}

static float getSpineOffsetY(float rx, float t)
{
    if (rx < 115.0f) {
        float u = (115.0f - rx) / (115.0f - 15.0f);
        float env = u * u * (1.35f - 0.35f * u);
        return env * 13.5f * sinf(t * 3.6f - u * 3.5f);
    }
    if (rx > NECK_START_X) {
        float u = (rx - NECK_START_X) / (NECK_END_X - NECK_START_X);
        float env = u * u;
        return env * 2.0f * sinf(t * 3.0f - u * 0.5f);
    }
    return 0.0f;
}

struct body_profile {
    float x;
    float cy;
    float hwCore;
    float hwOuter;
    float angle;
    float nx;
    float ny;
};

static struct body_profile sampleBodyProfile(float rx, float t)
{
    float cy = getSpineOffsetY(rx, t);
    float slope = 0.0f;
    if (rx < 115.0f || rx > NECK_START_X) {
        float eps = 0.5f;
        float r0 = (rx - eps > 15.0f) ? (rx - eps) : 15.0f;
        float r1 = (rx + eps < NECK_END_X) ? (rx + eps) : NECK_END_X;
        float cy1 = getSpineOffsetY(r1, t);
        float cy0 = getSpineOffsetY(r0, t);
        slope = (cy1 - cy0) / (r1 - r0);
    }
    float angle = atan2f(slope, 1.0f);

    float hwCore = evalSmoothCurve(rx, HW_CORE_KNOTS, HW_KNOT_COUNT);
    float hwOuter = hwCore;
    if (rx >= 113.5f && rx <= 139.0f) {
        float u = (rx - 113.5f) / (139.0f - 113.5f);
        float s = sinf(u * (float)M_PI);
        float hipEnvelope = hwCore + powf(s, 0.85f) * (1.0f - 0.35f * u) * 8.6f;
        if (hipEnvelope > hwOuter) hwOuter = hipEnvelope;
    }

    struct body_profile prof;
    prof.x = rx;
    prof.cy = cy;
    prof.hwCore = hwCore;
    prof.hwOuter = hwOuter;
    prof.angle = angle;
    prof.nx = -sinf(angle);
    prof.ny = cosf(angle);
    return prof;
}

static void traceBodyAndNeckPath(struct rr_renderer *renderer, float t)
{
    float const minRx = 15.5f;
    float const maxRx = NECK_END_X;
    float const step = 1.5f;

    int count = (int)((maxRx - minRx) / step) + 2;
    if (count > 256) count = 256;

    float upper_x[256];
    float upper_y[256];
    float lower_x[256];
    float lower_y[256];

    int n = 0;
    for (float rx = minRx; rx <= maxRx && n < 255; rx += step) {
        struct body_profile p = sampleBodyProfile(rx, t);
        upper_x[n] = p.x - p.nx * p.hwOuter;
        upper_y[n] = p.cy - p.ny * p.hwOuter;
        lower_x[n] = p.x + p.nx * p.hwOuter;
        lower_y[n] = p.cy + p.ny * p.hwOuter;
        n++;
    }
    struct body_profile pMax = sampleBodyProfile(maxRx, t);
    upper_x[n] = pMax.x - pMax.nx * pMax.hwOuter;
    upper_y[n] = pMax.cy - pMax.ny * pMax.hwOuter;
    lower_x[n] = pMax.x + pMax.nx * pMax.hwOuter;
    lower_y[n] = pMax.cy + pMax.ny * pMax.hwOuter;
    n++;

    rr_renderer_begin_path(renderer);
    struct body_profile tip = sampleBodyProfile(minRx, t);
    rr_renderer_move_to(renderer, tip.x - cosf(tip.angle) * 0.6f, tip.cy - sinf(tip.angle) * 0.6f);

    for (int i = 0; i < n; i++) {
        rr_renderer_line_to(renderer, upper_x[i], upper_y[i]);
    }

    struct body_profile front = sampleBodyProfile(maxRx, t);
    float tx = cosf(front.angle);
    float ty = sinf(front.angle);
    rr_renderer_bezier_curve_to(renderer,
        front.x + tx * 2.0f - front.nx * front.hwOuter * 0.55f,
        front.cy + ty * 2.0f - front.ny * front.hwOuter * 0.55f,
        front.x + tx * 2.0f + front.nx * front.hwOuter * 0.55f,
        front.cy + ty * 2.0f + front.ny * front.hwOuter * 0.55f,
        lower_x[n - 1], lower_y[n - 1]
    );

    for (int i = n - 2; i >= 0; i--) {
        rr_renderer_line_to(renderer, lower_x[i], lower_y[i]);
    }

    rr_renderer_close_path(renderer);
}

static void drawSauropodFeet(struct rr_renderer *renderer, float t)
{
    float const FS = 1.30f;
    float const wFreq = 3.6f;
    float phaseA = t * wFreq;
    float phaseB = phaseA + (float)M_PI;
    float strideA = 4.2f * sinf(phaseA);
    float strideB = 4.2f * sinf(phaseB);
    float liftA = 1.0f + 0.06f * fmaxf(0.0f, cosf(phaseA));
    float liftB = 1.0f + 0.06f * fmaxf(0.0f, cosf(phaseB));

    struct foot_spec {
        float cx;
        float cy;
        float rx;
        float ry;
        float angle;
        float side;
    } feetSpecs[4] = {
        { 141.0f + strideB, -28.0f, 7.4f * FS * liftB, 4.8f * FS * liftB, -0.32f + strideB * 0.025f, -1.0f },
        { 141.0f + strideA,  28.0f, 7.4f * FS * liftA, 4.8f * FS * liftA,  0.32f - strideA * 0.025f,  1.0f },
        { 195.0f + strideA, -23.0f, 6.8f * FS * liftA, 4.5f * FS * liftA,  0.38f + strideA * 0.025f, -1.0f },
        { 195.0f + strideB,  23.0f, 6.8f * FS * liftB, 4.5f * FS * liftB, -0.38f - strideB * 0.025f,  1.0f }
    };

    for (int i = 0; i < 4; i++) {
        struct foot_spec const *f = &feetSpecs[i];
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, f->cx, f->cy);
        rr_renderer_rotate(renderer, f->angle);

        float clawOffsets[3] = { -0.48f, 0.0f, 0.48f };
        for (int c = 0; c < 3; c++) {
            float co = clawOffsets[c];
            float clawX = co * f->rx * 0.78f + 1.1f;
            float clawY = f->side * (f->ry * 0.78f);

            struct rr_renderer_context_state cstate;
            rr_renderer_context_state_init(renderer, &cstate);
            rr_renderer_translate(renderer, clawX, clawY);
            rr_renderer_rotate(renderer, co * 0.25f * f->side);

            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 0.0f, 0.0f, 1.9f * FS, 1.45f * FS);
            rr_renderer_set_fill(renderer, PAL_CLAW_FILL);
            rr_renderer_fill(renderer);
            rr_renderer_set_line_width(renderer, 1.65f);
            rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
            rr_renderer_stroke(renderer);
            rr_renderer_context_state_free(renderer, &cstate);
        }

        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, f->rx, f->ry);
        rr_renderer_set_fill(renderer, PAL_FOOT_FILL);
        rr_renderer_fill(renderer);
        rr_renderer_set_line_width(renderer, 2.5f);
        rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
        rr_renderer_stroke(renderer);

        rr_renderer_context_state_free(renderer, &state);
    }
}

static void drawHipAndDorsalStructure(struct rr_renderer *renderer, float t)
{
    // Orange spine line
    rr_renderer_begin_path(renderer);
    for (float rx = 28.0f; rx <= NECK_END_X - 2.0f; rx += 2.0f) {
        struct body_profile p = sampleBodyProfile(rx, t);
        if (rx == 28.0f) rr_renderer_move_to(renderer, p.x, p.cy);
        else rr_renderer_line_to(renderer, p.x, p.cy);
    }
    rr_renderer_set_stroke(renderer, PAL_SPINE_ORANGE);
    rr_renderer_set_line_width(renderer, 8.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_stroke(renderer);

    struct band_spec {
        float x;
        float bow;
        int zone; // 0: tail, 1: tail_root, 2: torso_hip, 3: torso, 4: neck
    } bands[14] = {
        {  42.0f, -0.5f, 0 },
        {  61.0f, -0.9f, 0 },
        {  81.0f, -1.4f, 0 },
        { 100.0f, -1.8f, 0 },
        { 119.5f, -2.0f, 1 },
        { 133.5f, -4.8f, 2 },
        { 149.5f, -6.2f, 3 },
        { 166.0f, -6.6f, 3 },
        { 182.5f, -6.2f, 3 },
        { 199.0f, -4.8f, 3 },
        { 215.0f, -1.8f, 4 },
        { 233.0f, -1.5f, 4 },
        { 251.0f, -1.3f, 4 },
        { 269.0f, -1.1f, 4 }
    };

    // First pass: light bevels
    for (int i = 0; i < 14; i++) {
        struct band_spec const *b = &bands[i];
        struct body_profile p = sampleBodyProfile(b->x, t);
        float span = p.hwOuter * 0.90f;
        if (b->zone == 1) span = 7.5f;
        else if (b->zone == 2) span = 14.5f;

        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, p.x, p.cy);
        rr_renderer_rotate(renderer, p.angle);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 2.0f, -span);
        rr_renderer_quadratic_curve_to(renderer, b->bow + 2.1f, 0.0f, 2.0f, span);
        rr_renderer_set_stroke(renderer, PAL_BEVEL_LIGHT);
        rr_renderer_set_line_width(renderer, (b->zone == 3 || b->zone == 2) ? 2.2f : 1.5f);
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_stroke(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }

    // Flank clusters
    struct flank_cluster {
        float rx;
        float offY;
        float r1;
        float r2;
    } flankClusters[4] = {
        { 141.5f, 18.0f, 2.5f, 1.4f },
        { 157.8f, 22.2f, 3.0f, 1.7f },
        { 174.2f, 21.6f, 2.9f, 1.6f },
        { 190.8f, 17.2f, 2.4f, 1.4f }
    };
    for (int i = 0; i < 4; i++) {
        struct flank_cluster const *c = &flankClusters[i];
        for (int d = -1; d <= 1; d += 2) {
            float dir = (float)d;
            struct rr_renderer_context_state state;
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, c->rx - 0.5f, dir * c->offY);
            rr_renderer_rotate(renderer, dir * 0.22f);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 0.0f, 0.0f, c->r1 * 1.25f, c->r1 * 0.85f);
            rr_renderer_set_fill(renderer, PAL_PLATE_MID);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, c->rx + 3.2f, dir * (c->offY - 3.6f));
            rr_renderer_rotate(renderer, -dir * 0.15f);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 0.0f, 0.0f, c->r2 * 1.15f, c->r2 * 0.85f);
            rr_renderer_set_fill(renderer, PAL_BEVEL_LIGHT);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state);
        }
    }

    // Hip bevels
    for (int d = -1; d <= 1; d += 2) {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 116.5f, dir * 9.5f);
        rr_renderer_quadratic_curve_to(renderer, 126.0f, dir * 13.5f, 132.5f, dir * 20.0f);
        rr_renderer_set_stroke(renderer, PAL_BEVEL_LIGHT);
        rr_renderer_set_line_width(renderer, 2.0f);
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_stroke(renderer);

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 114.5f, dir * 8.4f);
        rr_renderer_bezier_curve_to(renderer, 122.0f, dir * 8.6f, 128.5f, dir * 11.2f, 135.0f, dir * 22.8f);
        rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
        rr_renderer_set_line_width(renderer, 2.55f);
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_stroke(renderer);
    }

    // Second pass: dark band strokes
    for (int i = 0; i < 14; i++) {
        struct band_spec const *b = &bands[i];
        struct body_profile p = sampleBodyProfile(b->x, t);
        float span = p.hwOuter * 1.02f;
        if (b->zone == 1) span = 8.6f;
        else if (b->zone == 2) span = 16.8f;

        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, p.x, p.cy);
        rr_renderer_rotate(renderer, p.angle);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 0.0f, -span);
        rr_renderer_quadratic_curve_to(renderer, b->bow, 0.0f, 0.0f, span);
        rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
        rr_renderer_set_line_width(renderer, (b->zone == 3 || b->zone == 2) ? 2.65f : 2.40f);
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_stroke(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }

    // Dorsal Spines
    static const float spineXs[15] = {
        32.0f, 51.5f, 71.0f, 90.5f, 110.0f, 126.5f,
        141.5f, 157.8f, 174.2f, 190.8f, 207.0f,
        224.0f, 242.0f, 260.0f, 277.8f
    };
    for (int i = 0; i < 15; i++) {
        float rx = spineXs[i];
        struct body_profile p = sampleBodyProfile(rx, t);

        float len = 3.2f;
        float wid = 1.45f;
        if (rx >= 135.0f && rx <= 200.0f) {
            float tNorm = 1.0f - fabsf(rx - 166.0f) / 45.0f;
            len = 3.9f + tNorm * 1.2f;
            wid = 1.7f + tNorm * 0.55f;
        } else if (rx < 120.0f) {
            float u = (rx - 25.0f) / 95.0f;
            len = 1.9f + u * 1.3f;
            wid = 0.90f + u * 0.5f;
        }

        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, p.x, p.cy);
        rr_renderer_rotate(renderer, p.angle);

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -len * 0.6f, 0.0f);
        rr_renderer_quadratic_curve_to(renderer, len * 0.08f, -wid, len * 0.55f, 0.0f);
        rr_renderer_quadratic_curve_to(renderer, len * 0.08f, wid, -len * 0.6f, 0.0f);
        rr_renderer_close_path(renderer);

        rr_renderer_set_fill(renderer, PAL_BEVEL_LIGHT);
        rr_renderer_fill(renderer);
        rr_renderer_set_line_width(renderer, 1.15f);
        rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
        rr_renderer_stroke(renderer);

        rr_renderer_context_state_free(renderer, &state);
    }
}

static void traceSauropodSkull(struct rr_renderer *renderer, float HS)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -1.2f * HS, 0.0f);
    rr_renderer_bezier_curve_to(renderer, -1.5f * HS, -5.8f * HS,  1.5f * HS, -9.8f * HS,  6.2f * HS, -9.6f * HS);
    rr_renderer_bezier_curve_to(renderer, 10.5f * HS, -9.4f * HS, 13.0f * HS, -7.2f * HS, 16.5f * HS, -6.8f * HS);
    rr_renderer_bezier_curve_to(renderer, 21.2f * HS, -6.4f * HS, 23.4f * HS, -4.2f * HS, 23.4f * HS, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 23.4f * HS,  4.2f * HS, 21.2f * HS,  6.4f * HS, 16.5f * HS,  6.8f * HS);
    rr_renderer_bezier_curve_to(renderer, 13.0f * HS,  7.2f * HS, 10.5f * HS,  9.4f * HS,  6.2f * HS,  9.6f * HS);
    rr_renderer_bezier_curve_to(renderer,  1.5f * HS,  9.8f * HS, -1.5f * HS,  5.8f * HS, -1.2f * HS, 0.0f);
    rr_renderer_close_path(renderer);
}

void rr_diplodocus_foot_draw(struct rr_renderer *renderer)
{
    float rx = 9.8f, ry = 12.8f;
    float FS = 1.0f;
    for (int c = 0; c < 3; c++) {
        float co = (float)c - 1.0f;
        float clawX = rx * 0.75f * cosf(co * 0.45f);
        float clawY = ry * 0.85f + sinf(co * 0.45f) * 3.5f;

        struct rr_renderer_context_state cstate;
        rr_renderer_context_state_init(renderer, &cstate);
        rr_renderer_translate(renderer, clawX, clawY);
        rr_renderer_rotate(renderer, co * 0.25f);

        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 1.9f * FS, 1.45f * FS);
        rr_renderer_set_fill(renderer, PAL_CLAW_FILL);
        rr_renderer_fill(renderer);
        rr_renderer_set_line_width(renderer, 1.65f);
        rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
        rr_renderer_stroke(renderer);
        rr_renderer_context_state_free(renderer, &cstate);
    }

    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0.0f, 0.0f, rx, ry);
    rr_renderer_set_fill(renderer, PAL_FOOT_FILL);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 2.5f);
    rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
    rr_renderer_stroke(renderer);
}

void rr_diplodocus_head_draw(struct rr_renderer *renderer)
{
    float const HS = 1.20f;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // 1. Hai vảy sừng góc thái dương sau gáy
    for (int d = -1; d <= 1; d += 2) {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 1.2f * HS, dir * 6.8f);
        rr_renderer_quadratic_curve_to(renderer, -2.6f * HS, dir * 9.8f, -3.4f * HS, dir * 7.8f);
        rr_renderer_quadratic_curve_to(renderer, -1.8f * HS, dir * 5.0f,  1.5f * HS, dir * 4.6f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, PAL_BEVEL_LIGHT);
        rr_renderer_fill(renderer);
        rr_renderer_set_line_width(renderer, 2.0f);
        rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
        rr_renderer_stroke(renderer);
    }

    // 2. Nền hộp sọ chính
    traceSauropodSkull(renderer, HS);
    rr_renderer_set_fill(renderer, PAL_BODY_FILL);
    rr_renderer_fill(renderer);

    // 3. Clipped details
    rr_renderer_save(renderer);
    traceSauropodSkull(renderer, HS);
    rr_renderer_clip(renderer);

    // Tấm giáp đỉnh sọ
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 1.5f * HS, 0.0f);
    rr_renderer_bezier_curve_to(renderer,  1.5f * HS, -5.4f * HS,  5.8f * HS, -6.8f * HS, 10.5f * HS, -5.5f * HS);
    rr_renderer_bezier_curve_to(renderer, 14.8f * HS, -4.3f * HS, 18.8f * HS, -3.9f * HS, 20.4f * HS, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 18.8f * HS,  3.9f * HS, 14.8f * HS,  4.3f * HS, 10.5f * HS,  5.5f * HS);
    rr_renderer_bezier_curve_to(renderer,  5.8f * HS,  6.8f * HS,  1.5f * HS,  5.4f * HS,  1.5f * HS, 0.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BEVEL_LIGHT);
    rr_renderer_fill(renderer);

    // Vân giáp mũi chữ V ở chóp mõm trước
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 17.5f * HS, -4.6f);
    rr_renderer_quadratic_curve_to(renderer, 21.4f * HS, 0.0f, 17.5f * HS, 4.6f);
    rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
    rr_renderer_set_line_width(renderer, 1.65f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_stroke(renderer);

    // Đốm vảy thái dương & Gờ mày tức giận
    for (int d = -1; d <= 1; d += 2) {
        float dir = (float)d;
        struct rr_renderer_context_state cstate;
        rr_renderer_context_state_init(renderer, &cstate);
        rr_renderer_translate(renderer, 4.8f * HS, dir * 6.8f);
        rr_renderer_rotate(renderer, dir * 0.25f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 1.65f * HS, 1.05f);
        rr_renderer_set_fill(renderer, PAL_PLATE_MID);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &cstate);

        rr_renderer_context_state_init(renderer, &cstate);
        rr_renderer_translate(renderer, 16.2f * HS, dir * 4.3f);
        rr_renderer_rotate(renderer, -dir * 0.2f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 1.2f * HS, 0.8f);
        rr_renderer_set_fill(renderer, PAL_PLATE_MID);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &cstate);

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 5.2f * HS, dir * 5.8f);
        rr_renderer_quadratic_curve_to(renderer, 10.0f * HS, dir * 4.5f, 14.8f * HS, dir * 3.1f);
        rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
        rr_renderer_set_line_width(renderer, 1.65f);
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_stroke(renderer);
    }

    // Hõm sọ giữa trán + Gai sừng đỉnh đầu
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 6.2f * HS, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 10.8f * HS, -2.6f, 15.8f * HS, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 10.8f * HS,  2.6f,  6.2f * HS, 0.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_PLATE_MID);
    rr_renderer_fill(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 1.8f * HS, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 5.0f * HS, -1.65f, 7.8f * HS, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 5.0f * HS,  1.65f, 1.8f * HS, 0.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BEVEL_LIGHT);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 1.2f);
    rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
    rr_renderer_stroke(renderer);

    rr_renderer_restore(renderer);

    // Viền ngoài hộp sọ
    traceSauropodSkull(renderer, HS);
    rr_renderer_set_line_width(renderer, 2.65f);
    rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
    rr_renderer_stroke(renderer);

    // Hai vết mắt tức giận
    for (int d = -1; d <= 1; d += 2) {
        float dir = (float)d;
        struct rr_renderer_context_state cstate;
        rr_renderer_context_state_init(renderer, &cstate);
        rr_renderer_translate(renderer, 11.2f * HS, dir * 5.8f);
        rr_renderer_rotate(renderer, -dir * 0.34f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 2.95f, 1.25f);
        rr_renderer_set_fill(renderer, PAL_EYE_FILL);
        rr_renderer_fill(renderer);
        rr_renderer_context_state_free(renderer, &cstate);
    }

    rr_renderer_context_state_free(renderer, &state);
}

static void drawUpgradedHead1(struct rr_renderer *renderer, float t)
{
    struct body_profile pHead = sampleBodyProfile(HEAD_ANCHOR_X, t);

    float subtleHeadNod = 0.055f * sinf(t * 3.0f - 0.6f);
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, pHead.x, pHead.cy);
    rr_renderer_rotate(renderer, pHead.angle * 0.7f + subtleHeadNod);
    rr_diplodocus_head_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_diplodocus_body_draw(struct rr_renderer *renderer)
{
    float t = 0.0f;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -REF_CX, -CENTER_Y);

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Thân và cổ (Nền)
    traceBodyAndNeckPath(renderer, t);
    rr_renderer_set_fill(renderer, PAL_BODY_FILL);
    rr_renderer_fill(renderer);

    // Khối sống lưng, vân đốt, vảy hông (Clipped vào thân)
    rr_renderer_save(renderer);
    traceBodyAndNeckPath(renderer, t);
    rr_renderer_clip(renderer);
    drawHipAndDorsalStructure(renderer, t);
    rr_renderer_restore(renderer);

    // Viền ngoài thân & cổ
    traceBodyAndNeckPath(renderer, t);
    rr_renderer_set_line_width(renderer, 2.65f);
    rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_diplodocus_draw(struct rr_renderer *renderer, float raw_time)
{
    float t = raw_time / 2.25f;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -REF_CX, -CENTER_Y);

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Chân
    drawSauropodFeet(renderer, t);

    // 2. Thân và cổ (Nền)
    traceBodyAndNeckPath(renderer, t);
    rr_renderer_set_fill(renderer, PAL_BODY_FILL);
    rr_renderer_fill(renderer);

    // 3. Khối sống lưng, vân đốt, vảy hông (Clipped vào thân)
    rr_renderer_save(renderer);
    traceBodyAndNeckPath(renderer, t);
    rr_renderer_clip(renderer);
    drawHipAndDorsalStructure(renderer, t);
    rr_renderer_restore(renderer);

    // 4. Viền ngoài thân & cổ
    traceBodyAndNeckPath(renderer, t);
    rr_renderer_set_line_width(renderer, 2.65f);
    rr_renderer_set_stroke(renderer, PAL_BAND_STROKE);
    rr_renderer_stroke(renderer);

    // 5. Khối đầu Sauropod ở đỉnh cổ
    drawUpgradedHead1(renderer, t);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_diplodocus_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 0.85f);
    rr_diplodocus_draw(renderer, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}
