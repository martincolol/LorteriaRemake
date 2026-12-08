// Beetle — Mummy skin.
// Port tu ban thu nghiem canvas (mummy_beetle.html) sang rr_renderer that,
// doi chieu quy uoc voi RenderMobs.c cua ban (da doc het 1311 dong).
//
// 3 CHO SUA SO VOI BAN CANVAS — quan trong, doc truoc khi dung:
//
//   1) rr_renderer o day KHONG co ham clip(). Grep toan bo RenderMobs.c
//      khong thay dau vet nao. Ban canvas dung ctx.clip() de cat dai bang
//      theo bien mai -> minh phai tu cat polygon bang Sutherland-Hodgman
//      (rr_mummy_clip_polygon) truoc khi fill(), khong dua vao context clip.
//
//   2) Toan bo RenderMobs.c (1311 dong) chi tung dung
//      set_line_cap/set_line_join = 1 (round) — khong co bang chung ham
//      nay ho tro cap='square' hay join='miter' nhu ban canvas dung cho
//      vien dai bang. De an toan, dai bang o day KHONG dung stroke() nua,
//      ma tu build polygon roi fill() thang — chi can move_to/line_to/fill,
//      chac chan renderer nao cung co (ban goc dung y het cho cang/mai).
//
//   3) Ham ve mob trong file nay duoc goi LIVE moi frame cho than mummy
//      (xem case rr_mob_id_beetle_mummy/king trong RenderMobs.c), KHONG
//      bake sprite. Ban canvas seed RNG theo Date.now() (random moi lan
//      load trang) — o day seed truyen vao theo TUNG CON (hash(entity)),
//      nen moi con băng gac layout khac nhau. Mulberry32 + tham so sinh
//      dai bang giong het ban canvas; seed=11 la layout da kiem thu (bang
//      bat cheo kieu "X", thay ro mang xanh + 2 cham cu).
//
// Mau lay dung tu ban canvas moi nhat (khong tinh shade*0.8 nua vi ban da
// chinh tay, ty le khong con dung 0.8 deu):
//   CLAW_COLOR #2b2b2b, BASE_COLOR #7c9a52, DARK_COLOR #4f6b34,
//   STRAP_COLOR #e6dba1, STRAP_EDGE #b6ae81

#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>

static uint32_t const RR_MUMMY_CLAW  = 0xff2b2b2b;
static uint32_t const RR_MUMMY_BASE  = 0xff7c9a52;
static uint32_t const RR_MUMMY_DARK  = 0xff4f6b34;
static uint32_t const RR_MUMMY_STRAP = 0xffe6dba1;
static uint32_t const RR_MUMMY_EDGE  = 0xffb6ae81;

// ---- cang: y het toa do rr_beetle_pincer1/2_draw goc, chi doi mau ----

void rr_beetle_mummy_pincer1_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, RR_MUMMY_CLAW);
    rr_renderer_set_stroke(renderer, RR_MUMMY_CLAW);
    rr_renderer_set_line_width(renderer, 7);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -10, 15);
    rr_renderer_quadratic_curve_to(renderer, 15, 30, 35, 15);
    rr_renderer_quadratic_curve_to(renderer, 15, 20, -10, 5);
    rr_renderer_line_to(renderer, -10, 15);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

void rr_beetle_mummy_pincer2_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, RR_MUMMY_CLAW);
    rr_renderer_set_stroke(renderer, RR_MUMMY_CLAW);
    rr_renderer_set_line_width(renderer, 7);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -10, -15);
    rr_renderer_quadratic_curve_to(renderer, 15, -30, 35, -15);
    rr_renderer_quadratic_curve_to(renderer, 15, -20, -10, -5);
    rr_renderer_line_to(renderer, -10, -15);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

// ---- mulberry32 PRNG — y het thuat toan ban canvas dung ----

static uint32_t rr_mummy_rng_state;

static uint32_t rr_mummy_rng_next_u32(void)
{
    rr_mummy_rng_state += 0x6D2B79F5u;
    uint32_t s = rr_mummy_rng_state;
    uint32_t t1 = (s ^ (s >> 15)) * (s | 1u);
    uint32_t t2 = (t1 ^ (t1 >> 7)) * (t1 | 61u);
    uint32_t t4 = (t1 + t2) ^ t1;
    return t4 ^ (t4 >> 14);
}

static float rr_mummy_rng_next(void)
{
    return (float)rr_mummy_rng_next_u32() / 4294967296.0f;
}

static float rr_mummy_rng_range(float lo, float hi)
{
    return lo + rr_mummy_rng_next() * (hi - lo);
}

// ---- sinh 6 dai bang doc lap — y het genStrapsIndependent ban canvas ----

typedef struct
{
    float cx, cy, angle_deg, width;
} rr_mummy_strap_t;

#define RR_MUMMY_STRAP_COUNT 6

// Seed truyen vao theo TUNG CON mob (seed = hash(entity) ben RenderMob.c),
// vi than mummy/king gio ve LIVE moi frame chu khong bake 1 sprite co dinh
// — moi con băng gac layout khac nhau, khong con giong het nhau nhu truoc.
static void rr_mummy_gen_straps(rr_mummy_strap_t *out, uint32_t seed)
{
    rr_mummy_rng_state = seed;
    float const margin_a = 43.5f * 0.65f;
    float const margin_b = 33.5f * 0.65f;
    for (int i = 0; i < RR_MUMMY_STRAP_COUNT; ++i)
    {
        float cx, cy;
        int attempts = 0;
        do
        {
            cx = rr_mummy_rng_range(-margin_a, margin_a);
            cy = rr_mummy_rng_range(-margin_b, margin_b);
            ++attempts;
        } while ((cx * cx) / (margin_a * margin_a) +
                          (cy * cy) / (margin_b * margin_b) >
                      1.0f &&
                  attempts < 20);
        out[i].cx = cx;
        out[i].cy = cy;
        out[i].angle_deg = rr_mummy_rng_range(0.0f, 180.0f);
        out[i].width = rr_mummy_rng_range(8.0f, 13.0f);
    }
}

// ---- cat polygon loi bang Sutherland-Hodgman (thay cho ctx.clip()) ----

typedef struct
{
    float x, y;
} rr_mummy_v2;

#define RR_MUMMY_CLIP_MAX 48

// xap xi bien mai (shellOutline goc) thanh da giac loi N diem lam "cua so
// cat". per_seg=20 -> 80 diem, du muot vi chi chay 1 lan luc bake.
static int rr_mummy_flatten_shell(rr_mummy_v2 *out, float rx, float ry,
                                   int per_seg)
{
    float const sx[4] = { 0, rx, 0, -rx };
    float const sy[4] = { -ry, 0, ry, 0 };
    float const cx[4] = { rx, rx, -rx, -rx };
    float const cy[4] = { -ry, ry, ry, -ry };
    float const ex[4] = { rx, 0, -rx, 0 };
    float const ey[4] = { 0, ry, 0, -ry };

    int n = 0;
    for (int s = 0; s < 4; ++s)
    {
        for (int i = 0; i < per_seg; ++i)
        {
            float t = (float)i / (float)per_seg;
            float mt = 1.0f - t;
            out[n].x = mt * mt * sx[s] + 2.0f * mt * t * cx[s] + t * t * ex[s];
            out[n].y = mt * mt * sy[s] + 2.0f * mt * t * cy[s] + t * t * ey[s];
            ++n;
        }
    }
    return n;
}

// cat "subject" (vd 1 dai bang, 4 diem) theo "clip" (bien mai, ~80 diem loi).
// Tra ve so diem ket qua (0 = khong con giao nhau -> bo qua khong ve).
static int rr_mummy_clip_polygon(rr_mummy_v2 const *subject, int sub_n,
                                  rr_mummy_v2 const *clip, int clip_n,
                                  rr_mummy_v2 *out)
{
    rr_mummy_v2 input[RR_MUMMY_CLIP_MAX];
    int input_n = sub_n;
    for (int i = 0; i < sub_n; ++i) input[i] = subject[i];

    for (int c = 0; c < clip_n && input_n > 0; ++c)
    {
        rr_mummy_v2 a = clip[c];
        rr_mummy_v2 b = clip[(c + 1) % clip_n];
        float edge_x = b.x - a.x, edge_y = b.y - a.y;

        rr_mummy_v2 output[RR_MUMMY_CLIP_MAX];
        int output_n = 0;

        for (int i = 0; i < input_n; ++i)
        {
            rr_mummy_v2 cur = input[i];
            rr_mummy_v2 prev = input[(i - 1 + input_n) % input_n];

            float cur_side = edge_x * (cur.y - a.y) - edge_y * (cur.x - a.x);
            float prev_side = edge_x * (prev.y - a.y) - edge_y * (prev.x - a.x);
            int cur_in = cur_side >= 0.0f;
            int prev_in = prev_side >= 0.0f;

            if (cur_in != prev_in && output_n < RR_MUMMY_CLIP_MAX - 1)
            {
                float t = prev_side / (prev_side - cur_side);
                output[output_n].x = prev.x + t * (cur.x - prev.x);
                output[output_n].y = prev.y + t * (cur.y - prev.y);
                ++output_n;
            }
            if (cur_in && output_n < RR_MUMMY_CLIP_MAX)
            {
                output[output_n++] = cur;
            }
        }

        for (int i = 0; i < output_n; ++i) input[i] = output[i];
        input_n = output_n;
    }

    for (int i = 0; i < input_n; ++i) out[i] = input[i];
    return input_n;
}

// ve 1 lop (khaki hoac cream) cua 1 dai bang: dung tam/goc cua strap, tao
// hinh chu nhat dai (half_len=90 du de luon vuot bien mai ca 2 dau), cat
// theo bien mai roi fill thang (khong stroke — xem ly do o dau file).
static void rr_mummy_fill_strap(struct rr_renderer *renderer,
                                 rr_mummy_strap_t const *s, float half_w,
                                 rr_mummy_v2 const *shell, int shell_n,
                                 uint32_t color)
{
    float rad = s->angle_deg * ((float)M_PI / 180.0f);
    float dx = cosf(rad), dy = sinf(rad);
    float nx = -dy, ny = dx;
    float const half_len = 90.0f;

    float x1 = s->cx - dx * half_len, y1 = s->cy - dy * half_len;
    float x2 = s->cx + dx * half_len, y2 = s->cy + dy * half_len;

    rr_mummy_v2 quad[4] = {
        { x1 + nx * half_w, y1 + ny * half_w },
        { x2 + nx * half_w, y2 + ny * half_w },
        { x2 - nx * half_w, y2 - ny * half_w },
        { x1 - nx * half_w, y1 - ny * half_w },
    };

    rr_mummy_v2 clipped[RR_MUMMY_CLIP_MAX];
    int n = rr_mummy_clip_polygon(quad, 4, shell, shell_n, clipped);
    if (n < 3) return; // dai bang nam ngoai mai hoan toan

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, clipped[0].x, clipped[0].y);
    for (int i = 1; i < n; ++i)
        rr_renderer_line_to(renderer, clipped[i].x, clipped[i].y);
    rr_renderer_line_to(renderer, clipped[0].x, clipped[0].y);
    rr_renderer_set_fill(renderer, color);
    rr_renderer_fill(renderer);
}

// ---- than + mai + bang gac — ve LIVE theo seed cua tung con mob ----

void rr_beetle_mummy_body_draw(struct rr_renderer *renderer, uint32_t seed)
{
    // oval nen
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0, -30);
    rr_renderer_quadratic_curve_to(renderer, 40, -30, 40, 0);
    rr_renderer_quadratic_curve_to(renderer, 40, 30, 0, 30);
    rr_renderer_quadratic_curve_to(renderer, -40, 30, -40, 0);
    rr_renderer_quadratic_curve_to(renderer, -40, -30, 0, -30);
    rr_renderer_set_fill(renderer, RR_MUMMY_BASE);
    rr_renderer_fill(renderer);

    // vien mai dang nhan (nonzero winding tu khoet lo), y het ban goc
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0, -33.5f);
    rr_renderer_quadratic_curve_to(renderer, 43.5f, -33.5f, 43.5f, 0);
    rr_renderer_quadratic_curve_to(renderer, 43.5f, 33.5f, 0, 33.5f);
    rr_renderer_quadratic_curve_to(renderer, -43.5f, 33.5f, -43.5f, 0);
    rr_renderer_quadratic_curve_to(renderer, -43.5f, -33.5f, 0, -33.5f);
    rr_renderer_move_to(renderer, 0, -26.5f);
    rr_renderer_quadratic_curve_to(renderer, -36.5f, -26.5f, -36.5f, 0);
    rr_renderer_quadratic_curve_to(renderer, -36.5f, 26.5f, 0, 26.5f);
    rr_renderer_quadratic_curve_to(renderer, 36.5f, 26.5f, 36.5f, 0);
    rr_renderer_quadratic_curve_to(renderer, 36.5f, -26.5f, 0, -26.5f);
    rr_renderer_set_fill(renderer, RR_MUMMY_DARK);
    rr_renderer_fill(renderer);

    // duong song lung — chi tiet cu, ve TRUOC bang gac de bi de xuong
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -20, 0);
    rr_renderer_quadratic_curve_to(renderer, 0, -3, 20, 0);
    rr_renderer_set_stroke(renderer, RR_MUMMY_DARK);
    rr_renderer_set_line_width(renderer, 7);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_stroke(renderer);

    // 6 cham — chi tiet cu, cung ve TRUOC bang gac
    rr_renderer_set_fill(renderer, RR_MUMMY_DARK);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -17, -12);
    rr_renderer_arc(renderer, -17, -12, 5);
    rr_renderer_move_to(renderer, -17, 12);
    rr_renderer_arc(renderer, -17, 12, 5);
    rr_renderer_move_to(renderer, 0, -15);
    rr_renderer_arc(renderer, 0, -15, 5);
    rr_renderer_move_to(renderer, 0, 15);
    rr_renderer_arc(renderer, 0, 15, 5);
    rr_renderer_move_to(renderer, 17, -12);
    rr_renderer_arc(renderer, 17, -12, 5);
    rr_renderer_move_to(renderer, 17, 12);
    rr_renderer_arc(renderer, 17, 12, 5);
    rr_renderer_fill(renderer);

    // bang gac — de len tren cung, cat theo bien ngoai vien nhan (43.5,33.5)
    {
        rr_mummy_v2 shell[4 * 20];
        int shell_n = rr_mummy_flatten_shell(shell, 43.5f, 33.5f, 20);

        rr_mummy_strap_t straps[RR_MUMMY_STRAP_COUNT];
        rr_mummy_gen_straps(straps, seed);

        for (int i = 0; i < RR_MUMMY_STRAP_COUNT; ++i)
        {
            float hw = straps[i].width * 0.5f;
            rr_mummy_fill_strap(renderer, &straps[i], hw + 2.0f, shell,
                                 shell_n, RR_MUMMY_EDGE);
            rr_mummy_fill_strap(renderer, &straps[i], hw, shell, shell_n,
                                 RR_MUMMY_STRAP);
        }
    }
}

// ---- composer: y het cau truc rr_beetle_draw goc ----

void rr_beetle_mummy_draw(struct rr_renderer *renderer)
{
    {
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 35, 0);
        rr_beetle_mummy_pincer1_draw(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }
    {
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 35, 0);
        rr_beetle_mummy_pincer2_draw(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }
    {
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_beetle_mummy_body_draw(renderer, 11u);
        rr_renderer_context_state_free(renderer, &state);
    }
}
