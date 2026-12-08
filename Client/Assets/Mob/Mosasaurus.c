#include <Client/Assets/Mob/Mosasaurus.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define MOSA_PAL_FILL     0xff2e6db4
#define MOSA_PAL_BORDER   0xff204e84
#define MOSA_PAL_FLIP     0xff4388d2
#define MOSA_PAL_FLIP_RIB 0x52ffffff
#define MOSA_PAL_BAND     0xff235691
#define MOSA_PAL_MARK     0xff183e6b
#define MOSA_PAL_LIP      0x99183e6b

// ============================================================================
// MOSASAURUS - TOÀN THÂN NGUYÊN KHỐI LIỀN MẠCH 100%, 4 MÁI CHÈO BƠI LƯỚT
// Thân chính (pos 3) bao gồm trọn vẹn từ chóp mõm (x = 480) đến chóp đuôi (x = -700)
// Tâm toàn thân đặt tại x = -110 (MOSA_FULL_MID), tọa độ cục bộ đối xứng [-590, +590]
// Không cắt khớp đuôi, không cắt gáy, hoa văn sống lưng và đốm tròn chạy liền 100%!
// 4 Mái chèo (pos 0 & pos 1) đập nhịp độc lập mô phỏng động tác bơi uyển chuyển.
// ============================================================================
#define MOSA_FULL_MID     -110.0f
#define MOSA_TAIL_PIVOT_X -240.0f
#define MOSA_HIP_R          74.0f

static const float START[2] = {480.0f, 0.0f};
static const float SEGS[8][6] = {
    {480.0f, 12.0f,  474.0f, 22.0f,  452.0f, 26.0f}, // 1. Chóp mõm bo tròn
    {430.0f, 29.0f,  405.0f, 32.0f,  380.0f, 36.0f}, // 2. Mõm dài, dẹt
    {350.0f, 41.0f,  322.0f, 52.0f,  296.0f, 62.0f}, // 3. Hàm trên loe hốc mắt
    {278.0f, 67.0f,  262.0f, 72.0f,  244.0f, 70.0f}, // 4. Khớp hàm nở rộng
    {234.0f, 69.0f,  226.0f, 64.0f,  215.0f, 64.0f}, // 5. Thắt gáy
    {195.0f, 76.0f,  160.0f, 96.0f,  110.0f, 108.0f},// 6. Cổ nở vào vai
    { 50.0f, 118.0f, -20.0f, 118.0f, -90.0f, 112.0f},// 7. Thân ngực ngư lôi
    {-140.0f, 104.0f,-190.0f, 90.0f, -240.0f, 74.0f} // 8. Hông thuôn vào khớp chậu
};

static float s_body_hw_pts[64][2];
static int s_body_hw_count = 0;

static float s_lip_pts[128][2];
static int s_lip_count = 0;
static int s_mosa_inited = 0;

#define TAIL_M 64

struct tail_point {
    float x, y, nx, ny, w;
};
static struct tail_point s_tail[TAIL_M + 1];
static float s_tail_L = 0.0f;

static void ensure_mosa_init(void)
{
    if (s_mosa_inited)
        return;
    s_mosa_inited = 1;

    // 1. Tính toán bảng nửa bề rộng thân s_body_hw_pts từ x=215 về x=-240
    float px = SEGS[4][4];
    float py = SEGS[4][5];
    int hw_idx = 0;
    for (int i = 5; i <= 7; ++i)
    {
        float s0 = SEGS[i][0], s1 = SEGS[i][1];
        float s2 = SEGS[i][2], s3 = SEGS[i][3];
        float s4 = SEGS[i][4], s5 = SEGS[i][5];

        for (int k = 0; k <= 20; ++k)
        {
            if (i > 5 && k == 0)
                continue;
            float t = (float)k / 20.0f;
            float u = 1.0f - t;
            float x = u*u*u*px + 3.0f*u*u*t*s0 + 3.0f*u*t*t*s2 + t*t*t*s4;
            float y = u*u*u*py + 3.0f*u*u*t*s1 + 3.0f*u*t*t*s3 + t*t*t*s5;
            if (hw_idx < 64)
            {
                s_body_hw_pts[hw_idx][0] = x;
                s_body_hw_pts[hw_idx][1] = y;
                hw_idx++;
            }
        }
        px = s4;
        py = s5;
    }
    s_body_hw_count = hw_idx;

    // 2. Tính toán đường môi mép hàm
    px = START[0];
    py = START[1];
    s_lip_count = 0;
    for (int i = 0; i < 5; ++i)
    {
        float s0 = SEGS[i][0], s1 = SEGS[i][1];
        float s2 = SEGS[i][2], s3 = SEGS[i][3];
        float s4 = SEGS[i][4], s5 = SEGS[i][5];

        for (int k = 0; k <= 30; ++k)
        {
            if (i > 0 && k == 0)
                continue;
            float t = (float)k / 30.0f;
            float u = 1.0f - t;
            float x = u*u*u*px + 3.0f*u*u*t*s0 + 3.0f*u*t*t*s2 + t*t*t*s4;
            float y = u*u*u*py + 3.0f*u*u*t*s1 + 3.0f*u*t*t*s3 + t*t*t*s5;

            float dx = 3.0f*u*u*(s0 - px) + 6.0f*u*t*(s2 - s0) + 3.0f*t*t*(s4 - s2);
            float dy = 3.0f*u*u*(s1 - py) + 6.0f*u*t*(s3 - s1) + 3.0f*t*t*(s5 - s3);
            float m = sqrtf(dx*dx + dy*dy);
            if (m < 0.0001f) m = 1.0f;
            dx /= m;
            dy /= m;
            float nx = dy;
            float ny = -dx;

            if (x >= 275.0f && s_lip_count < 128)
            {
                s_lip_pts[s_lip_count][0] = x - nx * 10.0f;
                s_lip_pts[s_lip_count][1] = y - ny * 10.0f;
                s_lip_count++;
            }
        }
        px = s4;
        py = s5;
    }

    // 3. Tính toán biên dạng đuôi từ x = -240 về x = -700 (chiều dài L = 460)
    float total_L = 460.0f;
    s_tail_L = total_L;
    float A = 0.5f * total_L;
    float W0 = MOSA_HIP_R; // 74.0f
    float WN = 32.0f;
    float S0 = -0.28f;
    float S1 = -0.14f;

    for (int j = 0; j <= TAIL_M; ++j)
    {
        float a = total_L * (float)j / (float)TAIL_M;
        float x = MOSA_TAIL_PIVOT_X - a;
        float y = 0.0f;
        float nx = 0.0f;
        float ny = -1.0f;

        float wid;
        if (a <= A)
        {
            float ua = a / A;
            float h00 = 2.0f*ua*ua*ua - 3.0f*ua*ua + 1.0f;
            float h10 = ua*ua*ua - 2.0f*ua*ua + ua;
            float h01 = -2.0f*ua*ua*ua + 3.0f*ua*ua;
            float h11 = ua*ua*ua - ua*ua;
            wid = W0 * h00 + S0 * A * h10 + WN * h01 + S1 * A * h11;
        }
        else
        {
            float ua = (a - A) / (total_L - A);
            if (ua > 1.0f) ua = 1.0f;
            float arg = (float)M_PI * (1.0f - powf(1.0f - ua, 1.5f));
            float s = sinf(arg);
            wid = WN * (1.0f - ua) + 22.0f * s * s;
        }
        if (j == TAIL_M)
            wid = 0.0f;

        s_tail[j].x = x;
        s_tail[j].y = y;
        s_tail[j].nx = nx;
        s_tail[j].ny = ny;
        s_tail[j].w = wid;
    }
}

static float get_body_hw(float x)
{
    if (s_body_hw_count <= 0) return 60.0f;
    for (int i = 1; i < s_body_hw_count; ++i)
    {
        if (s_body_hw_pts[i][0] <= x)
        {
            float ax = s_body_hw_pts[i - 1][0];
            float ay = s_body_hw_pts[i - 1][1];
            float bx = s_body_hw_pts[i][0];
            float by = s_body_hw_pts[i][1];
            float dx = ax - bx;
            if (fabsf(dx) < 0.0001f) return ay;
            return ay + (by - ay) * ((ax - x) / dx);
        }
    }
    return s_body_hw_pts[s_body_hw_count - 1][1];
}

static void tail_at(float a, float *out_x, float *out_y, float *out_nx, float *out_ny, float *out_w)
{
    if (a < 0.0f) a = 0.0f;
    if (a > s_tail_L) a = s_tail_L;
    float q = (s_tail_L > 0.001f) ? (a / s_tail_L * (float)TAIL_M) : 0.0f;
    int i = (int)q;
    if (i >= TAIL_M) i = TAIL_M - 1;
    float f = q - (float)i;
    *out_x = s_tail[i].x + (s_tail[i + 1].x - s_tail[i].x) * f;
    *out_y = s_tail[i].y + (s_tail[i + 1].y - s_tail[i].y) * f;
    *out_nx = s_tail[i].nx + (s_tail[i + 1].nx - s_tail[i].nx) * f;
    *out_ny = s_tail[i].ny + (s_tail[i + 1].ny - s_tail[i].ny) * f;
    *out_w = s_tail[i].w + (s_tail[i + 1].w - s_tail[i].w) * f;
}

#define D_BODY 445.0f

static void spine_at(float d, float *out_x, float *out_y, float *out_nx, float *out_ny, float *out_w)
{
    if (d <= D_BODY)
    {
        float x = 205.0f - d;
        *out_x = x;
        *out_y = 0.0f;
        *out_nx = 0.0f;
        *out_ny = -1.0f;
        *out_w = get_body_hw(x);
    }
    else
    {
        tail_at(d - D_BODY, out_x, out_y, out_nx, out_ny, out_w);
    }
}

// ============================================================================
// 1. MÁI CHÈO (FLIPPERS) - Pos 0 & Pos 1
// ============================================================================

static void draw_front_flipper_path(struct rr_renderer *renderer)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 14.0f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 26.0f, 35.0f, 34.0f, 85.0f, 28.0f, 130.0f);
    rr_renderer_bezier_curve_to(renderer, 24.0f, 160.0f, 8.0f, 185.0f, -10.0f, 196.0f);
    rr_renderer_bezier_curve_to(renderer, -26.0f, 170.0f, -36.0f, 130.0f, -34.0f, 90.0f);
    rr_renderer_bezier_curve_to(renderer, -32.0f, 55.0f, -22.0f, 22.0f, -14.0f, 0.0f);
    rr_renderer_close_path(renderer);
}

static void draw_rear_flipper_path(struct rr_renderer *renderer)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 12.0f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 22.0f, 30.0f, 32.0f, 70.0f, 28.0f, 105.0f);
    rr_renderer_bezier_curve_to(renderer, 26.0f, 128.0f, 10.0f, 144.0f, -8.0f, 146.0f);
    rr_renderer_bezier_curve_to(renderer, -26.0f, 138.0f, -32.0f, 100.0f, -28.0f, 66.0f);
    rr_renderer_bezier_curve_to(renderer, -25.0f, 38.0f, -16.0f, 16.0f, -12.0f, 0.0f);
    rr_renderer_close_path(renderer);
}

static void draw_flipper_ribs(struct rr_renderer *renderer, int is_front, float fs)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_stroke(renderer, MOSA_PAL_FLIP_RIB);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_width(renderer, 2.4f / fs);

    if (is_front)
    {
        float sx[5] = { 8.0f, 4.0f, 0.0f, -4.0f, -8.0f };
        float ex[5] = { 18.0f, 10.0f, -5.0f, -17.0f, -26.0f };
        float ey[5] = { 150.0f, 168.0f, 181.0f, 164.0f, 125.0f };
        for (int i = 0; i < 5; ++i)
        {
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, sx[i], 14.0f);
            rr_renderer_quadratic_curve_to(renderer, sx[i] + (ex[i] - sx[i]) * 0.2f, ey[i] * 0.55f, ex[i], ey[i]);
            rr_renderer_stroke(renderer);
        }
    }
    else
    {
        float sx[4] = { 6.0f, 2.0f, -2.0f, -6.0f };
        float ex[4] = { 19.0f, 9.0f, -6.0f, -18.0f };
        float ey[4] = { 105.0f, 128.0f, 136.0f, 112.0f };
        for (int i = 0; i < 4; ++i)
        {
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, sx[i], 14.0f);
            rr_renderer_quadratic_curve_to(renderer, sx[i] + (ex[i] - sx[i]) * 0.2f, ey[i] * 0.55f, ex[i], ey[i]);
            rr_renderer_stroke(renderer);
        }
    }
    rr_renderer_context_state_free(renderer, &state);
}

void rr_mosasaurus_front_flipper_draw(struct rr_renderer *renderer)
{
    float fs = 1.30f;
    rr_renderer_set_fill(renderer, MOSA_PAL_FLIP);
    rr_renderer_set_stroke(renderer, MOSA_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f / fs);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    draw_front_flipper_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    draw_flipper_ribs(renderer, 1, fs);
}

void rr_mosasaurus_rear_flipper_draw(struct rr_renderer *renderer)
{
    float fs = 1.12f;
    rr_renderer_set_fill(renderer, MOSA_PAL_FLIP);
    rr_renderer_set_stroke(renderer, MOSA_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f / fs);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    draw_rear_flipper_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    draw_flipper_ribs(renderer, 0, fs);
}

// ============================================================================
// 2. VÂY ĐUÔI CÁ MẬP (CAUDAL FIN TRIANGLES)
// ============================================================================

static void draw_mosa_tail_triangles_shifted(struct rr_renderer *renderer)
{
    float L = s_tail_L;
    float a1 = 0.54f * L;
    float a3 = 0.74f * L;
    float aTip = 0.78f * L;
    float height = 62.0f;
    float shift = -MOSA_FULL_MID; // +110.0f

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_fill(renderer, MOSA_PAL_FLIP);
    rr_renderer_set_stroke(renderer, MOSA_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_set_line_join(renderer, 1);

    for (int d = -1; d <= 1; d += 2)
    {
        float side = (float)d;
        float b1x, b1y, b1nx, b1ny, b1w;
        tail_at(a1, &b1x, &b1y, &b1nx, &b1ny, &b1w);
        float p1x = b1x + shift;
        float p1y = side * (b1w - 6.0f);

        float b3x, b3y, b3nx, b3ny, b3w;
        tail_at(a3, &b3x, &b3y, &b3nx, &b3ny, &b3w);
        float p2x = b3x + shift;
        float p2y = side * (b3w - 6.0f);

        float tipx, tipy, tipnx, tipny, tipw;
        tail_at(aTip, &tipx, &tipy, &tipnx, &tipny, &tipw);
        float pTipx = tipx + shift;
        float pTipy = side * (tipw + height);

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, p1x, p1y);
        rr_renderer_line_to(renderer, pTipx, pTipy);
        rr_renderer_line_to(renderer, p2x, p2y);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);
    }

    rr_renderer_context_state_free(renderer, &state);
}

// ============================================================================
// 3. THÂN CHÍNH TOÀN PHẦN NGUYÊN KHỐI 100% (FULL SEAMLESS BODY)
// Trải dài từ chóp mõm x = 480 đến chóp đuôi x = -700, tâm tại x = -110 (MOSA_FULL_MID)
// ============================================================================

static void draw_mosa_full_body_path(struct rr_renderer *renderer)
{
    float shift = -MOSA_FULL_MID; // +110.0f

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, START[0] + shift, -START[1]);

    // 1. Mạn trên từ chóp mõm x = 480 về khớp chậu x = -240 (Bezier SEGS 0..7)
    for (int i = 0; i < 8; ++i)
    {
        rr_renderer_bezier_curve_to(renderer, SEGS[i][0] + shift, -SEGS[i][1],
                                    SEGS[i][2] + shift, -SEGS[i][3],
                                    SEGS[i][4] + shift, -SEGS[i][5]);
    }

    // 2. Mạn trên từ khớp chậu x = -240 về chóp đuôi x = -700 (s_tail)
    for (int j = 1; j <= TAIL_M; ++j)
    {
        float px = s_tail[j].x + shift;
        float py = -s_tail[j].w;
        rr_renderer_line_to(renderer, px, py);
    }

    // 3. Mạn dưới từ chóp đuôi x = -700 quay về khớp chậu x = -240 (s_tail đảo ngược)
    for (int j = TAIL_M; j >= 0; --j)
    {
        float px = s_tail[j].x + shift;
        float py = s_tail[j].w;
        rr_renderer_line_to(renderer, px, py);
    }

    // 4. Mạn dưới từ khớp chậu x = -240 quay về chóp mõm x = 480 (Bezier SEGS đảo ngược)
    for (int i = 7; i >= 0; --i)
    {
        float px0 = (i == 0) ? START[0] : SEGS[i - 1][4];
        float py0 = (i == 0) ? START[1] : SEGS[i - 1][5];
        rr_renderer_bezier_curve_to(renderer, SEGS[i][2] + shift, SEGS[i][3],
                                    SEGS[i][0] + shift, SEGS[i][1],
                                    px0 + shift, py0);
    }

    rr_renderer_close_path(renderer);
}

// Hoa văn sống lưng toàn thân: Dải lượn sóng và đốm tròn chạy liên tục không ngắt quãng
static void draw_mosa_full_dorsal_pattern(struct rr_renderer *renderer)
{
    float D_START = 0.0f;
    float D_END = D_BODY + s_tail_L * 0.92f;
    float step = 4.0f;
    float shift = -MOSA_FULL_MID; // +110.0f

    rr_renderer_set_fill(renderer, MOSA_PAL_BAND);
    rr_renderer_begin_path(renderer);

    int first = 1;
    for (float d = D_START; d <= D_END; d += step)
    {
        float sp_x, sp_y, sp_nx, sp_ny, sp_w;
        spine_at(d, &sp_x, &sp_y, &sp_nx, &sp_ny, &sp_w);
        float head = d / 45.0f;
        if (head > 1.0f) head = 1.0f;
        if (head < 0.0f) head = 0.0f;

        float tail = (D_END - d) / 55.0f;
        if (tail > 1.0f) tail = 1.0f;
        if (tail < 0.0f) tail = 0.0f;

        float wave = sinf(d * (float)M_PI * 2.0f / 46.0f);
        float h = sp_w * 0.5f * sqrtf(head * tail) * (1.0f + 0.14f * wave);

        float px = sp_x + shift;
        float py = -h;
        if (first)
        {
            rr_renderer_move_to(renderer, px, py);
            first = 0;
        }
        else
        {
            rr_renderer_line_to(renderer, px, py);
        }
    }

    float last_d = floorf(D_END / step) * step;
    for (float d = last_d; d >= D_START; d -= step)
    {
        float sp_x, sp_y, sp_nx, sp_ny, sp_w;
        spine_at(d, &sp_x, &sp_y, &sp_nx, &sp_ny, &sp_w);
        float head = d / 45.0f;
        if (head > 1.0f) head = 1.0f;
        if (head < 0.0f) head = 0.0f;

        float tail = (D_END - d) / 55.0f;
        if (tail > 1.0f) tail = 1.0f;
        if (tail < 0.0f) tail = 0.0f;

        float wave = sinf(d * (float)M_PI * 2.0f / 46.0f);
        float h = sp_w * 0.5f * sqrtf(head * tail) * (1.0f + 0.14f * wave);

        float px = sp_x + shift;
        float py = h;
        rr_renderer_line_to(renderer, px, py);
    }
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Đốm tròn sẫm màu chạy dọc toàn bộ sống lưng từ cổ tới đuôi
    rr_renderer_set_fill(renderer, MOSA_PAL_MARK);
    float d = 30.0f;
    while (d < D_END - 40.0f)
    {
        float sp_x, sp_y, sp_nx, sp_ny, sp_w;
        spine_at(d, &sp_x, &sp_y, &sp_nx, &sp_ny, &sp_w);
        float head = d / 45.0f;
        if (head > 1.0f) head = 1.0f;
        if (head < 0.0f) head = 0.0f;
        float tail = (D_END - d) / 55.0f;
        if (tail > 1.0f) tail = 1.0f;
        if (tail < 0.0f) tail = 0.0f;

        float wave = sinf(d * (float)M_PI * 2.0f / 46.0f);
        float h = sp_w * 0.5f * sqrtf(head * tail) * (1.0f + 0.14f * wave);

        float r = h * 0.18f;
        if (r < 2.0f) r = 2.0f;
        if (r > 10.0f) r = 10.0f;

        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, sp_x + shift, 0.0f, r);
        rr_renderer_fill(renderer);

        d += r * 3.2f;
    }
}

static void draw_mosa_face_shifted(struct rr_renderer *renderer)
{
    float shift = -MOSA_FULL_MID; // +110.0f
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // 1. Hai lỗ mũi nhỏ (Local x = 420 + 110 = 530)
    rr_renderer_set_fill(renderer, MOSA_PAL_MARK);
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 420.0f + shift, dir * 10.0f, 4.6f, 2.5f);
        rr_renderer_fill(renderer);
    }

    // 2. Đôi mắt Florr.io sắc lẹm, uy lực (Local x = 330 + 110 = 440)
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        struct rr_renderer_context_state s;
        rr_renderer_context_state_init(renderer, &s);

        float m0 = renderer->state.transform_matrix[0];
        float m1 = renderer->state.transform_matrix[1];
        float m3 = renderer->state.transform_matrix[3];
        float m4 = renderer->state.transform_matrix[4];
        float m2 = renderer->state.transform_matrix[2];
        float m5 = renderer->state.transform_matrix[5];

        float eye_rot = -dir * 0.28f;
        float ce = cosf(eye_rot);
        float se = sinf(eye_rot);
        float es = 1.75f;

        float l0 = es * ce;
        float l1 = es * se;
        float l3 = -es * se;
        float l4 = es * ce;
        float l2 = 330.0f + shift;
        float l5 = dir * 27.0f;

        renderer->state.transform_matrix[0] = m0 * l0 + m3 * l1;
        renderer->state.transform_matrix[1] = m1 * l0 + m4 * l1;
        renderer->state.transform_matrix[3] = m0 * l3 + m3 * l4;
        renderer->state.transform_matrix[4] = m1 * l3 + m4 * l4;
        renderer->state.transform_matrix[2] = m0 * l2 + m3 * l5 + m2;
        renderer->state.transform_matrix[5] = m1 * l2 + m4 * l5 + m5;
        rr_renderer_update_transform(renderer);

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -14.0f, 0.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, dir * 16.0f, 14.0f, 0.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, dir * 5.0f, -14.0f, 0.0f);
        rr_renderer_fill(renderer);

        rr_renderer_context_state_free(renderer, &s);
    }

    // 3. Đường khép mép môi quanh mõm
    if (s_lip_count > 0)
    {
        rr_renderer_set_stroke(renderer, MOSA_PAL_LIP);
        rr_renderer_set_line_width(renderer, 3.0f);
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_set_line_join(renderer, 1);
        rr_renderer_begin_path(renderer);
        for (int i = s_lip_count - 1; i >= 0; --i)
        {
            if (i == s_lip_count - 1)
                rr_renderer_move_to(renderer, s_lip_pts[i][0] + shift, s_lip_pts[i][1]);
            else
                rr_renderer_line_to(renderer, s_lip_pts[i][0] + shift, s_lip_pts[i][1]);
        }
        for (int i = 0; i < s_lip_count; ++i)
        {
            rr_renderer_line_to(renderer, s_lip_pts[i][0] + shift, -s_lip_pts[i][1]);
        }
        rr_renderer_stroke(renderer);
    }

    rr_renderer_context_state_free(renderer, &state);
}

void rr_mosasaurus_body_draw(struct rr_renderer *renderer)
{
    ensure_mosa_init();

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Vây đuôi cá mập lót dưới thân đuôi
    draw_mosa_tail_triangles_shifted(renderer);

    // 2. Thân chính nguyên khối hoàn chỉnh (Fill)
    rr_renderer_set_fill(renderer, MOSA_PAL_FILL);
    draw_mosa_full_body_path(renderer);
    rr_renderer_fill(renderer);

    // 3. Hoa văn sống lưng toàn thân chạy liền mạch từ gáy tới đuôi (Pattern)
    draw_mosa_full_dorsal_pattern(renderer);

    // 4. Mắt, lỗ mũi, mép môi
    draw_mosa_face_shifted(renderer);

    // 5. Viền ngoài toàn thân sắc nét 9.5px khép kín 100%
    rr_renderer_set_stroke(renderer, MOSA_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.5f);
    draw_mosa_full_body_path(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &state);
}

// Dummy function cho tail để duy trì tương thích link
void rr_mosasaurus_tail_draw(struct rr_renderer *renderer)
{
    (void)renderer;
}

// ============================================================================
// COMPOSITE FUNCTIONS
// ============================================================================

void rr_mosasaurus_body_draw_animated(struct rr_renderer *renderer, float raw_time)
{
    (void)raw_time;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 20.0f + MOSA_FULL_MID, 0.0f);
    rr_mosasaurus_body_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_mosasaurus_draw(struct rr_renderer *renderer, float raw_time)
{
    ensure_mosa_init();

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    float flapF = 0.24f * sinf(raw_time * 2.4f);
    float flapR = 0.20f * sinf(raw_time * 2.4f - 1.3f);

    // 1. 4 Mái chèo (flippers)
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        // Front flipper (pos 0)
        struct rr_renderer_context_state s;
        rr_renderer_context_state_init(renderer, &s);
        rr_renderer_translate(renderer, 20.0f + 95.0f, dir * 62.0f);
        rr_renderer_scale2(renderer, 1.30f, dir * 1.30f);
        rr_renderer_rotate(renderer, 0.78f + flapF);
        rr_mosasaurus_front_flipper_draw(renderer);
        rr_renderer_context_state_free(renderer, &s);

        // Rear flipper (pos 1)
        struct rr_renderer_context_state s2;
        rr_renderer_context_state_init(renderer, &s2);
        rr_renderer_translate(renderer, 20.0f - 195.0f, dir * 50.0f);
        rr_renderer_scale2(renderer, 1.12f, dir * 1.12f);
        rr_renderer_rotate(renderer, 0.70f + flapR);
        rr_mosasaurus_rear_flipper_draw(renderer);
        rr_renderer_context_state_free(renderer, &s2);
    }

    // 2. Thân chính nguyên khối hoàn chỉnh (pos 3) vẽ đè lên gốc 4 mái chèo
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 20.0f + MOSA_FULL_MID, 0.0f);
    rr_mosasaurus_body_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_mosasaurus_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 0.25f);
    rr_mosasaurus_draw(renderer, 0.0f);
    rr_renderer_context_state_free(renderer, &state);
}
