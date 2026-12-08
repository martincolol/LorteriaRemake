#include <Client/Assets/Mob/WyvernDragon.h>
#include <Client/Renderer/Renderer.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct rr_pt {
    float x;
    float y;
};

struct rainbow_band {
    uint32_t fill;
    uint32_t shade;
    uint32_t border;
};

static const struct rainbow_band RAINBOW_BANDS[6] = {
    { 0xffff4d4d, 0xffd93636, 0xffb82828 }, // 0: Red
    { 0xffffa94d, 0xffe58b30, 0xffbd6b1a }, // 1: Orange
    { 0xffffe65d, 0xffe5cb3e, 0xffbaa01c }, // 2: Yellow
    { 0xff7eef6d, 0xff62d152, 0xff42a733 }, // 3: Green
    { 0xff4dd9e8, 0xff35bdd0, 0xff2493a3 }, // 4: Cyan
    { 0xff9e78ff, 0xff825ce5, 0xff613eb8 }, // 5: Violet
};

struct dragon_theme {
    uint8_t element; // 1: ice, 2: fire, 3: lightning, 4: earth, 5: fusion
    uint32_t L;
    uint32_t M;
    uint32_t D;
    uint32_t ridge;
    uint32_t wingMembrane;
    uint32_t wingInner;
    uint32_t wingBone;
    uint32_t hornFill;
    uint32_t hornStroke;
    uint32_t clawFill;
    uint32_t accent;
    uint32_t eyeFill;
    uint32_t eyePupil;
};

static const struct dragon_theme DRAGON_THEMES[6] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // dummy 0
    // 1. Ice Dragon
    {
        1,
        0xff81cdca, 0xff57aca6, 0xff3b7874, 0xffa3dada,
        0xffa3dada, 0xff81cdca, 0xff1f3f40, 0xff1f3f40,
        0xff3b7874, 0xffffffff, 0xffffffff, 0xffb12830, 0xffffffff
    },
    // 2. Fire Dragon
    {
        2,
        0xff402321, 0xff542e2a, 0xff261312, 0xff542e2a,
        0xff361d1b, 0xff4a2825, 0xffb3afaf, 0xffb3afaf,
        0xff261312, 0xffb3afaf, 0xffb3afaf, 0xffb12830, 0xffffffff
    },
    // 3. Lightning Dragon
    {
        3,
        0xff2af2e5, 0xffffffff, 0xff178f86, 0xff20c4b8,
        0xff20c4b8, 0xff2af2e5, 0xffffffff, 0xffffffff,
        0xff178f86, 0xffffffff, 0xffffffff, 0xffffffff, 0
    },
    // 4. Earth Dragon
    {
        4,
        0xff9a7c55, 0xff826744, 0xff695133, 0xff826744,
        0xff826744, 0xff9a7c55, 0xffc29d6b, 0xffc29d6b,
        0xff695133, 0xffe6cba1, 0xffc29d6b, 0xffffe65d, 0xffffffff
    },
    // 5. Rainbow Dragon (Fusion) - WHITE BORDER #FFFFFF
    {
        5,
        0xffffe65d, 0xffd99b26, 0xffffffff, 0xff5b4699,
        0xff4dd9e8, 0xff7eef6d, 0xffffe65d, 0xffffe65d,
        0xffffffff, 0xffffffff, 0xffffffff, 0xffff4d4d, 0xffffffff
    }
};

static void trace_rounded_polygon(struct rr_renderer *r, const struct rr_pt *pts, int n, float radius)
{
    rr_renderer_begin_path(r);
    for (int i = 0; i < n; i++)
    {
        const struct rr_pt pPrev = pts[(i + n - 1) % n];
        const struct rr_pt pCurr = pts[i];
        const struct rr_pt pNext = pts[(i + 1) % n];

        float v1x = pPrev.x - pCurr.x;
        float v1y = pPrev.y - pCurr.y;
        float v2x = pNext.x - pCurr.x;
        float v2y = pNext.y - pCurr.y;

        float len1 = hypotf(v1x, v1y);
        if (len1 < 0.001f) len1 = 1.0f;
        float len2 = hypotf(v2x, v2y);
        if (len2 < 0.001f) len2 = 1.0f;

        float rad = radius;
        if (rad > len1 * 0.45f) rad = len1 * 0.45f;
        if (rad > len2 * 0.45f) rad = len2 * 0.45f;

        float sx = pCurr.x + (v1x / len1) * rad;
        float sy = pCurr.y + (v1y / len1) * rad;
        float ex = pCurr.x + (v2x / len2) * rad;
        float ey = pCurr.y + (v2y / len2) * rad;

        if (i == 0) rr_renderer_move_to(r, sx, sy);
        else rr_renderer_line_to(r, sx, sy);
        rr_renderer_quadratic_curve_to(r, pCurr.x, pCurr.y, ex, ey);
    }
    rr_renderer_close_path(r);
}

static void fill_and_stroke_rounded_part(struct rr_renderer *r, const struct rr_pt *pts, int n, float radius, uint32_t fillCol, uint32_t strokeCol, float strokeW)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_set_line_cap(r, 1);

    trace_rounded_polygon(r, pts, n, radius);
    rr_renderer_set_fill(r, fillCol);
    rr_renderer_fill(r);

    rr_renderer_set_line_width(r, strokeW);
    rr_renderer_set_stroke(r, strokeCol);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &state);
}

static void trace_star_polygon(struct rr_renderer *r, int points, float rOut, float rIn, float rotOffset)
{
    rr_renderer_begin_path(r);
    int total = points * 2;
    for (int i = 0; i < total; i++)
    {
        float rad = (i % 2 == 0) ? rOut : rIn;
        float a = rotOffset + ((float)i * (float)M_PI) / (float)points;
        float x = cosf(a) * rad;
        float y = sinf(a) * rad;
        if (i == 0) rr_renderer_move_to(r, x, y);
        else rr_renderer_line_to(r, x, y);
    }
    rr_renderer_close_path(r);
}

static void draw_crescents(struct rr_renderer *r, float xHi, float xLo, float (*halfFn)(float), float k, uint32_t col, float gap)
{
    float xc = xHi;
    while (xc > xLo)
    {
        float A = halfFn(xc) * k - 1.5f;
        if (A < 3.5f) break;
        float Bf = A * -0.38f;
        float Tk = fmaxf(3.5f, A * 0.28f);
        int N = 12;
        rr_renderer_begin_path(r);
        for (int i = 0; i <= N; i++)
        {
            float u = -1.0f + (2.0f * (float)i) / (float)N;
            float q = 1.0f - u * u;
            float px = xc + Bf * q;
            float py = u * A;
            if (i == 0) rr_renderer_move_to(r, px, py);
            else rr_renderer_line_to(r, px, py);
        }
        for (int i = N; i >= 0; i--)
        {
            float u = -1.0f + (2.0f * (float)i) / (float)N;
            float q = 1.0f - u * u;
            float px = xc + Bf * q - Tk * q;
            float py = u * A;
            rr_renderer_line_to(r, px, py);
        }
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, col);
        rr_renderer_fill(r);
        xc -= Tk * 2.25f + gap;
    }
}

static void fill_curved_rainbow_scales(struct rr_renderer *r, float xMin, float xMax, float yMax, const int *bandIndices, int count)
{
    float step = (xMax - xMin) / (float)count;
    for (int i = 0; i < count; i++)
    {
        const struct rainbow_band *band = &RAINBOW_BANDS[bandIndices[i]];
        float xLeft = xMin + (float)i * step - 22.0f;
        float xRight = xMin + (float)(i + 1) * step + 14.0f;

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, xRight, -yMax);
        rr_renderer_line_to(r, xLeft + 18.0f, -yMax);
        rr_renderer_quadratic_curve_to(r, xLeft - 18.0f, 0.0f, xLeft + 18.0f, yMax);
        rr_renderer_line_to(r, xRight, yMax);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, band->fill);
        rr_renderer_fill(r);

        if (i > 0)
        {
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, xLeft + 22.0f, -yMax);
            rr_renderer_quadratic_curve_to(r, xLeft - 14.0f, 0.0f, xLeft + 22.0f, yMax);
            rr_renderer_set_line_width(r, 5.0f);
            rr_renderer_set_stroke(r, band->shade);
            rr_renderer_stroke(r);
        }
    }
}

static float torso_half_width(float x)
{
    float u = (x + 27.0f) / 91.0f;
    return fabsf(u) < 1.0f ? 46.0f * sqrtf(1.0f - u * u) : 0.0f;
}

static float neck_half_width(float x)
{
    if (x < 20.0f || x > 122.0f) return 0.0f;
    return 26.0f;
}

static float tail_half_width(float x)
{
    if (x < -158.0f || x > 66.0f) return 0.0f;
    float u = (x + 158.0f) / 224.0f;
    return 4.5f + 30.5f * powf(u, 0.82f);
}

static const uint32_t FUSION_SPINE_COLORS[4] = { 0xffffffff, 0xffffe65d, 0xff8ad3e3, 0xffff8e8e };

static void draw_dorsal_scute(struct rr_renderer *r, float x, float y, float len, float wid, const struct dragon_theme *theme, int spineIndex)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, x, y);

    uint32_t fillCol = (theme->element == 5)
        ? FUSION_SPINE_COLORS[spineIndex % 4]
        : theme->accent;

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, len * 1.12f, 0.0f);
    rr_renderer_quadratic_curve_to(r, len * 0.25f, -wid * 1.42f, -len * 1.18f, 0.0f);
    rr_renderer_quadratic_curve_to(r, len * 0.25f,  wid * 1.42f,  len * 1.12f, 0.0f);
    rr_renderer_close_path(r);

    rr_renderer_set_fill(r, fillCol);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &state);
}

static void trace_tail_hull_path(struct rr_renderer *r)
{
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 64.0f, -34.0f);
    rr_renderer_bezier_curve_to(r, 10.0f, -28.0f, -75.0f, -18.0f, -158.0f, -5.0f);
    rr_renderer_partial_arc(r, -158.0f, 0.0f, 5.0f, -M_PI * 0.5f, M_PI * 0.5f, 0);
    rr_renderer_bezier_curve_to(r, -75.0f, 18.0f, 10.0f, 28.0f, 64.0f, 34.0f);
    rr_renderer_partial_arc(r, 64.0f, 0.0f, 34.0f, M_PI * 0.5f, -M_PI * 0.5f, 1);
    rr_renderer_close_path(r);
}

static void draw_dragon_tail(struct rr_renderer *r, const struct dragon_theme *theme, float w)
{
    float tailSwing = 0.13f * sinf(w * 0.5f - 1.0f);

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, -102.0f, 0.0f);
    rr_renderer_rotate(r, tailSwing);
    rr_renderer_translate(r, -60.0f, 0.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // A. Fins / clubs on side of tail
    if (theme->element == 1) // Ice
    {
        const float fins[3][5] = {
            { -102.0f, 10.0f, 14.0f, 6.5f, 0.55f },
            { -124.0f,  8.0f, 16.0f, 7.2f, 0.48f },
            { -146.0f,  5.0f, 19.0f, 8.0f, 0.36f }
        };
        for (int i = 0; i < 3; i++)
        {
            for (int dir = -1; dir <= 1; dir += 2)
            {
                struct rr_renderer_context_state st;
                rr_renderer_context_state_init(r, &st);
                rr_renderer_translate(r, fins[i][0], (float)dir * fins[i][1]);
                rr_renderer_rotate(r, (float)dir * fins[i][4]);
                rr_renderer_begin_path(r);
                rr_renderer_ellipse(r, -fins[i][2] * 0.45f, 0.0f, fins[i][2], fins[i][3]);
                rr_renderer_set_fill(r, theme->M);
                rr_renderer_fill(r);
                rr_renderer_set_line_width(r, 4.6f);
                rr_renderer_set_stroke(r, theme->D);
                rr_renderer_stroke(r);
                rr_renderer_context_state_free(r, &st);
            }
        }
    }
    else if (theme->element == 2) // Fire
    {
        const float clubs[2][5] = {
            { -116.0f,  9.0f, 15.0f,  7.5f, 0.58f },
            { -142.0f,  6.0f, 21.0f, 10.2f, 0.38f }
        };
        for (int i = 0; i < 2; i++)
        {
            for (int dir = -1; dir <= 1; dir += 2)
            {
                struct rr_renderer_context_state st;
                rr_renderer_context_state_init(r, &st);
                rr_renderer_translate(r, clubs[i][0], (float)dir * clubs[i][1]);
                rr_renderer_rotate(r, (float)dir * clubs[i][4]);
                rr_renderer_begin_path(r);
                rr_renderer_ellipse(r, -clubs[i][2] * 0.4f, 0.0f, clubs[i][2], clubs[i][3]);
                rr_renderer_set_fill(r, 0xffb3afaf);
                rr_renderer_fill(r);
                rr_renderer_set_line_width(r, 4.6f);
                rr_renderer_set_stroke(r, theme->D);
                rr_renderer_stroke(r);
                rr_renderer_context_state_free(r, &st);
            }
        }
    }
    else if (theme->element == 3) // Lightning
    {
        const float barbs[3][3] = {
            { -35.0f, 18.0f, 22.0f },
            { -82.0f, 13.0f, 24.0f },
            { -126.0f, 8.0f, 26.0f }
        };
        for (int i = 0; i < 3; i++)
        {
            for (int dir = -1; dir <= 1; dir += 2)
            {
                const struct rr_pt pts[3] = {
                    { barbs[i][0] + 10.0f, (float)dir * (barbs[i][1] - 4.0f) },
                    { barbs[i][0] - barbs[i][2], (float)dir * (barbs[i][1] + 15.0f) },
                    { barbs[i][0] - 8.0f, (float)dir * (barbs[i][1] - 4.0f) }
                };
                fill_and_stroke_rounded_part(r, pts, 3, 3.8f, 0xffffffff, theme->D, 4.4f);
            }
        }
    }
    else if (theme->element == 4) // Earth
    {
        const float spikes[3][3] = {
            {   8.0f, 22.0f, 1.00f },
            { -44.0f, 17.0f, 0.92f },
            { -94.0f, 12.0f, 0.84f }
        };
        for (int i = 0; i < 3; i++)
        {
            for (int dir = -1; dir <= 1; dir += 2)
            {
                float s = spikes[i][2];
                const struct rr_pt pts[3] = {
                    { spikes[i][0] + 12.0f * s, (float)dir * (spikes[i][1] - 4.0f) },
                    { spikes[i][0] -  8.0f * s, (float)dir * (spikes[i][1] + 18.0f * s) },
                    { spikes[i][0] - 14.0f * s, (float)dir * (spikes[i][1] - 4.0f) }
                };
                fill_and_stroke_rounded_part(r, pts, 3, 4.0f, theme->hornFill, theme->D, 4.4f);
            }
        }
    }
    else // Rainbow
    {
        const float rainbowFins[3][6] = {
            { -64.0f,  14.0f, 15.0f, 7.0f, 0.50f, 3.0f },
            { -106.0f, 10.0f, 17.0f, 7.5f, 0.44f, 4.0f },
            { -142.0f,  6.0f, 19.0f, 8.2f, 0.36f, 5.0f }
        };
        for (int i = 0; i < 3; i++)
        {
            uint32_t col = RAINBOW_BANDS[(int)rainbowFins[i][5]].fill;
            for (int dir = -1; dir <= 1; dir += 2)
            {
                struct rr_renderer_context_state st;
                rr_renderer_context_state_init(r, &st);
                rr_renderer_translate(r, rainbowFins[i][0], (float)dir * rainbowFins[i][1]);
                rr_renderer_rotate(r, (float)dir * rainbowFins[i][4]);
                rr_renderer_begin_path(r);
                rr_renderer_ellipse(r, -rainbowFins[i][2] * 0.4f, 0.0f, rainbowFins[i][2], rainbowFins[i][3]);
                rr_renderer_set_fill(r, col);
                rr_renderer_fill(r);
                rr_renderer_set_line_width(r, 4.6f);
                rr_renderer_set_stroke(r, theme->D); // WHITE #FFFFFF
                rr_renderer_stroke(r);
                rr_renderer_context_state_free(r, &st);
            }
        }
    }

    // B. Tail Tip at (-156, 0)
    {
        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(r, &st);
        rr_renderer_translate(r, -156.0f, 0.0f);
        if (theme->element == 1) // Ice
        {
            const struct rr_pt pts[4] = {
                { 14.0f, 0.0f }, { -4.0f, -8.0f }, { -28.0f, 0.0f }, { -4.0f, 8.0f }
            };
            fill_and_stroke_rounded_part(r, pts, 4, 3.5f, 0xffffffff, theme->D, 4.5f);
        }
        else if (theme->element == 3) // Lightning
        {
            const struct rr_pt pts[6] = {
                { 16.0f, 0.0f }, { -2.0f, -19.0f }, { -7.0f, -8.0f },
                { -38.0f, 0.0f }, { -7.0f, 8.0f }, { -2.0f, 19.0f }
            };
            fill_and_stroke_rounded_part(r, pts, 6, 3.2f, 0xffffffff, theme->D, 4.5f);
        }
        else if (theme->element == 4) // Earth
        {
            const struct rr_pt pts[7] = {
                { 18.0f, -11.0f }, { -2.0f, -19.0f }, { -24.0f, -16.0f },
                { -34.0f, 0.0f }, { -24.0f, 16.0f }, { -2.0f, 19.0f }, { 18.0f, 11.0f }
            };
            fill_and_stroke_rounded_part(r, pts, 7, 4.5f, 0xffc29d6b, theme->D, 4.6f);
        }
        else if (theme->element == 5) // Rainbow
        {
            const struct rr_pt pts[4] = {
                { 14.0f, 0.0f }, { -5.0f, -10.0f }, { -32.0f, 0.0f }, { -5.0f, 10.0f }
            };
            fill_and_stroke_rounded_part(r, pts, 4, 4.0f, 0xffffe65d, theme->D, 4.6f); // Gold tip inside white border
        }
        rr_renderer_context_state_free(r, &st);
    }

    // C. Main Tail Hull
    trace_tail_hull_path(r);
    rr_renderer_set_fill(r, theme->L);
    rr_renderer_fill(r);

    rr_renderer_save(r);
    trace_tail_hull_path(r);
    rr_renderer_clip(r);

    if (theme->element == 5)
    {
        const int tailBands[3] = { 5, 4, 3 };
        fill_curved_rainbow_scales(r, -162.0f, 96.0f, 40.0f, tailBands, 3);
    }
    else
    {
        draw_crescents(r, 52.0f, -135.0f, tail_half_width, 0.76f, theme->M, 9.0f);
    }

    // Ridge band
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 92.0f, -12.5f);
    rr_renderer_quadratic_curve_to(r, -30.0f, -9.5f, -160.0f, -3.2f);
    rr_renderer_line_to(r, -160.0f, 3.2f);
    rr_renderer_quadratic_curve_to(r, -30.0f, 9.5f, 92.0f, 12.5f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, theme->ridge);
    rr_renderer_fill(r);

    rr_renderer_restore(r);

    // Stroke border
    trace_tail_hull_path(r);
    rr_renderer_set_line_width(r, 5.4f);
    rr_renderer_set_stroke(r, theme->D);
    rr_renderer_stroke(r);

    // Tail dorsal scutes
    const float tSpines[6][3] = {
        {  36.0f, 8.6f, 4.1f },
        {  10.0f, 7.8f, 3.8f },
        { -16.0f, 7.0f, 3.4f },
        { -42.0f, 6.2f, 3.0f },
        { -68.0f, 5.5f, 2.6f },
        { -94.0f, 4.8f, 2.3f }
    };
    for (int i = 0; i < 6; i++)
    {
        draw_dorsal_scute(r, tSpines[i][0], 0.0f, tSpines[i][1], tSpines[i][2], theme, i + 2);
    }

    rr_renderer_context_state_free(r, &state);
}

static void draw_dragon_hind_leg(struct rr_renderer *r, const struct dragon_theme *theme, int dir, float w)
{
    float stepX = (float)dir * 12.0f * sinf(w);
    float stepRot = (float)dir * 0.06f * sinf(w);

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, -46.0f + stepX, (float)dir * 36.0f);
    rr_renderer_scale2(r, 1.0f, (float)dir);
    rr_renderer_rotate(r, stepRot);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    uint32_t legFill = (theme->element == 5) ? RAINBOW_BANDS[3].fill : theme->L;

    const float claws[3][5] = {
        { 22.0f, 20.0f, 0.22f, 10.0f, 3.5f },
        { 20.0f, 27.0f, 0.38f, 10.0f, 3.5f },
        { 15.0f, 33.0f, 0.52f,  9.0f, 3.2f }
    };
    for (int i = 0; i < 3; i++)
    {
        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(r, &st);
        rr_renderer_translate(r, claws[i][0], claws[i][1]);
        rr_renderer_rotate(r, claws[i][2]);
        const struct rr_pt pts[3] = {
            { -2.0f, -claws[i][4] },
            { claws[i][3], 0.0f },
            { -2.0f, claws[i][4] }
        };
        fill_and_stroke_rounded_part(r, pts, 3, 2.4f, theme->clawFill, theme->D, 3.8f);
        rr_renderer_context_state_free(r, &st);
    }

    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -6.0f, 12.0f, 24.0f, 16.0f);
    rr_renderer_set_fill(r, legFill);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.2f);
    rr_renderer_set_stroke(r, theme->D);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &state);
}

static void draw_wing_hand_claws(struct rr_renderer *r, float wristX, float wristY, int dir, const struct dragon_theme *theme)
{
    float fdir = (float)dir;
    const float claws[2][5] = {
        { 3.0f, -3.0f, 0.12f, 20.0f, 5.2f },
        { 1.0f,  6.0f, 0.52f, 16.0f, 4.5f }
    };
    for (int i = 0; i < 2; i++)
    {
        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(r, &st);
        rr_renderer_translate(r, wristX + claws[i][0], wristY + fdir * claws[i][1]);
        rr_renderer_rotate(r, fdir * claws[i][2]);
        const struct rr_pt pts[3] = {
            { -3.0f, -claws[i][4] },
            { claws[i][3], 0.0f },
            { -3.0f, claws[i][4] }
        };
        fill_and_stroke_rounded_part(r, pts, 3, 3.0f, theme->clawFill, theme->hornStroke, 4.2f);
        rr_renderer_context_state_free(r, &st);
    }
}

static void trace_wing_silhouette(struct rr_renderer *r, int dir, const struct dragon_theme *theme)
{
    float fdir = (float)dir;
    float rootX = 30.0f,     rootY = fdir * 22.0f;
    float elbowX = -4.0f,    elbowY = fdir * 68.0f;
    float wristX = 48.0f,    wristY = fdir * 134.0f;
    float tipOutX = -150.0f, tipOutY = fdir * 148.0f;
    float tipMidX = -160.0f, tipMidY = fdir * 104.0f;
    float tipInX  = -136.0f, tipInY  = fdir * 62.0f;
    float flankX  = -94.0f,  flankY  = fdir * 24.0f;

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, rootX, rootY);
    rr_renderer_line_to(r, elbowX, elbowY);
    rr_renderer_quadratic_curve_to(r, 20.0f, fdir * 104.0f, wristX, wristY);
    rr_renderer_bezier_curve_to(r, 6.0f, fdir * 150.0f, -76.0f, fdir * 156.0f, tipOutX, tipOutY);

    if (theme->element == 1) // Ice
    {
        rr_renderer_line_to(r, -132.0f, fdir * 124.0f);
        rr_renderer_line_to(r, tipMidX, tipMidY);
        rr_renderer_line_to(r, -124.0f, fdir * 82.0f);
        rr_renderer_line_to(r, tipInX, tipInY);
        rr_renderer_line_to(r, -106.0f, fdir * 44.0f);
        rr_renderer_line_to(r, flankX, flankY);
    }
    else if (theme->element == 3) // Lightning
    {
        rr_renderer_line_to(r, -126.0f, fdir * 128.0f);
        rr_renderer_line_to(r, -164.0f, fdir * 116.0f);
        rr_renderer_line_to(r, -128.0f, fdir * 98.0f);
        rr_renderer_line_to(r, tipMidX, tipMidY);
        rr_renderer_line_to(r, -120.0f, fdir * 80.0f);
        rr_renderer_line_to(r, tipInX, tipInY);
        rr_renderer_line_to(r, -104.0f, fdir * 42.0f);
        rr_renderer_line_to(r, flankX, flankY);
    }
    else
    {
        rr_renderer_quadratic_curve_to(r, -134.0f, fdir * 120.0f, tipMidX, tipMidY);
        rr_renderer_quadratic_curve_to(r, -126.0f, fdir * 78.0f,  tipInX,  tipInY);
        rr_renderer_quadratic_curve_to(r, -108.0f, fdir * 42.0f,  flankX,  flankY);
    }
    rr_renderer_close_path(r);
}

static void draw_wyvern_wing_arms(struct rr_renderer *r, const struct dragon_theme *theme, float flap)
{
    for (int dir = -1; dir <= 1; dir += 2)
    {
        float fdir = (float)dir;
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(r, &state);
        rr_renderer_translate(r, 30.0f, fdir * 22.0f);
        rr_renderer_rotate(r, fdir * flap);
        rr_renderer_translate(r, -30.0f, -fdir * 22.0f);
        rr_renderer_set_line_cap(r, 1);
        rr_renderer_set_line_join(r, 1);

        float rootX = 30.0f,     rootY = fdir * 22.0f;
        float elbowX = -4.0f,    elbowY = fdir * 68.0f;
        float wristX = 48.0f,    wristY = fdir * 134.0f;
        float tipOutX = -150.0f, tipOutY = fdir * 148.0f;
        float tipMidX = -160.0f, tipMidY = fdir * 104.0f;
        float tipInX  = -136.0f, tipInY  = fdir * 62.0f;
        float flankX  = -94.0f,  flankY  = fdir * 24.0f;

        // 1. Membrane Base
        trace_wing_silhouette(r, dir, theme);
        uint32_t memFill = (theme->element == 5) ? RAINBOW_BANDS[0].fill : theme->wingMembrane;
        rr_renderer_set_fill(r, memFill);
        rr_renderer_fill(r);

        // 2. Wing membrane internal chambers
        rr_renderer_save(r);
        trace_wing_silhouette(r, dir, theme);
        rr_renderer_clip(r);

        if (theme->element == 5) // Rainbow Wyvern chambers
        {
            // Middle Chamber: Emerald Green #7EEF6D
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, wristX, wristY);
            rr_renderer_quadratic_curve_to(r, -52.0f, fdir * 124.0f, tipMidX, tipMidY);
            rr_renderer_line_to(r, -170.0f, fdir * 50.0f);
            rr_renderer_line_to(r, flankX, flankY);
            rr_renderer_line_to(r, rootX, rootY);
            rr_renderer_close_path(r);
            rr_renderer_set_fill(r, RAINBOW_BANDS[3].fill);
            rr_renderer_fill(r);

            // Outer Chamber: Amber Orange #FFA94D
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, wristX, wristY);
            rr_renderer_bezier_curve_to(r, -10.0f, fdir * 140.0f, -80.0f, fdir * 140.0f, tipOutX, tipOutY);
            rr_renderer_line_to(r, tipMidX, tipMidY);
            rr_renderer_quadratic_curve_to(r, -52.0f, fdir * 124.0f, wristX, wristY);
            rr_renderer_close_path(r);
            rr_renderer_set_fill(r, RAINBOW_BANDS[1].fill);
            rr_renderer_fill(r);

            // Inner Chamber: Ice Cyan #4DD9E8
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, rootX, rootY);
            rr_renderer_line_to(r, elbowX, elbowY);
            rr_renderer_line_to(r, wristX, wristY);
            rr_renderer_quadratic_curve_to(r, -45.0f, fdir * 94.0f, tipInX, tipInY);
            rr_renderer_line_to(r, flankX, flankY);
            rr_renderer_close_path(r);
            rr_renderer_set_fill(r, RAINBOW_BANDS[4].fill);
            rr_renderer_fill(r);
        }
        else
        {
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, rootX, rootY);
            rr_renderer_line_to(r, elbowX, elbowY);
            rr_renderer_line_to(r, wristX, wristY);
            rr_renderer_quadratic_curve_to(r, -45.0f, fdir * 94.0f, tipInX, tipInY);
            rr_renderer_line_to(r, flankX, flankY);
            rr_renderer_close_path(r);
            rr_renderer_set_fill(r, theme->wingInner);
            rr_renderer_fill(r);
        }
        rr_renderer_restore(r);

        // 3. Wing Outer Stroke (Rainbow = WHITE #FFFFFF)
        trace_wing_silhouette(r, dir, theme);
        rr_renderer_set_line_width(r, 5.6f);
        rr_renderer_set_stroke(r, theme->D);
        rr_renderer_stroke(r);

        // 4. Wing Finger Struts
        rr_renderer_save(r);
        trace_wing_silhouette(r, dir, theme);
        rr_renderer_clip(r);

        const float struts[2][6] = {
            { -52.0f, fdir * 124.0f, tipMidX, tipMidY, 7.6f, 3.8f },
            { -45.0f, fdir *  94.0f, tipInX,  tipInY,  7.0f, 3.4f }
        };
        for (int s = 0; s < 2; s++)
        {
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, wristX, wristY);
            rr_renderer_quadratic_curve_to(r, struts[s][0], struts[s][1], struts[s][2], struts[s][3]);
            rr_renderer_set_line_width(r, struts[s][4]);
            rr_renderer_set_stroke(r, theme->D); // White on Rainbow
            rr_renderer_stroke(r);

            rr_renderer_set_line_width(r, struts[s][5]);
            rr_renderer_set_stroke(r, theme->wingBone);
            rr_renderer_stroke(r);
        }
        rr_renderer_restore(r);

        // 5. Forearm arm bone (Gập Khớp Style 1)
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, rootX, rootY);
        rr_renderer_line_to(r, elbowX, elbowY);
        rr_renderer_quadratic_curve_to(r, 20.0f, fdir * 104.0f, wristX, wristY);
        rr_renderer_set_line_width(r, 11.5f);
        rr_renderer_set_stroke(r, theme->D);
        rr_renderer_stroke(r);

        rr_renderer_set_line_width(r, 6.0f);
        rr_renderer_set_stroke(r, (theme->element == 5) ? RAINBOW_BANDS[2].fill : theme->L);
        rr_renderer_stroke(r);

        // 6. Wrist claws (symmetrical)
        draw_wing_hand_claws(r, wristX, wristY, dir, theme);

        rr_renderer_context_state_free(r, &state);
    }
}

static void trace_torso_path(struct rr_renderer *r, float pad)
{
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -27.0f, 0.0f, 91.0f + pad, 48.0f + pad);
}

static void trace_neck_path(struct rr_renderer *r, float pad)
{
    float rLeft = 27.0f + pad;
    float rRight = 24.0f + pad;
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 22.0f, -rLeft);
    rr_renderer_line_to(r, 94.0f, -rRight);
    rr_renderer_partial_arc(r, 94.0f, 0.0f, rRight, -M_PI * 0.5f, M_PI * 0.5f, 0);
    rr_renderer_line_to(r, 22.0f, rLeft);
    rr_renderer_partial_arc(r, 22.0f, 0.0f, rLeft, M_PI * 0.5f, -M_PI * 0.5f, 0);
    rr_renderer_close_path(r);
}

static void draw_dragon_body_and_neck(struct rr_renderer *r, const struct dragon_theme *theme)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Earth flank spikes
    if (theme->element == 4)
    {
        const float flankSpikes[4][3] = {
            {  12.0f, 40.0f, 1.00f },
            { -16.0f, 45.0f, 1.08f },
            { -46.0f, 45.0f, 1.05f },
            { -74.0f, 38.0f, 0.92f }
        };
        for (int i = 0; i < 4; i++)
        {
            for (int dir = -1; dir <= 1; dir += 2)
            {
                float s = flankSpikes[i][2];
                const struct rr_pt pts[3] = {
                    { flankSpikes[i][0] + 11.0f * s, (float)dir * (flankSpikes[i][1] - 4.0f) },
                    { flankSpikes[i][0] -  4.0f * s, (float)dir * (flankSpikes[i][1] + 19.0f * s) },
                    { flankSpikes[i][0] - 13.0f * s, (float)dir * (flankSpikes[i][1] - 4.0f) }
                };
                fill_and_stroke_rounded_part(r, pts, 3, 4.2f, theme->hornFill, theme->D, 4.4f);
            }
        }
    }

    // Outer border of Body & Neck
    trace_torso_path(r, 5.2f);
    rr_renderer_set_fill(r, theme->D);
    rr_renderer_fill(r);

    trace_neck_path(r, 5.2f);
    rr_renderer_set_fill(r, theme->D);
    rr_renderer_fill(r);

    // 1. Torso Core
    trace_torso_path(r, 0.0f);
    rr_renderer_set_fill(r, theme->L);
    rr_renderer_fill(r);

    rr_renderer_save(r);
    trace_torso_path(r, 0.0f);
    rr_renderer_clip(r);
    if (theme->element == 5)
    {
        const int bands[4] = { 4, 3, 2, 1 };
        fill_curved_rainbow_scales(r, -122.0f, 68.0f, 52.0f, bands, 4);
    }
    else
    {
        draw_crescents(r, 36.0f, -106.0f, torso_half_width, 0.78f, theme->M, 9.0f);
    }
    rr_renderer_restore(r);

    // 2. Neck Core
    trace_neck_path(r, 0.0f);
    rr_renderer_set_fill(r, theme->L);
    rr_renderer_fill(r);

    rr_renderer_save(r);
    trace_neck_path(r, 0.0f);
    rr_renderer_clip(r);
    if (theme->element == 5)
    {
        const int bands[3] = { 2, 1, 0 };
        fill_curved_rainbow_scales(r, 16.0f, 120.0f, 30.0f, bands, 3);
    }
    else
    {
        draw_crescents(r, 106.0f, 30.0f, neck_half_width, 0.76f, theme->M, 7.0f);
    }
    rr_renderer_restore(r);

    // Ridge band
    rr_renderer_save(r);
    trace_torso_path(r, 0.0f);
    rr_renderer_clip(r);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -122.0f, -11.5f);
    rr_renderer_quadratic_curve_to(r, -10.0f, -16.5f, 102.0f, -10.0f);
    rr_renderer_partial_arc(r, 102.0f, 0.0f, 10.0f, -M_PI * 0.5f, M_PI * 0.5f, 0);
    rr_renderer_quadratic_curve_to(r, -10.0f, 16.5f, -122.0f, 11.5f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, theme->ridge);
    rr_renderer_fill(r);
    rr_renderer_restore(r);

    // Dorsal Spines on body
    const float dorsalSpines[8][3] = {
        {   84.0f,  8.4f, 3.9f },
        {   58.0f,  9.0f, 4.2f },
        {   30.0f,  9.8f, 4.5f },
        {    0.0f, 10.5f, 4.8f },
        {  -30.0f, 10.5f, 4.8f },
        {  -58.0f,  9.6f, 4.4f },
        {  -84.0f,  8.8f, 4.1f },
        { -108.0f,  8.0f, 3.8f }
    };
    for (int i = 0; i < 8; i++)
    {
        draw_dorsal_scute(r, dorsalSpines[i][0], 0.0f, dorsalSpines[i][1], dorsalSpines[i][2], theme, i);
    }

    rr_renderer_context_state_free(r, &state);
}

static void trace_skull_path(struct rr_renderer *r, float pad)
{
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 76.0f + pad, 0.0f);
    rr_renderer_bezier_curve_to(r, 76.0f + pad, -(9.0f + pad * 0.6f), 72.0f + pad, -(14.0f + pad * 0.8f), 64.0f + pad * 0.6f, -(16.0f + pad));
    rr_renderer_bezier_curve_to(r, 48.0f, -(18.0f + pad), 28.0f, -(19.0f + pad), 12.0f, -(30.0f + pad));
    rr_renderer_bezier_curve_to(r, 2.0f, -(35.0f + pad), -10.0f, -(37.0f + pad), -24.0f, -(35.0f + pad));
    rr_renderer_line_to(r, -42.0f - pad * 0.7f, -(25.0f + pad * 0.8f));
    rr_renderer_quadratic_curve_to(r, -34.0f - pad * 0.6f, -14.0f, -34.0f - pad * 0.6f, 0.0f);
    rr_renderer_quadratic_curve_to(r, -34.0f - pad * 0.6f,  14.0f, -42.0f - pad * 0.7f,  25.0f + pad * 0.8f);
    rr_renderer_line_to(r, -24.0f, 35.0f + pad);
    rr_renderer_bezier_curve_to(r, -10.0f, 37.0f + pad, 2.0f, 35.0f + pad, 12.0f, 30.0f + pad);
    rr_renderer_bezier_curve_to(r, 28.0f, 19.0f + pad, 48.0f, 18.0f + pad, 64.0f + pad * 0.6f, 16.0f + pad);
    rr_renderer_bezier_curve_to(r, 72.0f + pad, 14.0f + pad * 0.8f, 76.0f + pad, 9.0f + pad * 0.6f, 76.0f + pad, 0.0f);
    rr_renderer_close_path(r);
}

static void draw_rounded_main_horn(struct rr_renderer *r, int dir, uint32_t fillCol, uint32_t strokeCol)
{
    float fdir = (float)dir;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -10.0f, fdir * 18.0f);
    rr_renderer_bezier_curve_to(r, -34.0f, fdir * 42.0f, -68.0f, fdir * 52.0f, -96.0f, fdir * 46.0f);
    rr_renderer_quadratic_curve_to(r, -106.0f, fdir * 43.0f, -100.0f, fdir * 36.0f);
    rr_renderer_bezier_curve_to(r, -76.0f, fdir * 28.0f, -48.0f, fdir * 21.0f, -28.0f, fdir * 8.0f);
    rr_renderer_close_path(r);

    rr_renderer_set_fill(r, fillCol);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.0f);
    rr_renderer_set_stroke(r, strokeCol);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &state);
}

static void draw_dragon_head(struct rr_renderer *r, const struct dragon_theme *theme, float w)
{
    float headNod = 0.06f * sinf(w * 0.5f + 0.8f);

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, 98.0f, 0.0f);
    rr_renderer_rotate(r, headNod);
    rr_renderer_translate(r, 36.0f, 0.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // 1. Dragon Horns
    for (int dir = -1; dir <= 1; dir += 2)
    {
        float fdir = (float)dir;
        if (theme->element == 1) // Ice
        {
            const struct rr_pt cheekPts[5] = {
                { -12.0f, fdir * 24.0f },
                { -42.0f, fdir * 46.0f },
                { -34.0f, fdir * 27.0f },
                { -64.0f, fdir * 44.0f },
                { -30.0f, fdir * 16.0f }
            };
            fill_and_stroke_rounded_part(r, cheekPts, 5, 3.6f, 0xffffffff, theme->D, 4.6f);
            draw_rounded_main_horn(r, dir, theme->hornFill, theme->D);
        }
        else if (theme->element == 2) // Fire
        {
            const struct rr_pt cheekPts[3] = {
                { -12.0f, fdir * 24.0f },
                { -35.0f, fdir * 54.0f },
                { -48.0f, fdir * 24.0f }
            };
            fill_and_stroke_rounded_part(r, cheekPts, 3, 4.2f, 0xffb3afaf, theme->D, 4.6f);
            draw_rounded_main_horn(r, dir, 0xffb3afaf, theme->D);
        }
        else if (theme->element == 3) // Lightning
        {
            const struct rr_pt cheekPts[5] = {
                { -14.0f, fdir * 25.0f },
                { -38.0f, fdir * 47.0f },
                { -34.0f, fdir * 32.0f },
                { -62.0f, fdir * 46.0f },
                { -28.0f, fdir * 18.0f }
            };
            fill_and_stroke_rounded_part(r, cheekPts, 5, 3.5f, 0xffffffff, theme->D, 4.6f);
            draw_rounded_main_horn(r, dir, 0xffffffff, theme->D);
        }
        else if (theme->element == 4) // Earth
        {
            const struct rr_pt snoutSpikes[3] = {
                { 26.0f, fdir * 18.0f },
                { 16.0f, fdir * 35.0f },
                {  2.0f, fdir * 25.0f }
            };
            fill_and_stroke_rounded_part(r, snoutSpikes, 3, 3.8f, theme->hornFill, theme->D, 4.6f);

            const struct rr_pt ramHorns[6] = {
                { -8.0f,  fdir * 20.0f },
                { -26.0f, fdir * 48.0f },
                { -74.0f, fdir * 52.0f },
                { -90.0f, fdir * 36.0f },
                { -58.0f, fdir * 18.0f },
                { -26.0f, fdir *  8.0f }
            };
            fill_and_stroke_rounded_part(r, ramHorns, 6, 4.8f, theme->hornFill, theme->D, 4.8f);
        }
        else // Rainbow
        {
            const struct rr_pt cheekPts[3] = {
                { -12.0f, fdir * 24.0f },
                { -36.0f, fdir * 50.0f },
                { -48.0f, fdir * 22.0f }
            };
            fill_and_stroke_rounded_part(r, cheekPts, 3, 4.2f, RAINBOW_BANDS[4].fill, theme->D, 4.6f);
            draw_rounded_main_horn(r, dir, theme->hornFill, theme->D);
        }
    }

    // 2. Skull Base with Outline
    trace_skull_path(r, 5.2f);
    rr_renderer_set_fill(r, theme->D); // WHITE #FFFFFF for Rainbow Dragon
    rr_renderer_fill(r);

    trace_skull_path(r, 0.0f);
    rr_renderer_set_fill(r, theme->L);
    rr_renderer_fill(r);

    rr_renderer_save(r);
    trace_skull_path(r, 0.0f);
    rr_renderer_clip(r);
    if (theme->element == 5)
    {
        const int bands[3] = { 2, 1, 0 };
        fill_curved_rainbow_scales(r, -44.0f, 80.0f, 40.0f, bands, 3);
    }

    // Forehead details
    if (theme->element == 1) // Ice diamond
    {
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 46.0f, 0.0f);
        rr_renderer_quadratic_curve_to(r, 32.0f, -10.0f, 20.0f, 0.0f);
        rr_renderer_quadratic_curve_to(r, 32.0f,  10.0f, 46.0f, 0.0f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_fill(r);
    }
    else if (theme->element == 3 || theme->element == 5) // Star
    {
        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(r, &st);
        rr_renderer_translate(r, -16.0f, 0.0f);
        trace_star_polygon(r, 8, 11.5f, 5.2f, 0.0f);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_fill(r);
        rr_renderer_context_state_free(r, &st);
    }
    else
    {
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, -14.0f, 0.0f, 5.0f, 12.0f);
        rr_renderer_set_fill(r, theme->M);
        rr_renderer_fill(r);
    }

    // 3. Eyes & Nostrils
    for (int dir = -1; dir <= 1; dir += 2)
    {
        float fdir = (float)dir;
        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(r, &st);
        rr_renderer_scale2(r, 1.0f, fdir);

        // Fierce almond eye
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -4.0f, 24.0f);
        rr_renderer_quadratic_curve_to(r, 6.0f, 15.0f, 20.0f, 19.0f);
        rr_renderer_quadratic_curve_to(r, 10.0f, 28.0f, -4.0f, 24.0f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, theme->eyeFill);
        rr_renderer_fill(r);

        if (theme->eyePupil)
        {
            rr_renderer_begin_path(r);
            rr_renderer_arc(r, 8.0f, 20.0f, 3.2f);
            rr_renderer_set_fill(r, theme->eyePupil);
            rr_renderer_fill(r);
        }

        // Nostril
        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 58.0f, 8.5f, 4.2f, 2.3f);
        rr_renderer_set_fill(r, (theme->element == 5) ? 0xffb83b3b : theme->D);
        rr_renderer_fill(r);

        rr_renderer_context_state_free(r, &st);
    }
    rr_renderer_restore(r);

    rr_renderer_context_state_free(r, &state);
}

void rr_wyvern_dragon_draw(struct rr_renderer *renderer, uint8_t element_id, float raw_time)
{
    if (element_id < 1 || element_id > 5) element_id = 1;
    const struct dragon_theme *theme = &DRAGON_THEMES[element_id];
    float w = raw_time * 3.6f;
    float flap = 0.055f * sinf(w * 0.85f);

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 38.0f, 0.0f);

    // Layer 1: Tail
    draw_dragon_tail(renderer, theme, w);

    // Layer 2: Hind legs
    draw_dragon_hind_leg(renderer, theme,  1, w);
    draw_dragon_hind_leg(renderer, theme, -1, w);

    // Layer 3: Wyvern Wing Arms
    draw_wyvern_wing_arms(renderer, theme, flap);

    // Layer 4: Torso & Neck
    draw_dragon_body_and_neck(renderer, theme);

    // Layer 5: Head
    draw_dragon_head(renderer, theme, w);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_ice_dragon_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 75.0f, 0.0f);
    rr_wyvern_dragon_draw(renderer, 1, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_fire_dragon_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 75.0f, 0.0f);
    rr_wyvern_dragon_draw(renderer, 2, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_lightning_dragon_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 75.0f, 0.0f);
    rr_wyvern_dragon_draw(renderer, 3, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_earth_dragon_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 75.0f, 0.0f);
    rr_wyvern_dragon_draw(renderer, 4, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_rainbow_dragon_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 75.0f, 0.0f);
    rr_wyvern_dragon_draw(renderer, 5, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}

