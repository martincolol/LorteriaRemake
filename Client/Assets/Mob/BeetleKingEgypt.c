// Beetle — King Egypt skin.
// Port tu Beetle_King_Egypt.html. Phu thuoc BeetleMummy.c (dung chung
// rr_beetle_mummy_pincer1_draw / pincer2_draw / body_draw) — dan 2 file
// vao CHUNG 1 noi trong RenderMobs.c (hoac include chung 1 TU), khong
// tach rieng duoc vi King khong ve lai cang/than tu dau.
//
// Da build-test: bien dich rieng tung file (-std=gnu11 -Wall -Wextra
// -Wpedantic -Werror) + link chung 2 file + chay thu, khong loi khong
// crash. 2 loi da bat va sua luc test:
//   - GCC -Wpedantic bao "invalid use of pointers to arrays with
//     different qualifiers" khi truyen mang float[N][2] khong const vao
//     tham so float const pts[][2] -> bo const tren tham so + cac mang
//     cuc bo (T(*)[N] -> T const(*)[N] khong duoc phep ngam dinh truoc
//     C23 voi kieu mang-long-mang).
//   - NULL can <stddef.h> -> doi thanh 0 cho gon, khoi them include.
//
// Cung 3 luu y ky thuat nhu BeetleMummy.c (khong co clip(), khong co
// bang chung cap='square'/join='miter'). Rieng file nay moi: TAT CA cac
// stroke() o day deu la path DONG (tu quay ve diem dau) hoac path ho
// dung lineCap=1/round — nen dung thang stroke() binh thuong duoc, KHONG
// can chuyen sang fill-polygon nhu dai bang mummy.
//
// crownState / ringState: lay dung gia tri slider luc file duoc gui (xem
// #define RR_CROWN_*/RR_RING_* ben duoi). Ban con dang chinh tay bang
// slider trong Beetle_King_Egypt.html -> neu chinh tiep, chi can sua lai
// cac #define nay roi build lai, khong phai sua logic.

#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>

// ham dung chung tu BeetleMummy.c
void rr_beetle_mummy_pincer1_draw(struct rr_renderer *renderer);
void rr_beetle_mummy_pincer2_draw(struct rr_renderer *renderer);
void rr_beetle_mummy_body_draw(struct rr_renderer *renderer, uint32_t seed);

static uint32_t const RR_CROWN_DOME         = 0xff1c1c1c;
static uint32_t const RR_CROWN_DOME_DARK    = 0xff000000;
static uint32_t const RR_CROWN_GOLD         = 0xffe0b93d;
static uint32_t const RR_CROWN_GOLD_DARK    = 0xffa9822a;
static uint32_t const RR_CROWN_RUBY         = 0xffff3347;
static uint32_t const RR_CROWN_RUBY_DARK    = 0xffc21f32;
static uint32_t const RR_CROWN_EMERALD      = 0xff27d98b;
static uint32_t const RR_CROWN_EMERALD_DARK = 0xff128a5b;

// gia tri slider luc chot file (crownState / ringState)
#define RR_CROWN_X 0.0f
#define RR_CROWN_Y 0.0f
#define RR_CROWN_ROT_DEG (-90.0f)
#define RR_CROWN_SCALE 1.4f

#define RR_RING_TOP_X 25.0f
#define RR_RING_TOP_Y (-1.0f)
#define RR_RING_TOP_ROT_DEG 90.0f
#define RR_RING_TOP_SCALE 1.45f

#define RR_RING_BOTTOM_X (-20.0f)
#define RR_RING_BOTTOM_Y 0.0f
#define RR_RING_BOTTOM_ROT_DEG 90.0f
#define RR_RING_BOTTOM_SCALE 1.5f

// ---- helper: fill + vien mong cho 1 polygon dong (tracePolygon+fill+stroke) ----
static void rr_king_fill_stroke_polygon(struct rr_renderer *renderer,
                                         float pts[][2], int n,
                                         uint32_t fill_color,
                                         uint32_t stroke_color,
                                         float stroke_width)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, pts[0][0], pts[0][1]);
    for (int i = 1; i < n; ++i) rr_renderer_line_to(renderer, pts[i][0], pts[i][1]);
    rr_renderer_line_to(renderer, pts[0][0], pts[0][1]);
    rr_renderer_set_fill(renderer, fill_color);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, stroke_color);
    rr_renderer_set_line_width(renderer, stroke_width);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_stroke(renderer);
}

static void rr_king_pentagon_pts(float rx, float ry, float out[5][2])
{
    float const start = -(float)M_PI / 2.0f;
    for (int i = 0; i < 5; ++i)
    {
        float a = start + (float)i * 2.0f * (float)M_PI / 5.0f;
        out[i][0] = cosf(a) * rx;
        out[i][1] = sinf(a) * ry;
    }
}

static void rr_king_stud_rect_pts(float w, float h, float out[4][2])
{
    out[0][0] = -w / 2.0f; out[0][1] = -h / 2.0f;
    out[1][0] =  w / 2.0f; out[1][1] = -h / 2.0f;
    out[2][0] =  w / 2.0f; out[2][1] =  h / 2.0f;
    out[3][0] = -w / 2.0f; out[3][1] =  h / 2.0f;
}

// ---- mu mien pharaoh (khan Nemes) ----
void rr_beetle_king_crown_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, RR_CROWN_X, RR_CROWN_Y);
    rr_renderer_rotate(renderer, RR_CROWN_ROT_DEG * (float)M_PI / 180.0f);
    rr_renderer_scale(renderer, RR_CROWN_SCALE);

    float const stroke_w = 2.0f;

    // 2 vat khan ru hai ben
    float left_lappet[5][2]  = { {-14,2},{-22,3},{-24,19},{-15,20},{-11,4} };
    float right_lappet[5][2] = { {14,2},{22,3},{24,19},{15,20},{11,4} };
    rr_king_fill_stroke_polygon(renderer, left_lappet, 5, RR_CROWN_DOME,
                                 RR_CROWN_GOLD_DARK, stroke_w);
    rr_king_fill_stroke_polygon(renderer, right_lappet, 5, RR_CROWN_DOME,
                                 RR_CROWN_GOLD_DARK, stroke_w);

    // vien vang don — 2 doan ho rieng, dung lineCap=round (an toan, khac
    // voi dai bang mummy khong dung stroke duoc)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -22, 3);
    rr_renderer_line_to(renderer, -24, 19);
    rr_renderer_move_to(renderer, 22, 3);
    rr_renderer_line_to(renderer, 24, 19);
    rr_renderer_set_stroke(renderer, RR_CROWN_GOLD);
    rr_renderer_set_line_width(renderer, 2.3f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_stroke(renderer);

    // phan mu chinh
    float cap[4][2] = { {-15,3},{-9,-19},{9,-19},{15,3} };
    rr_king_fill_stroke_polygon(renderer, cap, 4, RR_CROWN_GOLD,
                                 RR_CROWN_GOLD_DARK, stroke_w);

    // mang giua mau den
    float inner[4][2] = { {-13.5f,-1},{-8,-16},{8,-16},{13.5f,-1} };
    rr_king_fill_stroke_polygon(renderer, inner, 4, RR_CROWN_DOME,
                                 RR_CROWN_DOME_DARK, 1.5f);

    // dai tran vang
    float band[4][2] = { {-15,3},{15,3},{13,8},{-13,8} };
    rr_king_fill_stroke_polygon(renderer, band, 4, RR_CROWN_GOLD,
                                 RR_CROWN_GOLD_DARK, 1.6f);

    // vien emerald 5 canh giua tran
    {
        struct rr_renderer_context_state gem_state;
        rr_renderer_context_state_init(renderer, &gem_state);
        rr_renderer_translate(renderer, 0, 4.5f);
        float pent[5][2];
        rr_king_pentagon_pts(4.4f, 4.4f, pent);
        rr_king_fill_stroke_polygon(renderer, pent, 5, RR_CROWN_EMERALD,
                                     RR_CROWN_EMERALD_DARK, 1.2f);
        rr_renderer_context_state_free(renderer, &gem_state);
    }

    // 2 cham vang nho doi xung
    rr_renderer_set_fill(renderer, RR_CROWN_GOLD_DARK);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -10.5f, -5.5f);
    rr_renderer_arc(renderer, -10.5f, -5.5f, 1.8f);
    rr_renderer_move_to(renderer, 10.5f, -5.5f);
    rr_renderer_arc(renderer, 10.5f, -5.5f, 1.8f);
    rr_renderer_fill(renderer);

    // uraeus cach dieu
    float uraeus[4][2] = { {0,8},{3.2f,12},{1.2f,17},{-1.8f,14} };
    rr_king_fill_stroke_polygon(renderer, uraeus, 4, RR_CROWN_GOLD,
                                 RR_CROWN_GOLD_DARK, 1.2f);

    rr_renderer_context_state_free(renderer, &state);
}

// ---- 1 vong trang suc (chuoi hat vang xen ruby/emerald) ----
static void rr_king_draw_jeweled_ring(struct rr_renderer *renderer, float cx,
                                       float cy, float rot_deg, float scale,
                                       float rx, float ry, int stud_count,
                                       int const *ruby_idx, int ruby_n,
                                       int const *emerald_idx, int emerald_n,
                                       float angle_start, float angle_end)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, cx, cy);
    rr_renderer_rotate(renderer, rot_deg * (float)M_PI / 180.0f);
    rr_renderer_scale(renderer, scale);

    // day noi cac hat thanh 1 chuoi lien mach (polyline ho theo ellipse)
    rr_renderer_begin_path(renderer);
    int const steps = 32;
    for (int j = 0; j <= steps; ++j)
    {
        float t = (float)j / (float)steps;
        float angle = angle_start + t * (angle_end - angle_start);
        float px = rx * cosf(angle), py = ry * sinf(angle);
        if (j == 0) rr_renderer_move_to(renderer, px, py);
        else rr_renderer_line_to(renderer, px, py);
    }
    rr_renderer_set_stroke(renderer, RR_CROWN_GOLD_DARK);
    rr_renderer_set_line_width(renderer, 2.4f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_stroke(renderer);

    for (int i = 0; i < stud_count; ++i)
    {
        float t = stud_count == 1 ? 0.0f : (float)i / (float)(stud_count - 1);
        float angle = angle_start + t * (angle_end - angle_start);
        float px = rx * cosf(angle), py = ry * sinf(angle);
        float tangent = atan2f(ry * cosf(angle), -rx * sinf(angle));

        struct rr_renderer_context_state stud_state;
        rr_renderer_context_state_init(renderer, &stud_state);
        rr_renderer_translate(renderer, px, py);
        rr_renderer_rotate(renderer, tangent);

        int is_ruby = 0;
        for (int k = 0; k < ruby_n; ++k)
            if (ruby_idx[k] == i) is_ruby = 1;
        int is_emerald = 0;
        for (int k = 0; k < emerald_n; ++k)
            if (emerald_idx[k] == i) is_emerald = 1;

        if (is_emerald)
        {
            float pent[5][2];
            rr_king_pentagon_pts(4.8f, 4.8f, pent);
            rr_king_fill_stroke_polygon(renderer, pent, 5, RR_CROWN_EMERALD,
                                         RR_CROWN_EMERALD_DARK, 1.0f);
        }
        else if (is_ruby)
        {
            float rect[4][2];
            rr_king_stud_rect_pts(6.0f, 3.4f, rect);
            rr_king_fill_stroke_polygon(renderer, rect, 4, RR_CROWN_RUBY,
                                         RR_CROWN_RUBY_DARK, 1.0f);
        }
        else
        {
            float rect[4][2];
            rr_king_stud_rect_pts(6.0f, 3.4f, rect);
            rr_king_fill_stroke_polygon(renderer, rect, 4, RR_CROWN_GOLD,
                                         RR_CROWN_GOLD_DARK, 1.0f);
        }

        rr_renderer_context_state_free(renderer, &stud_state);
    }

    rr_renderer_context_state_free(renderer, &state);
}

// chi ve NUA vong (arc): vong tren co 1 emerald chinh giua + 2 ruby 2 ben;
// vong duoi chi co 2 ruby, khong emerald.
void rr_beetle_king_jewel_rings_draw(struct rr_renderer *renderer)
{
    int const top_ruby[2] = { 1, 5 };
    int const top_emerald[1] = { 3 };
    rr_king_draw_jeweled_ring(renderer, RR_RING_TOP_X, RR_RING_TOP_Y,
                               RR_RING_TOP_ROT_DEG, RR_RING_TOP_SCALE, 20.0f,
                               7.0f, 7, top_ruby, 2, top_emerald, 1,
                               (float)M_PI, (float)M_PI * 2.0f);

    int const bottom_ruby[2] = { 1, 5 };
    rr_king_draw_jeweled_ring(renderer, RR_RING_BOTTOM_X, RR_RING_BOTTOM_Y,
                               RR_RING_BOTTOM_ROT_DEG, RR_RING_BOTTOM_SCALE,
                               20.0f, 7.0f, 7, bottom_ruby, 2, 0, 0, 0.0f,
                               (float)M_PI);
}

// ---- than (tai su dung nguyen mummy) + 2 vong + mu — ve LIVE theo seed ----
void rr_beetle_king_body_draw(struct rr_renderer *renderer, uint32_t seed)
{
    rr_beetle_mummy_body_draw(renderer, seed);
    rr_beetle_king_jewel_rings_draw(renderer);
    rr_beetle_king_crown_draw(renderer);
}

// ---- composer: cang tai su dung mummy, than doi sang ban co mu+vong ----
void rr_beetle_king_draw(struct rr_renderer *renderer)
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
        rr_beetle_king_body_draw(renderer, 11u);
        rr_renderer_context_state_free(renderer, &state);
    }
}
