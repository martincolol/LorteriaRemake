#include <Client/Assets/Mob/Elasmosaurus.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <string.h>

#define E_PAL_FILL   0xff5860ae
#define E_PAL_BORDER 0xff3e4485
#define E_PAL_EYE    0xffa79647
#define E_PAL_DARK   0xff474e94

// ============================================================================
// ELASMOSAURUS - TOÀN THÂN NGUYÊN KHỐI LIỀN MẠCH 100%, 4 MÁI CHÈO BƠI LƯỚT
// Thân chính (pos 3) bao gồm trọn vẹn từ mõm (x = 581) đến chóp đuôi (x = -432)
// Không cắt cổ, không cắt đuôi, loại bỏ hoàn toàn mọi vết nứt / đứt gãy hoa văn!
// 4 Mái chèo (pos 0 & pos 1) đập nhịp độc lập tạo cảm giác bơi lội thanh thoát.
// ============================================================================
#define ELASMO_FULL_MID  75.0f

static const float START[2] = {581.0f, 0.0f};

static const float SEGS[10][6] = {
    {581.0f, 10.0f,  565.0f, 17.0f,  539.0f, 18.0f}, // 1. Mõm
    {513.0f, 20.0f,  506.0f, 29.0f,  490.0f, 29.0f}, // 2. Hốc mắt & sau đầu
    {474.0f, 29.0f,  474.0f, 22.0f,  464.0f, 22.0f}, // 3. Thắt sau gáy
    {428.0f, 22.0f,  302.0f, 19.0f,  248.0f, 25.0f}, // 4. Cổ dài hình trụ thanh mảnh
    {194.0f, 31.0f,  162.0f, 43.0f,  135.0f, 55.0f}, // 5. Cổ nở vào ngực
    {105.0f, 68.0f,   95.0f, 84.0f,   55.0f, 93.0f}, // 6. Khớp vai mái chèo trước
    { 15.0f, 103.0f, -40.0f, 99.0f,  -90.0f, 93.0f}, // 7. Bụng & thân ngư lôi
    {-140.0f, 87.0f, -175.0f, 61.0f, -205.0f, 45.0f}, // 8. Khớp chậu mái chèo sau
    {-260.0f, 27.0f, -330.0f, 17.0f, -400.0f,  8.0f}, // 9. Đuôi thon gọn
    {-412.0f, 12.0f, -425.0f, 10.0f, -432.0f,  0.0f}  // 10. Chóp đuôi vuốt nhọn
};

#define HW_MIN (-440)
#define HW_MAX 600
#define HW_STEP 2
#define HW_COUNT (((HW_MAX) - (HW_MIN)) / (HW_STEP) + 1)

#define OUTLINE_STEPS 16
#define MAX_OUTLINE_PTS (1 + 10 * OUTLINE_STEPS + 10 * OUTLINE_STEPS)

static float s_outline_pts[MAX_OUTLINE_PTS][2];
static int s_outline_count = 0;
static float s_half_w[HW_COUNT];
static uint8_t s_initialized = 0;

static void add_bezier_segment(float x0, float y0, float x1, float y1,
                               float x2, float y2, float x3, float y3)
{
    for (int k = 1; k <= OUTLINE_STEPS; ++k)
    {
        float t = (float)k / (float)OUTLINE_STEPS;
        float u = 1.0f - t;
        float u2 = u * u;
        float u3 = u2 * u;
        float t2 = t * t;
        float t3 = t2 * t;

        float px = u3 * x0 + 3.0f * u2 * t * x1 + 3.0f * u * t2 * x2 + t3 * x3;
        float py = u3 * y0 + 3.0f * u2 * t * y1 + 3.0f * u * t2 * y2 + t3 * y3;

        if (s_outline_count < MAX_OUTLINE_PTS)
        {
            s_outline_pts[s_outline_count][0] = px;
            s_outline_pts[s_outline_count][1] = py;
            s_outline_count++;
        }
    }
}

static void ensure_init(void)
{
    if (s_initialized)
        return;
    s_initialized = 1;

    s_outline_count = 0;
    float px = START[0];
    float py = -START[1];
    s_outline_pts[s_outline_count][0] = px;
    s_outline_pts[s_outline_count][1] = py;
    s_outline_count++;

    // Mạn dưới (bottom curve, y < 0) từ x = 581 về x = -432 (idx 0 -> 160)
    for (int i = 0; i < 10; ++i)
    {
        float x1 = SEGS[i][0];
        float y1 = -SEGS[i][1];
        float x2 = SEGS[i][2];
        float y2 = -SEGS[i][3];
        float x3 = SEGS[i][4];
        float y3 = -SEGS[i][5];
        add_bezier_segment(px, py, x1, y1, x2, y2, x3, y3);
        px = x3;
        py = y3;
    }

    // Mạn trên (top curve, y > 0) từ x = -432 về x = 581 (idx 160 -> 320)
    for (int i = 9; i >= 0; --i)
    {
        float x1 = SEGS[i][2];
        float y1 = SEGS[i][3];
        float x2 = SEGS[i][0];
        float y2 = SEGS[i][1];
        float x3 = (i > 0) ? SEGS[i - 1][4] : START[0];
        float y3 = (i > 0) ? SEGS[i - 1][5] : START[1];
        add_bezier_segment(px, py, x1, y1, x2, y2, x3, y3);
        px = x3;
        py = y3;
    }

    // Bảng tính half_w
    memset(s_half_w, 0, sizeof(s_half_w));
    for (int i = 0; i < s_outline_count - 1; ++i)
    {
        float xa = s_outline_pts[i][0];
        float ya = s_outline_pts[i][1];
        float xb = s_outline_pts[i + 1][0];
        float yb = s_outline_pts[i + 1][1];

        int ia = (int)roundf((xa - (float)HW_MIN) / (float)HW_STEP);
        int ib = (int)roundf((xb - (float)HW_MIN) / (float)HW_STEP);

        int lo = ia < ib ? ia : ib;
        int hi = ia > ib ? ia : ib;
        if (lo < 0) lo = 0;
        if (hi >= HW_COUNT) hi = HW_COUNT - 1;

        for (int k = lo; k <= hi; ++k)
        {
            float t = (ib == ia) ? 0.0f : (float)(k - ia) / (float)(ib - ia);
            float y = fabsf(ya + (yb - ya) * t);
            if (y > s_half_w[k])
                s_half_w[k] = y;
        }
    }
}

static float halfW(float x)
{
    int k = (int)roundf((x - (float)HW_MIN) / (float)HW_STEP);
    if (k < 0) k = 0;
    if (k >= HW_COUNT) k = HW_COUNT - 1;
    return s_half_w[k];
}

static float innerW(float x)
{
    float w = halfW(x) * 0.84f - 6.0f;
    return w < 0.0f ? 0.0f : w;
}

// ============================================================================
// 1. MÁI CHÈO (FLIPPERS) - Pos 0 & Pos 1
// ============================================================================

static void frontFlipperPath(struct rr_renderer *renderer)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 14.0f, 0.0f);
    rr_renderer_bezier_curve_to(renderer, 7.0f, 66.0f, 54.0f, 64.0f, 11.0f, 161.0f);
    rr_renderer_bezier_curve_to(renderer, -15.0f, 224.0f, -85.0f, 356.0f, -58.0f, 244.0f);
    rr_renderer_bezier_curve_to(renderer, -54.0f, 167.0f, -24.0f, 96.0f, -79.0f, 26.0f);
    rr_renderer_close_path(renderer);
}

static void rearFlipperPath(struct rr_renderer *renderer)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 20.0f, 25.0f);
    rr_renderer_bezier_curve_to(renderer, 26.0f, 65.0f, 26.0f, 137.0f, 7.0f, 192.0f);
    rr_renderer_bezier_curve_to(renderer, -113.0f, 371.0f, -114.0f, 304.0f, -46.0f, 161.0f);
    rr_renderer_bezier_curve_to(renderer, -48.0f, 122.0f, -32.0f, 80.0f, -28.0f, 31.0f);
    rr_renderer_close_path(renderer);
}

void rr_elasmosaurus_front_flipper_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, E_PAL_FILL);
    rr_renderer_set_stroke(renderer, E_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    frontFlipperPath(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Gân vây
    rr_renderer_set_stroke(renderer, 0x4dffffff);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 40.0f);
    rr_renderer_quadratic_curve_to(renderer, 10.0f, 120.0f, -50.0f, 230.0f);
    rr_renderer_stroke(renderer);
}

void rr_elasmosaurus_rear_flipper_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, E_PAL_FILL);
    rr_renderer_set_stroke(renderer, E_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rearFlipperPath(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Gân vây
    rr_renderer_set_stroke(renderer, 0x4dffffff);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 40.0f);
    rr_renderer_quadratic_curve_to(renderer, 10.0f, 120.0f, -50.0f, 230.0f);
    rr_renderer_stroke(renderer);
}

// ============================================================================
// HOA VĂN VẰN LƯNG (CRESCENTS)
// ============================================================================

static void elasmo_draw_crescents_range(struct rr_renderer *renderer,
                                        float x_hi, float x_lo, float shift_x)
{
    float xc = x_hi;
    int const N = 8;
    while (xc > x_lo)
    {
        float A = innerW(xc);
        if (A < 3.0f)
            break;
        float B = A * 0.38f;
        float T_cres = A * 0.24f;
        if (T_cres < 3.0f)
            T_cres = 3.0f;

        rr_renderer_begin_path(renderer);
        for (int i = 0; i <= N; ++i)
        {
            float u = -1.0f + 2.0f * (float)i / (float)N;
            float q = 1.0f - u * u;
            float px = xc + B * q + shift_x;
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
            float px = xc + B * q - T_cres * q + shift_x;
            float py = u * A;
            rr_renderer_line_to(renderer, px, py);
        }
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);

        xc -= T_cres * 2.2f + 8.0f;
    }
}

// ============================================================================
// 2. THÂN NGUYÊN KHỐI HOÀN HẢO (FULL BODY) - Pos 3 (Tâm tại x = +75)
// Bao gồm Đầu, Hốc mắt, Cổ dài, Ngực, Bụng và Đuôi thuôn vút hoàn hảo!
// 100% Liền mạch, không một vết cắt, không tì vết!
// ============================================================================

static void elasmo_full_body_path(struct rr_renderer *renderer)
{
    float shift = -ELASMO_FULL_MID; // -75.0f

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, START[0] + shift, -START[1]);

    // Mạn dưới (y < 0) từ mũi về chóp đuôi: SEGS 0..9
    for (int i = 0; i < 10; ++i)
    {
        rr_renderer_bezier_curve_to(renderer,
                                    SEGS[i][0] + shift, -SEGS[i][1],
                                    SEGS[i][2] + shift, -SEGS[i][3],
                                    SEGS[i][4] + shift, -SEGS[i][5]);
    }

    // Mạn trên (y > 0) từ chóp đuôi về lại mũi: SEGS 9..0
    for (int i = 9; i >= 0; --i)
    {
        float p4 = (i > 0) ? SEGS[i - 1][4] : START[0];
        float p5 = (i > 0) ? SEGS[i - 1][5] : START[1];
        rr_renderer_bezier_curve_to(renderer,
                                    SEGS[i][2] + shift, SEGS[i][3],
                                    SEGS[i][0] + shift, SEGS[i][1],
                                    p4 + shift, p5);
    }

    rr_renderer_close_path(renderer);
}

void rr_elasmosaurus_body_draw(struct rr_renderer *renderer)
{
    ensure_init();

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Thân chính nguyên khối hoàn chỉnh (Fill)
    rr_renderer_set_fill(renderer, E_PAL_FILL);
    elasmo_full_body_path(renderer);
    rr_renderer_fill(renderer);

    // 2. Vằn thân chạy dọc toàn thân từ cổ tới đuôi (Pattern)
    rr_renderer_save(renderer);
    elasmo_full_body_path(renderer);
    rr_renderer_clip(renderer);

    rr_renderer_set_fill(renderer, E_PAL_DARK);
    elasmo_draw_crescents_range(renderer, 460.0f, -415.0f, -ELASMO_FULL_MID);

    rr_renderer_set_stroke(renderer, E_PAL_FILL);
    rr_renderer_set_line_width(renderer, 20.0f);
    rr_renderer_set_line_join(renderer, 1);
    elasmo_full_body_path(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_restore(renderer);

    // 3. Viền ngoài toàn thân sắc nét 9.5px
    rr_renderer_set_stroke(renderer, E_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 9.5f);
    elasmo_full_body_path(renderer);
    rr_renderer_stroke(renderer);

    // 4. Mắt vàng Florr.io uy lực (Local x = 513 - 75 = 438, y = ±11)
    rr_renderer_set_fill(renderer, E_PAL_EYE);
    rr_renderer_set_stroke(renderer, E_PAL_BORDER);
    rr_renderer_set_line_width(renderer, 3.6f);

    float eye_local_x = 513.0f - ELASMO_FULL_MID;
    float eye_local_y = 11.0f;
    for (int d = -1; d <= 1; d += 2)
    {
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, eye_local_x, (float)d * eye_local_y);
        rr_renderer_rotate(renderer, -(float)d * 0.16f);
        rr_renderer_begin_path(renderer);
        rr_renderer_ellipse(renderer, 0.0f, 0.0f, 10.4f, 5.85f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }
}

// Dummy functions cho tail và neck để duy trì tương thích header
void rr_elasmosaurus_tail_draw(struct rr_renderer *renderer)
{
    (void)renderer;
}

void rr_elasmosaurus_neck_draw(struct rr_renderer *renderer)
{
    (void)renderer;
}

// ============================================================================
// COMPOSITE FUNCTIONS
// ============================================================================

void rr_elasmosaurus_body_draw_animated(struct rr_renderer *renderer, float raw_time)
{
    (void)raw_time;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, ELASMO_FULL_MID, 0.0f);
    rr_elasmosaurus_body_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_elasmosaurus_draw(struct rr_renderer *renderer, float raw_time)
{
    struct rr_renderer_context_state state;
    float w = raw_time * 2.4f;
    float flapF = 0.22f * sinf(w);
    float flapR = 0.18f * sinf(w - 1.3f);

    // 1. Mái chèo sau (pos 1)
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -79.0f, -14.0f);
    rr_renderer_scale2(renderer, 0.71f, -0.71f);
    rr_renderer_rotate(renderer, -0.401f - flapR);
    rr_elasmosaurus_rear_flipper_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, -79.0f, 14.0f);
    rr_renderer_scale2(renderer, 0.71f, 0.71f);
    rr_renderer_rotate(renderer, 0.401f + flapR);
    rr_elasmosaurus_rear_flipper_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // 2. Mái chèo trước (pos 0)
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 73.0f, -34.0f);
    rr_renderer_scale2(renderer, 0.84f, -0.84f);
    rr_renderer_rotate(renderer, -0.337f - flapF);
    rr_elasmosaurus_front_flipper_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 73.0f, 34.0f);
    rr_renderer_scale2(renderer, 0.84f, 0.84f);
    rr_renderer_rotate(renderer, 0.337f + flapF);
    rr_elasmosaurus_front_flipper_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);

    // 3. Thân nguyên khối trọn vẹn (pos 3) vẽ đè lên gốc 4 mái chèo
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, ELASMO_FULL_MID, 0.0f);
    rr_elasmosaurus_body_draw(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

void rr_elasmosaurus_static_draw(struct rr_renderer *renderer)
{
    rr_elasmosaurus_draw(renderer, 0.0f);
}
