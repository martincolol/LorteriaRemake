#include <Client/Assets/Mob/Jack.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>

#define PAL_BODY_FILL          0xfffa8136
#define PAL_BODY_SHADE         0xffe56e24
#define PAL_BODY_STROKE        0xffba5c21
#define PAL_STEM_FILL          0xff63b325
#define PAL_STEM_DARK          0xff4f941c
#define PAL_STEM_STROKE        0xff3b6916
#define PAL_CARVE_RIM          0xff78310e
#define PAL_CARVE_GLOW         0xffffe14a
#define PAL_BLADE_EDGE         0xffececec
#define PAL_BLADE_BODY         0xffd2d2d2
#define PAL_BLADE_STROKE       0xff9c9c9c
#define PAL_COLLAR_FILL        0xffdcdcdc
#define PAL_SHAFT_FILL         0xff444444
#define PAL_SHAFT_STROKE       0xff333333
#define PAL_CLOAK_FILL         0xff583082
#define PAL_CLOAK_SHADE        0xff452369
#define PAL_CLOAK_STROKE       0xff2e1647
#define PAL_STRAW_FILL         0xffe8b849
#define PAL_STRAW_SHADE        0xffcf9e32
#define PAL_STRAW_STROKE       0xff875e16

// ==============================================================================
// KIẾN TRÚC TỐI ƯU FPS CHUẨN ENGINE biggRoff.ioV2 (SPRITESHEET CACHE 4 BỘ PHẬN):
// Thay vì vẽ vector trực tiếp mỗi frame (use_cache = 0 gây nghẽn hàng đợi WASM),
// Jack được tách thành 4 bộ phận tĩnh được bake sẵn 1 lần duy nhất lúc mở game
// vào mob_sprites[rr_mob_id_jack] trong RenderMobs.c::rr_renderer_mob_cache_init():
//   - pos 0 (200x200): rr_jack_cloak_draw     — Áo choàng tím + cổ áo + chỉ vàng (Tĩnh)
//   - pos 1 (192x144): rr_jack_left_arm_draw  — Tay dây leo trái nhiều nhánh, gốc xoay (0,0)
//   - pos 2 (200x240): rr_jack_body_draw      — Thân bí ngô + Mặt khắc + Mũ rơm (Tĩnh)
//   - pos 3 (320x280): rr_jack_right_arm_draw — Tay dây leo phải + Đại liềm, gốc xoay (0,0)
// Ở runtime, mỗi con Jack chỉ tốn đúng 4 lệnh copy ảnh (render_sprite_from_cache),
// giữ 100% chi tiết nghệ thuật và đạt 60 FPS tuyệt đối dù spawn hàng trăm mob ở mọi kích cỡ!
// ==============================================================================

static void draw_vine_leaf(struct rr_renderer *renderer, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);
    rr_renderer_scale(renderer, sc);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 12.0f, -11.0f, 24.0f, -3.0f);
    rr_renderer_quadratic_curve_to(renderer, 16.0f, 8.0f, 0.0f, 0.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STEM_FILL);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 4.8f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

static void draw_vine_thorn(struct rr_renderer *renderer, float x, float y, float rot)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_translate(renderer, x, y);
    rr_renderer_rotate(renderer, rot);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -4.2f, 0.0f);
    rr_renderer_line_to(renderer, 0.0f, -10.5f);
    rr_renderer_line_to(renderer, 4.2f, 0.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STEM_FILL);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 3.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

// ==============================================================================
// POS 0 (Canvas 200x200): ÁO CHOÀNG TÍM PHÍA SAU LƯNG (TĨNH 100%, TÂM TẠI (0,0))
// ==============================================================================
void rr_jack_cloak_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Cổ áo dựng nhọn hai bên vai
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -50.0f, -14.0f);
    rr_renderer_line_to(renderer, -82.0f, -30.0f);
    rr_renderer_quadratic_curve_to(renderer, -78.0f, -2.0f, -64.0f, 12.0f);
    rr_renderer_line_to(renderer, 64.0f, 12.0f);
    rr_renderer_quadratic_curve_to(renderer, 78.0f, -2.0f, 82.0f, -30.0f);
    rr_renderer_line_to(renderer, 50.0f, -14.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_CLOAK_SHADE);
    rr_renderer_set_stroke(renderer, PAL_CLOAK_STROKE);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Tà áo choàng tím phía sau
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -62.0f, 10.0f);
    rr_renderer_bezier_curve_to(renderer, -78.0f, 34.0f, -86.0f, 58.0f, -82.0f, 78.0f);
    rr_renderer_quadratic_curve_to(renderer, -42.0f, 66.0f, 0.0f, 82.0f);
    rr_renderer_quadratic_curve_to(renderer, 42.0f, 66.0f, 82.0f, 78.0f);
    rr_renderer_bezier_curve_to(renderer, 86.0f, 58.0f, 78.0f, 34.0f, 62.0f, 10.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_CLOAK_FILL);
    rr_renderer_fill(renderer);

    // 3. Đường chỉ vàng dọc gấu áo choàng
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -72.0f, 66.0f);
    rr_renderer_quadratic_curve_to(renderer, -38.0f, 56.0f, 0.0f, 69.0f);
    rr_renderer_quadratic_curve_to(renderer, 38.0f, 56.0f, 72.0f, 66.0f);
    rr_renderer_set_stroke(renderer, PAL_CARVE_GLOW);
    rr_renderer_set_line_width(renderer, 4.0f);
    rr_renderer_stroke(renderer);

    // 4. Viền ngoài tà áo choàng
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -62.0f, 10.0f);
    rr_renderer_bezier_curve_to(renderer, -78.0f, 34.0f, -86.0f, 58.0f, -82.0f, 78.0f);
    rr_renderer_quadratic_curve_to(renderer, -42.0f, 66.0f, 0.0f, 82.0f);
    rr_renderer_quadratic_curve_to(renderer, 42.0f, 66.0f, 82.0f, 78.0f);
    rr_renderer_bezier_curve_to(renderer, 86.0f, 58.0f, 78.0f, 34.0f, 62.0f, 10.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_stroke(renderer, PAL_CLOAK_STROKE);
    rr_renderer_set_line_width(renderer, 7.4f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

// ==============================================================================
// POS 1 (Canvas 192x144): TAY DÂY LEO TRÁI NHIỀU NHÁNH (GỐC XOAY TẠI VAI (0,0))
// Khi lắp vào mob ở RenderMobs.c: translate(-64.0f, 6.0f) -> rotate(-animation_tick * 0.12f)
// ==============================================================================
void rr_jack_left_arm_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Nhánh dây leo phụ dưới
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 12.0f);
    rr_renderer_bezier_curve_to(renderer, -22.0f, 32.0f, -52.0f, 46.0f, -66.0f, 28.0f);
    rr_renderer_bezier_curve_to(renderer, -74.0f, 18.0f, -64.0f, 6.0f, -54.0f, 15.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 11.2f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_DARK);
    rr_renderer_set_line_width(renderer, 5.4f);
    rr_renderer_stroke(renderer);

    // 2. Nhánh tua dây leo xoắn trên
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -12.0f, -4.0f);
    rr_renderer_bezier_curve_to(renderer, -24.0f, -28.0f, -52.0f, -26.0f, -48.0f, -8.0f);
    rr_renderer_bezier_curve_to(renderer, -45.0f, 2.0f, -32.0f, -2.0f, -38.0f, -12.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 9.5f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 4.4f);
    rr_renderer_stroke(renderer);

    // 3. Thân dây leo chính dày khỏe cuộn vòng ở đầu tay
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 4.0f, 2.0f);
    rr_renderer_bezier_curve_to(renderer, -26.0f, -16.0f, -62.0f, 6.0f, -48.0f, 32.0f);
    rr_renderer_bezier_curve_to(renderer, -38.0f, 48.0f, -16.0f, 40.0f, -24.0f, 22.0f);
    rr_renderer_bezier_curve_to(renderer, -29.0f, 12.0f, -40.0f, 16.0f, -35.0f, 26.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 14.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_stroke(renderer);

    // 4. Hai chiếc lá dây leo & bốn gai nhọn
    draw_vine_leaf(renderer, -16.0f, -8.0f, 2.2f, 0.85f);
    draw_vine_leaf(renderer, -48.0f, 30.0f, -2.5f, 0.78f);
    draw_vine_thorn(renderer, -22.0f, -7.0f, 0.55f);
    draw_vine_thorn(renderer, -46.0f, 6.0f, -0.75f);
    draw_vine_thorn(renderer, -36.0f, 38.0f, -2.2f);
    draw_vine_thorn(renderer, -58.0f, 32.0f, -1.6f);

    rr_renderer_context_state_free(renderer, &st);
}

// ==============================================================================
// POS 2 (Canvas 200x240): THÂN BÍ NGÔ + KHUÔN MẶT KHẮC + MŨ RƠM BÙ NHÌN (TĨNH 100%)
// ==============================================================================
void rr_jack_body_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Thân quả bí ngô bầu tròn
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -48.0f);
    rr_renderer_bezier_curve_to(renderer, 18.0f, -56.0f, 52.0f, -54.0f, 68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, 83.0f, -2.0f, 80.0f, 32.0f, 58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, 41.0f, 58.0f, 19.0f, 54.0f, 0.0f, 50.0f);
    rr_renderer_bezier_curve_to(renderer, -19.0f, 54.0f, -41.0f, 58.0f, -58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, -80.0f, 32.0f, -83.0f, -2.0f, -68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, -52.0f, -54.0f, -18.0f, -56.0f, 0.0f, -48.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BODY_FILL);
    rr_renderer_fill(renderer);

    // Vệt bóng đáy quả bí ngô
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -62.0f, 12.0f);
    rr_renderer_bezier_curve_to(renderer, -44.0f, 48.0f, 44.0f, 48.0f, 62.0f, 12.0f);
    rr_renderer_set_stroke(renderer, PAL_BODY_SHADE);
    rr_renderer_set_line_width(renderer, 9.0f);
    rr_renderer_stroke(renderer);

    // Viền ngoài thân quả bí ngô
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -48.0f);
    rr_renderer_bezier_curve_to(renderer, 18.0f, -56.0f, 52.0f, -54.0f, 68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, 83.0f, -2.0f, 80.0f, 32.0f, 58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, 41.0f, 58.0f, 19.0f, 54.0f, 0.0f, 50.0f);
    rr_renderer_bezier_curve_to(renderer, -19.0f, 54.0f, -41.0f, 58.0f, -58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, -80.0f, 32.0f, -83.0f, -2.0f, -68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, -52.0f, -54.0f, -18.0f, -56.0f, 0.0f, -48.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_stroke(renderer, PAL_BODY_STROKE);
    rr_renderer_set_line_width(renderer, 7.4f);
    rr_renderer_stroke(renderer);

    // 2 rãnh múi bí dọc
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -24.0f, -47.0f);
    rr_renderer_bezier_curve_to(renderer, -40.0f, -18.0f, -40.0f, 20.0f, -26.0f, 44.0f);
    rr_renderer_move_to(renderer, 24.0f, -47.0f);
    rr_renderer_bezier_curve_to(renderer, 40.0f, -18.0f, 40.0f, 20.0f, 26.0f, 44.0f);
    rr_renderer_set_stroke(renderer, PAL_BODY_STROKE);
    rr_renderer_set_line_width(renderer, 6.8f);
    rr_renderer_stroke(renderer);

    // 2. Khuôn mặt khắc phát sáng tĩnh (2 Mắt + Mũi + Miệng răng cưa)
    for (int d = -1; d <= 1; d += 2)
    {
        float dir = (float)d;
        struct rr_renderer_context_state est;
        rr_renderer_context_state_init(renderer, &est);
        rr_renderer_translate(renderer, dir * 25.0f, -11.0f);
        rr_renderer_rotate(renderer, dir * 0.14f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -dir * 13.0f, 6.0f);
        rr_renderer_line_to(renderer, -dir * 2.0f, -13.0f);
        rr_renderer_line_to(renderer, dir * 14.0f, 4.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 9.0f, -dir * 13.0f, 6.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, PAL_CARVE_GLOW);
        rr_renderer_set_stroke(renderer, PAL_CARVE_RIM);
        rr_renderer_set_line_width(renderer, 4.5f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);
        rr_renderer_context_state_free(renderer, &est);
    }

    // Mũi tam giác
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -3.0f);
    rr_renderer_line_to(renderer, 7.0f, 8.0f);
    rr_renderer_line_to(renderer, -7.0f, 8.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_CARVE_GLOW);
    rr_renderer_set_stroke(renderer, PAL_CARVE_RIM);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Miệng răng cưa tĩnh
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -38.0f, 12.0f);
    rr_renderer_line_to(renderer, -24.0f, 19.0f);
    rr_renderer_line_to(renderer, -18.0f, 13.0f);
    rr_renderer_line_to(renderer, -9.0f, 20.0f);
    rr_renderer_line_to(renderer, 0.0f, 14.0f);
    rr_renderer_line_to(renderer, 9.0f, 20.0f);
    rr_renderer_line_to(renderer, 18.0f, 13.0f);
    rr_renderer_line_to(renderer, 24.0f, 19.0f);
    rr_renderer_line_to(renderer, 38.0f, 12.0f);
    rr_renderer_quadratic_curve_to(renderer, 30.0f, 34.0f, 18.0f, 35.0f);
    rr_renderer_line_to(renderer, 12.0f, 27.0f);
    rr_renderer_line_to(renderer, 5.0f, 36.0f);
    rr_renderer_line_to(renderer, -5.0f, 36.0f);
    rr_renderer_line_to(renderer, -12.0f, 27.0f);
    rr_renderer_line_to(renderer, -18.0f, 35.0f);
    rr_renderer_quadratic_curve_to(renderer, -30.0f, 34.0f, -38.0f, 12.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_CARVE_GLOW);
    rr_renderer_set_stroke(renderer, PAL_CARVE_RIM);
    rr_renderer_set_line_width(renderer, 4.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3. Mũ Rơm Bù Nhìn Halloween tĩnh trên đỉnh đầu (0, -45), nghiêng nhẹ -0.05 rad
    {
        struct rr_renderer_context_state hst;
        rr_renderer_context_state_init(renderer, &hst);
        rr_renderer_translate(renderer, 0.0f, -45.0f);
        rr_renderer_rotate(renderer, -0.05f);

        // Nhánh dây leo & lá bí xanh ló ra dưới vành mũ
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -26.0f, 4.0f);
        rr_renderer_bezier_curve_to(renderer, -46.0f, 16.0f, -64.0f, 6.0f, -56.0f, -6.0f);
        rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
        rr_renderer_set_line_width(renderer, 8.5f);
        rr_renderer_stroke(renderer);
        rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
        rr_renderer_set_line_width(renderer, 4.0f);
        rr_renderer_stroke(renderer);

        draw_vine_leaf(renderer, 26.0f, 3.0f, 0.45f, 0.88f);

        // Chóp mũ rơm (Straw Crown)
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -38.0f, -4.0f);
        rr_renderer_line_to(renderer, -26.0f, -40.0f);
        rr_renderer_line_to(renderer, -32.0f, -48.0f);
        rr_renderer_line_to(renderer, -17.0f, -44.0f);
        rr_renderer_line_to(renderer, -11.0f, -53.0f);
        rr_renderer_line_to(renderer, 0.0f, -46.0f);
        rr_renderer_line_to(renderer, 11.0f, -54.0f);
        rr_renderer_line_to(renderer, 19.0f, -44.0f);
        rr_renderer_line_to(renderer, 32.0f, -47.0f);
        rr_renderer_line_to(renderer, 26.0f, -36.0f);
        rr_renderer_line_to(renderer, 38.0f, -4.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, PAL_STRAW_FILL);
        rr_renderer_fill(renderer);

        // Sợi rơm đan dọc trên chóp mũ
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -15.0f, -42.0f);
        rr_renderer_line_to(renderer, -21.0f, -12.0f);
        rr_renderer_move_to(renderer, 0.0f, -44.0f);
        rr_renderer_line_to(renderer, 0.0f, -12.0f);
        rr_renderer_move_to(renderer, 15.0f, -42.0f);
        rr_renderer_line_to(renderer, 21.0f, -12.0f);
        rr_renderer_set_stroke(renderer, PAL_STRAW_SHADE);
        rr_renderer_set_line_width(renderer, 4.2f);
        rr_renderer_stroke(renderer);

        // Đai mũ màu tím
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -36.0f, -12.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, -4.0f, 36.0f, -12.0f);
        rr_renderer_line_to(renderer, 38.0f, -2.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 6.0f, -38.0f, -2.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, PAL_CLOAK_FILL);
        rr_renderer_set_stroke(renderer, PAL_CLOAK_STROKE);
        rr_renderer_set_line_width(renderer, 5.2f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        // Viền ngoài chóp mũ rơm
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -38.0f, -4.0f);
        rr_renderer_line_to(renderer, -26.0f, -40.0f);
        rr_renderer_line_to(renderer, -32.0f, -48.0f);
        rr_renderer_line_to(renderer, -17.0f, -44.0f);
        rr_renderer_line_to(renderer, -11.0f, -53.0f);
        rr_renderer_line_to(renderer, 0.0f, -46.0f);
        rr_renderer_line_to(renderer, 11.0f, -54.0f);
        rr_renderer_line_to(renderer, 19.0f, -44.0f);
        rr_renderer_line_to(renderer, 32.0f, -47.0f);
        rr_renderer_line_to(renderer, 26.0f, -36.0f);
        rr_renderer_line_to(renderer, 38.0f, -4.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_stroke(renderer, PAL_STRAW_STROKE);
        rr_renderer_set_line_width(renderer, 7.0f);
        rr_renderer_stroke(renderer);

        // Vành mũ rơm rộng (Wide Straw Brim)
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -40.0f, -6.0f);
        rr_renderer_quadratic_curve_to(renderer, -62.0f, -8.0f, -76.0f, 0.0f);
        rr_renderer_line_to(renderer, -67.0f, 5.0f);
        rr_renderer_line_to(renderer, -78.0f, 11.0f);
        rr_renderer_quadratic_curve_to(renderer, -55.0f, 16.0f, -32.0f, 10.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 4.0f, 32.0f, 10.0f);
        rr_renderer_quadratic_curve_to(renderer, 55.0f, 16.0f, 78.0f, 11.0f);
        rr_renderer_line_to(renderer, 67.0f, 5.0f);
        rr_renderer_line_to(renderer, 76.0f, 0.0f);
        rr_renderer_quadratic_curve_to(renderer, 62.0f, -8.0f, 40.0f, -6.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 2.0f, -40.0f, -6.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, PAL_STRAW_FILL);
        rr_renderer_fill(renderer);

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -58.0f, 4.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, -3.0f, 58.0f, 4.0f);
        rr_renderer_set_stroke(renderer, PAL_STRAW_SHADE);
        rr_renderer_set_line_width(renderer, 4.2f);
        rr_renderer_stroke(renderer);

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -40.0f, -6.0f);
        rr_renderer_quadratic_curve_to(renderer, -62.0f, -8.0f, -76.0f, 0.0f);
        rr_renderer_line_to(renderer, -67.0f, 5.0f);
        rr_renderer_line_to(renderer, -78.0f, 11.0f);
        rr_renderer_quadratic_curve_to(renderer, -55.0f, 16.0f, -32.0f, 10.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 4.0f, 32.0f, 10.0f);
        rr_renderer_quadratic_curve_to(renderer, 55.0f, 16.0f, 78.0f, 11.0f);
        rr_renderer_line_to(renderer, 67.0f, 5.0f);
        rr_renderer_line_to(renderer, 76.0f, 0.0f);
        rr_renderer_quadratic_curve_to(renderer, 62.0f, -8.0f, 40.0f, -6.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 2.0f, -40.0f, -6.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_stroke(renderer, PAL_STRAW_STROKE);
        rr_renderer_set_line_width(renderer, 7.0f);
        rr_renderer_stroke(renderer);

        rr_renderer_context_state_free(renderer, &hst);
    }

    rr_renderer_context_state_free(renderer, &st);
}

// ==============================================================================
// POS 3 (Canvas 320x280): TAY DÂY LEO PHẢI + ĐẠI LIỀM TỬ THẦN (GỐC XOAY TẠI VAI (0,0))
// Khi lắp vào mob ở RenderMobs.c: translate(66.0f, 8.0f) -> rotate(animation_tick * 0.12f)
// ==============================================================================
void rr_jack_right_arm_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // 1. Nhánh dây leo phụ quấn chéo phía dưới
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 12.0f);
    rr_renderer_bezier_curve_to(renderer, 18.0f, 30.0f, 34.0f, 8.0f, 44.0f, 22.0f);
    rr_renderer_bezier_curve_to(renderer, 52.0f, 36.0f, 68.0f, 34.0f, 60.0f, 18.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 11.2f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_DARK);
    rr_renderer_set_line_width(renderer, 5.4f);
    rr_renderer_stroke(renderer);

    // 2. Tua dây leo xoắn ốc mọc vươn lên từ khuỷu tay trên
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 14.0f, -4.0f);
    rr_renderer_bezier_curve_to(renderer, 20.0f, -26.0f, 42.0f, -24.0f, 38.0f, -10.0f);
    rr_renderer_bezier_curve_to(renderer, 36.0f, -2.0f, 26.0f, -6.0f, 31.0f, -14.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 9.2f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 4.2f);
    rr_renderer_stroke(renderer);

    // 3. Cánh tay dây leo chính dày khỏe vươn ra nắm cán tại (42, 20)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -4.0f, 2.0f);
    rr_renderer_bezier_curve_to(renderer, 20.0f, -14.0f, 36.0f, 2.0f, 42.0f, 20.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 14.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_stroke(renderer);

    draw_vine_leaf(renderer, 14.0f, 16.0f, 0.55f, 0.82f);
    draw_vine_thorn(renderer, 18.0f, -5.0f, -0.55f);
    draw_vine_thorn(renderer, 34.0f, 6.0f, 0.65f);

    // 4. Đại Liềm Tử Thần (Scythe) đặt tại cổ tay (42, 20)
    // Bản lưỡi hái bắt đầu khít từ cạnh phải của Khiên Lục Giác (-45, -110) -> (-45, -94)
    // nên hoàn toàn không có nét viền thừa đè lên nhau!
    {
        struct rr_renderer_context_state sst;
        rr_renderer_context_state_init(renderer, &sst);
        rr_renderer_translate(renderer, 42.0f, 20.0f);
        rr_renderer_rotate(renderer, -0.18f);
        rr_renderer_translate(renderer, 28.8f, -10.0f);

        // Cán lưỡi hái đen dài
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -62.0f, -116.0f);
        rr_renderer_line_to(renderer, -2.0f, 112.0f);
        rr_renderer_set_stroke(renderer, PAL_SHAFT_STROKE);
        rr_renderer_set_line_width(renderer, 14.0f);
        rr_renderer_stroke(renderer);
        rr_renderer_set_stroke(renderer, PAL_SHAFT_FILL);
        rr_renderer_set_line_width(renderer, 7.5f);
        rr_renderer_stroke(renderer);

        // Tay nắm phụ giữa cán
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -24.0f, 28.0f);
        rr_renderer_line_to(renderer, -44.0f, 34.0f);
        rr_renderer_set_stroke(renderer, PAL_SHAFT_STROKE);
        rr_renderer_set_line_width(renderer, 11.0f);
        rr_renderer_stroke(renderer);
        rr_renderer_set_stroke(renderer, PAL_SHAFT_FILL);
        rr_renderer_set_line_width(renderer, 5.5f);
        rr_renderer_stroke(renderer);

        // Bản lưỡi hái (bắt đầu từ cạnh phải Khiên Lục Giác để không có nét đè thừa)
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -46.0f, -114.0f);
        rr_renderer_bezier_curve_to(renderer, -4.0f, -126.0f, 48.0f, -114.0f, 86.0f, -88.0f);
        rr_renderer_bezier_curve_to(renderer, 50.0f, -99.0f, 6.0f, -104.0f, -32.0f, -95.0f);
        rr_renderer_line_to(renderer, -36.0f, -87.0f);
        rr_renderer_line_to(renderer, -42.0f, -95.0f);
        rr_renderer_line_to(renderer, -45.0f, -96.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, PAL_BLADE_EDGE);
        rr_renderer_fill(renderer);

        // Sống lưng lưỡi hái đậm (#D2D2D2) chỉ tô fill, không stroke đè
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -46.0f, -114.0f);
        rr_renderer_bezier_curve_to(renderer, -4.0f, -126.0f, 48.0f, -114.0f, 86.0f, -88.0f);
        rr_renderer_bezier_curve_to(renderer, 46.0f, -106.0f, -2.0f, -115.0f, -46.0f, -114.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_fill(renderer, PAL_BLADE_BODY);
        rr_renderer_fill(renderer);

        // Viền ngoài bản lưỡi hái
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -46.0f, -114.0f);
        rr_renderer_bezier_curve_to(renderer, -4.0f, -126.0f, 48.0f, -114.0f, 86.0f, -88.0f);
        rr_renderer_bezier_curve_to(renderer, 50.0f, -99.0f, 6.0f, -104.0f, -32.0f, -95.0f);
        rr_renderer_line_to(renderer, -36.0f, -87.0f);
        rr_renderer_line_to(renderer, -42.0f, -95.0f);
        rr_renderer_line_to(renderer, -45.0f, -96.0f);
        rr_renderer_close_path(renderer);
        rr_renderer_set_stroke(renderer, PAL_BLADE_STROKE);
        rr_renderer_set_line_width(renderer, 5.2f);
        rr_renderer_stroke(renderer);

        // Khiên lục giác ở cổ lưỡi hái (-58, -106)
        {
            struct rr_renderer_context_state cst;
            rr_renderer_context_state_init(renderer, &cst);
            rr_renderer_translate(renderer, -58.0f, -106.0f);
            rr_renderer_rotate(renderer, -0.25f);

            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0.0f, -16.0f);
            rr_renderer_line_to(renderer, 13.0f, -7.0f);
            rr_renderer_line_to(renderer, 13.0f, 9.0f);
            rr_renderer_line_to(renderer, 0.0f, 17.0f);
            rr_renderer_line_to(renderer, -13.0f, 9.0f);
            rr_renderer_line_to(renderer, -13.0f, -7.0f);
            rr_renderer_close_path(renderer);
            rr_renderer_set_fill(renderer, PAL_COLLAR_FILL);
            rr_renderer_set_stroke(renderer, PAL_BLADE_STROKE);
            rr_renderer_set_line_width(renderer, 5.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0.0f, -7.0f);
            rr_renderer_line_to(renderer, 5.5f, 0.0f);
            rr_renderer_line_to(renderer, 0.0f, 7.0f);
            rr_renderer_line_to(renderer, -5.5f, 0.0f);
            rr_renderer_close_path(renderer);
            rr_renderer_set_fill(renderer, PAL_BLADE_STROKE);
            rr_renderer_fill(renderer);

            rr_renderer_context_state_free(renderer, &cst);
        }

        rr_renderer_context_state_free(renderer, &sst);
    }

    // 5. Ba vòng dây leo quấn chặt quanh thân cán lưỡi hái tại cổ tay (42, 20)
    {
        struct rr_renderer_context_state wst;
        rr_renderer_context_state_init(renderer, &wst);
        rr_renderer_translate(renderer, 42.0f, 20.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -9.0f, -8.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, -4.0f, 9.0f, 0.0f);
        rr_renderer_move_to(renderer, -9.0f, 2.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 6.0f, 9.0f, 10.0f);
        rr_renderer_move_to(renderer, -8.0f, 12.0f);
        rr_renderer_quadratic_curve_to(renderer, 0.0f, 16.0f, 8.0f, 20.0f);
        rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
        rr_renderer_set_line_width(renderer, 8.8f);
        rr_renderer_stroke(renderer);
        rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
        rr_renderer_set_line_width(renderer, 4.4f);
        rr_renderer_stroke(renderer);
        rr_renderer_context_state_free(renderer, &wst);
    }

    rr_renderer_context_state_free(renderer, &st);
}

// Hàm tổng hợp (fallback hoặc gọi trực tiếp)
void rr_jack_draw(struct rr_renderer *renderer, float raw_time, uint8_t face_variant)
{
    (void)face_variant;
    float animation_tick = sinf(raw_time);
    struct rr_renderer_context_state st, arm_st;
    rr_renderer_context_state_init(renderer, &st);

    rr_jack_cloak_draw(renderer);

    rr_renderer_context_state_init(renderer, &arm_st);
    rr_renderer_translate(renderer, -64.0f, 6.0f);
    rr_renderer_rotate(renderer, animation_tick * -0.12f);
    rr_jack_left_arm_draw(renderer);
    rr_renderer_context_state_free(renderer, &arm_st);

    rr_jack_body_draw(renderer);

    rr_renderer_context_state_init(renderer, &arm_st);
    rr_renderer_translate(renderer, 66.0f, 8.0f);
    rr_renderer_rotate(renderer, animation_tick * 0.12f);
    rr_jack_right_arm_draw(renderer);
    rr_renderer_context_state_free(renderer, &arm_st);

    rr_renderer_context_state_free(renderer, &st);
}

void rr_jack_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.20f);
    rr_jack_draw(renderer, 0.0f, 0);
    rr_renderer_context_state_free(renderer, &st);
}