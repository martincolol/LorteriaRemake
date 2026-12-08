#include <Client/Assets/Mob/Gravestone.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Bảng màu chuẩn Đá Xám Lam Cổ (Slate Granite - Florr.io Prehistoric / Cemetery Palette)
#define GRAVE_COL_BORDER 0xff5a6572 // Viền đá đậm nét
#define GRAVE_COL_BEVEL  0xff9ca8b5 // Mặt vát sáng (Góc nổi)
#define GRAVE_COL_FACE   0xff808d9b // Mặt đá lòng trong chạm chìm
#define GRAVE_COL_CARVE  0xff687482 // Nét khắc chữ thập / ấn phong ấn

// Hàm vẽ vết nứt phân nhánh (Branching Stone Crack)
static void draw_stone_crack(struct rr_renderer *renderer,
                             float const pts[][2], int num_pts,
                             float const branch[][2], int num_branch,
                             uint32_t col, float main_w, float branch_w)
{
    rr_renderer_set_stroke(renderer, col);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    if (num_pts > 1)
    {
        rr_renderer_set_line_width(renderer, main_w);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, pts[0][0], pts[0][1]);
        for (int i = 1; i < num_pts; ++i)
            rr_renderer_line_to(renderer, pts[i][0], pts[i][1]);
        rr_renderer_stroke(renderer);
    }

    if (branch && num_branch > 1)
    {
        rr_renderer_set_line_width(renderer, branch_w);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, branch[0][0], branch[0][1]);
        for (int i = 1; i < num_branch; ++i)
            rr_renderer_line_to(renderer, branch[i][0], branch[i][1]);
        rr_renderer_stroke(renderer);
    }
}

// ============================================================================
// MẪU 1: BIA ĐÁ VÒM RẠN NỨT (Cracked Arched Headstone)
// ============================================================================
static void draw_grave_variant_1(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_rotate(renderer, -0.48f);

    // 1. Thân bia vòm có vết mẻ chữ V ở vòm trái
    rr_renderer_set_fill(renderer, GRAVE_COL_BEVEL);
    rr_renderer_set_stroke(renderer, GRAVE_COL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -46.0f, 54.0f);
    rr_renderer_line_to(renderer, -42.0f, -10.0f);
    rr_renderer_line_to(renderer, -34.0f, -10.0f);
    // Vòm lên tới vết mẻ bên trái: từ PI tới -0.72*PI
    rr_renderer_partial_arc(renderer, 0.0f, -14.0f, 34.0f, (float)M_PI, (float)(-M_PI * 0.72), 0);
    rr_renderer_line_to(renderer, -16.0f, -33.0f); // Đáy vết mẻ
    rr_renderer_partial_arc(renderer, 0.0f, -14.0f, 34.0f, (float)(-M_PI * 0.58), 0.0f, 0);
    rr_renderer_line_to(renderer, 42.0f, -10.0f);
    rr_renderer_line_to(renderer, 46.0f, 54.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Lòng bia chạm chìm
    rr_renderer_set_fill(renderer, GRAVE_COL_FACE);
    rr_renderer_set_stroke(renderer, GRAVE_COL_BORDER);
    rr_renderer_set_line_width(renderer, 4.8f);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -31.0f, 42.0f);
    rr_renderer_line_to(renderer, -28.0f, -10.0f);
    rr_renderer_partial_arc(renderer, 0.0f, -12.0f, 24.0f, (float)M_PI, 0.0f, 0);
    rr_renderer_line_to(renderer, 28.0f, -10.0f);
    rr_renderer_line_to(renderer, 31.0f, 42.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3. Biểu tượng Chữ Thập Cổ ở giữa
    rr_renderer_set_stroke(renderer, GRAVE_COL_CARVE);
    rr_renderer_set_fill(renderer, GRAVE_COL_CARVE);
    rr_renderer_set_line_width(renderer, 6.2f);
    rr_renderer_set_line_cap(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -24.0f);
    rr_renderer_line_to(renderer, 0.0f, 22.0f);
    rr_renderer_move_to(renderer, -14.0f, -7.0f);
    rr_renderer_line_to(renderer, 14.0f, -7.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, -7.0f, 5.5f);
    rr_renderer_fill(renderer);

    // 4. Các vết nứt đá phân nhánh
    static const float crack1_main[4][2] = {{43, 6}, {28, 12}, {19, 8}, {11, 16}};
    static const float crack1_branch[2][2] = {{28, 12}, {22, 23}};
    draw_stone_crack(renderer, crack1_main, 4, crack1_branch, 2, GRAVE_COL_BORDER, 4.6f, 3.4f);

    static const float crack2_main[3][2] = {{-16, -33}, {-12, -22}, {-18, -14}};
    static const float crack2_branch[2][2] = {{-12, -22}, {-5, -19}};
    draw_stone_crack(renderer, crack2_main, 3, crack2_branch, 2, GRAVE_COL_BORDER, 4.2f, 3.0f);

    // 5. Bệ đá chân bia (có vết nứt góc trái)
    rr_renderer_set_fill(renderer, GRAVE_COL_BEVEL);
    rr_renderer_set_stroke(renderer, GRAVE_COL_BORDER);
    rr_renderer_set_line_width(renderer, 8.5f);

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -54.0f, 44.0f, 108.0f, 20.0f, 6.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    static const float crack3_main[3][2] = {{-26, 44}, {-21, 53}, {-27, 59}};
    static const float crack3_branch[2][2] = {{-21, 53}, {-14, 56}};
    draw_stone_crack(renderer, crack3_main, 3, crack3_branch, 2, GRAVE_COL_BORDER, 4.0f, 2.8f);

    rr_renderer_context_state_free(renderer, &state);
}

// ============================================================================
// MẪU 2: TRỤ ĐÁ CỔ OBELISK RẠN NỨT (Cracked Runic Obelisk)
// ============================================================================
static void draw_grave_variant_2(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_rotate(renderer, -0.48f);

    // 1. Thân tháp đá Obelisk có vết mẻ ở sườn trái
    rr_renderer_set_fill(renderer, GRAVE_COL_BEVEL);
    rr_renderer_set_stroke(renderer, GRAVE_COL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -64.0f);
    rr_renderer_line_to(renderer, 32.0f, -34.0f);
    rr_renderer_line_to(renderer, 42.0f, 48.0f);
    rr_renderer_line_to(renderer, -42.0f, 48.0f);
    rr_renderer_line_to(renderer, -37.0f, 6.0f);
    rr_renderer_line_to(renderer, -29.0f, 0.0f);  // Đáy mẻ trái
    rr_renderer_line_to(renderer, -35.0f, -8.0f);
    rr_renderer_line_to(renderer, -32.0f, -34.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Khung lòng tháp chạm chìm
    rr_renderer_set_fill(renderer, GRAVE_COL_FACE);
    rr_renderer_set_stroke(renderer, GRAVE_COL_BORDER);
    rr_renderer_set_line_width(renderer, 4.8f);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -45.0f);
    rr_renderer_line_to(renderer, 20.0f, -26.0f);
    rr_renderer_line_to(renderer, 28.0f, 36.0f);
    rr_renderer_line_to(renderer, -28.0f, 36.0f);
    rr_renderer_line_to(renderer, -20.0f, -26.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3. Ấn Cổ Ngữ Hình Thoi chính giữa
    rr_renderer_set_stroke(renderer, GRAVE_COL_CARVE);
    rr_renderer_set_fill(renderer, GRAVE_COL_CARVE);
    rr_renderer_set_line_width(renderer, 5.2f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -22.0f);
    rr_renderer_line_to(renderer, 15.0f, 2.0f);
    rr_renderer_line_to(renderer, 0.0f, 26.0f);
    rr_renderer_line_to(renderer, -15.0f, 2.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, 2.0f, 5.2f);
    rr_renderer_fill(renderer);

    // 4. Các vết nứt phân nhánh
    static const float o_crack1_main[4][2] = {{24, -41}, {14, -31}, {18, -20}, {9, -13}};
    static const float o_crack1_branch[2][2] = {{14, -31}, {4, -33}};
    draw_stone_crack(renderer, o_crack1_main, 4, o_crack1_branch, 2, GRAVE_COL_BORDER, 4.5f, 3.2f);

    static const float o_crack2_main[3][2] = {{-29, 0}, {-19, 5}, {-13, 15}};
    static const float o_crack2_branch[2][2] = {{-19, 5}, {-21, 14}};
    draw_stone_crack(renderer, o_crack2_main, 3, o_crack2_branch, 2, GRAVE_COL_BORDER, 4.5f, 3.2f);

    // 5. Bệ đá chân trụ Obelisk
    rr_renderer_set_fill(renderer, GRAVE_COL_BEVEL);
    rr_renderer_set_stroke(renderer, GRAVE_COL_BORDER);
    rr_renderer_set_line_width(renderer, 8.5f);

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -52.0f, 40.0f, 104.0f, 22.0f, 6.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    static const float o_crack3_main[3][2] = {{22, 40}, {17, 50}, {24, 57}};
    static const float o_crack3_branch[2][2] = {{17, 50}, {9, 53}};
    draw_stone_crack(renderer, o_crack3_main, 3, o_crack3_branch, 2, GRAVE_COL_BORDER, 4.0f, 2.8f);

    rr_renderer_context_state_free(renderer, &state);
}

// ============================================================================
// MẪU 3: QUAN TÀI ĐÁ CỔ ĐẠI RẠN NỨT (Cracked Stone Sarcophagus)
// ============================================================================
static void draw_grave_variant_3(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_rotate(renderer, -0.52f);

    // 1. Nắp quan tài đá có 4 góc tai nhô
    rr_renderer_set_fill(renderer, GRAVE_COL_BEVEL);
    rr_renderer_set_stroke(renderer, GRAVE_COL_BORDER);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -26.0f, -58.0f);
    rr_renderer_line_to(renderer, 26.0f, -58.0f);
    rr_renderer_line_to(renderer, 48.0f, -36.0f);
    rr_renderer_line_to(renderer, 42.0f, -20.0f);
    rr_renderer_line_to(renderer, 36.0f, 26.0f);
    rr_renderer_line_to(renderer, 42.0f, 38.0f);
    rr_renderer_line_to(renderer, 24.0f, 58.0f);
    rr_renderer_line_to(renderer, -24.0f, 58.0f);
    rr_renderer_line_to(renderer, -42.0f, 38.0f);
    rr_renderer_line_to(renderer, -36.0f, 26.0f);
    rr_renderer_line_to(renderer, -42.0f, -20.0f);
    rr_renderer_line_to(renderer, -48.0f, -36.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Mặt đá chạm chìm bên trong
    rr_renderer_set_fill(renderer, GRAVE_COL_FACE);
    rr_renderer_set_stroke(renderer, GRAVE_COL_BORDER);
    rr_renderer_set_line_width(renderer, 4.8f);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -18.0f, -42.0f);
    rr_renderer_line_to(renderer, 18.0f, -42.0f);
    rr_renderer_line_to(renderer, 31.0f, -28.0f);
    rr_renderer_line_to(renderer, 22.0f, 42.0f);
    rr_renderer_line_to(renderer, -22.0f, 42.0f);
    rr_renderer_line_to(renderer, -31.0f, -28.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3. Biểu tượng Đầu Lâu Đá & Vạch Phong Ấn
    rr_renderer_set_fill(renderer, GRAVE_COL_CARVE);
    rr_renderer_set_stroke(renderer, GRAVE_COL_CARVE);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    rr_renderer_begin_path(renderer);
    rr_renderer_partial_arc(renderer, 0.0f, -10.0f, 14.5f, (float)M_PI, 0.0f, 0);
    rr_renderer_line_to(renderer, 10.0f, 6.0f);
    rr_renderer_line_to(renderer, -10.0f, 6.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 2 mắt đầu lâu
    rr_renderer_set_fill(renderer, GRAVE_COL_FACE);
    for (int dir = -1; dir <= 1; dir += 2)
    {
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, (float)dir * 5.2f, -9.0f, 3.4f);
        rr_renderer_fill(renderer);
    }

    // Vạch phong ấn
    rr_renderer_set_line_width(renderer, 5.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -14.0f, 18.0f);
    rr_renderer_line_to(renderer, 14.0f, 18.0f);
    rr_renderer_move_to(renderer, -9.0f, 28.0f);
    rr_renderer_line_to(renderer, 9.0f, 28.0f);
    rr_renderer_stroke(renderer);

    // 4. Các vết nứt lớn chạy chéo
    static const float s_crack1_main[4][2] = {{-38, -46}, {-26, -34}, {-15, -36}, {-8, -26}};
    static const float s_crack1_branch[2][2] = {{-26, -34}, {-24, -22}};
    draw_stone_crack(renderer, s_crack1_main, 4, s_crack1_branch, 2, GRAVE_COL_BORDER, 4.6f, 3.2f);

    static const float s_crack2_main[4][2] = {{38, 12}, {25, 16}, {17, 9}, {10, 13}};
    static const float s_crack2_branch[2][2] = {{25, 16}, {19, 27}};
    draw_stone_crack(renderer, s_crack2_main, 4, s_crack2_branch, 2, GRAVE_COL_BORDER, 4.6f, 3.2f);

    static const float s_crack3_main[3][2] = {{-14, 58}, {-11, 46}, {-17, 39}};
    draw_stone_crack(renderer, s_crack3_main, 3, NULL, 0, GRAVE_COL_BORDER, 4.0f, 3.0f);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_gravestone_draw(struct rr_renderer *renderer, float raw_time, uint32_t seed)
{
    (void)raw_time;
    uint32_t variant = seed % 3;
    switch (variant)
    {
    case 0:
        draw_grave_variant_1(renderer);
        break;
    case 1:
        draw_grave_variant_2(renderer);
        break;
    case 2:
    default:
        draw_grave_variant_3(renderer);
        break;
    }
}

void rr_gravestone_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.25f);
    draw_grave_variant_1(renderer);
    rr_renderer_context_state_free(renderer, &state);
}
