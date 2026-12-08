#include <Client/Renderer/RenderWitchNPC.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Game.h>
#include <Shared/Component/PlayerInfo.h>
#include <Shared/Component/Physical.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define PAL_PUMPKIN_FILL    0xfffa8136
#define PAL_PUMPKIN_SHADE   0xffe56e24
#define PAL_PUMPKIN_STROKE  0xffba5c21
#define PAL_CAVITY_WALL     0xff7a3512
#define PAL_CAVITY_DEEP     0xff2d1408
#define PAL_CARVE_GLOW      0xffffe14a
#define PAL_CARVE_RIM       0xff78310e
#define PAL_STEM_FILL       0xff63b325
#define PAL_STEM_DARK       0xff4f941c
#define PAL_STEM_STROKE     0xff3b6916
#define PAL_CAULDRON_FILL   0xff4e3170
#define PAL_CAULDRON_BEVEL  0xff603d8a
#define PAL_CAULDRON_DARK   0xff392254
#define PAL_CAULDRON_STROKE 0xff2e1b45
#define PAL_WOOD_FILL       0xff7a4924
#define PAL_WOOD_SHADE      0xff5e3619
#define PAL_WOOD_STROKE     0xff4a2a12
#define PAL_MAGIC_GREEN     0xff7eef6d
#define PAL_MAGIC_GREEN_LT  0xffc9ffba
#define PAL_MAGIC_GREEN_STR 0xff439936
#define PAL_MAGIC_PURPLE    0xffb359ff
#define PAL_MAGIC_PURP_STR  0xff61229e
#define PAL_STONE_BORDER    0xff5a6572
#define PAL_STONE_BEVEL     0xff9ca8b5
#define PAL_STONE_FACE      0xff808d9b
#define PAL_STONE_DARK      0xff687482
#define PAL_BONE_FILL       0xffcccccc
#define PAL_BONE_STROKE     0xffaaaaaa
#define PAL_BLOOD_VINE_FILL 0xffad1717
#define PAL_BLOOD_VINE_STR  0xff8e1616
#define PAL_BLOOD_VINE_DK   0xff781212

// ==============================================================================
// 1. DÂY LEO MÁU & GAI NHỌN / LÁ DÂY LEO
// ==============================================================================
static void draw_blood_vine_thorn(struct rr_renderer *r, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, sc);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -4.2f, 0.0f);
    rr_renderer_quadratic_curve_to(r, -1.0f, -6.5f, 2.2f, -11.0f);
    rr_renderer_quadratic_curve_to(r, 3.5f, -5.0f, 4.2f, 0.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_BLOOD_VINE_FILL);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, PAL_BLOOD_VINE_STR);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &state);
}

static void draw_blood_vine_leaf(struct rr_renderer *r, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, sc);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, 0.0f);
    rr_renderer_quadratic_curve_to(r, 11.0f, -10.0f, 22.0f, -2.0f);
    rr_renderer_quadratic_curve_to(r, 14.0f, 8.0f, 0.0f, 0.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_BLOOD_VINE_FILL);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, PAL_BLOOD_VINE_STR);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &state);
}

static void stroke_blood_vine_path(struct rr_renderer *r, float outer_w, float inner_w, uint32_t inner_col)
{
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);
    rr_renderer_set_line_width(r, outer_w);
    rr_renderer_set_stroke(r, PAL_BLOOD_VINE_STR);
    rr_renderer_stroke(r);
    rr_renderer_set_line_width(r, inner_w);
    rr_renderer_set_stroke(r, inner_col);
    rr_renderer_stroke(r);
}

// ==============================================================================
// 2. NGUYÊN LIỆU ĐỘC DƯỢC & MOB BÍ NGÔ GAME 1:1
// ==============================================================================
static void draw_spooky_eyeball(struct rr_renderer *r, float x, float y, float look_x, float look_y, float sc)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, x, y);
    rr_renderer_scale(r, sc);

    // Whites of eyeball
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0.0f, 0.0f, 8.5f);
    rr_renderer_set_fill(r, 0xfffff8eb);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.6f);
    rr_renderer_set_stroke(r, 0xff4a2a12);
    rr_renderer_stroke(r);

    // Red veins
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_set_stroke(r, 0xffde1f1f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -7.0f, -2.0f);
    rr_renderer_quadratic_curve_to(r, -4.0f, 0.0f, -3.0f, -3.0f);
    rr_renderer_move_to(r, 6.0f, 3.0f);
    rr_renderer_quadratic_curve_to(r, 3.0f, 2.0f, 4.0f, 5.0f);
    rr_renderer_stroke(r);

    // Iris
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, look_x, look_y, 4.2f);
    rr_renderer_set_fill(r, PAL_MAGIC_PURPLE);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.2f);
    rr_renderer_set_stroke(r, PAL_MAGIC_PURP_STR);
    rr_renderer_stroke(r);

    // Pupil slit
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, look_x, look_y, 1.3f, 2.8f);
    rr_renderer_set_fill(r, 0xff1b162a);
    rr_renderer_fill(r);

    // White reflection glint
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, look_x - 1.4f, look_y - 1.4f, 1.2f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill(r);

    rr_renderer_context_state_free(r, &state);
}

static void draw_toxic_mushroom(struct rr_renderer *r, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, sc);

    // Mushroom stalk
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -3.5f, 0.0f);
    rr_renderer_quadratic_curve_to(r, -4.0f, 8.0f, -2.0f, 11.0f);
    rr_renderer_line_to(r, 3.0f, 11.0f);
    rr_renderer_quadratic_curve_to(r, 4.5f, 8.0f, 3.5f, 0.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xfff5f0e6);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.4f);
    rr_renderer_set_stroke(r, 0xff9e9589);
    rr_renderer_stroke(r);

    // Poisonous purple cap
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -11.0f, 1.0f);
    rr_renderer_bezier_curve_to(r, -12.0f, -10.0f, 12.0f, -10.0f, 11.0f, 1.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, 4.0f, -11.0f, 1.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff861fde);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.6f);
    rr_renderer_set_stroke(r, 0xff5e149e);
    rr_renderer_stroke(r);

    // Neon green glowing spores
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -4.5f, -3.2f, 2.1f);
    rr_renderer_arc(r, 3.8f, -4.0f, 1.8f);
    rr_renderer_arc(r, 0.5f, -1.2f, 1.5f);
    rr_renderer_set_fill(r, PAL_MAGIC_GREEN);
    rr_renderer_fill(r);

    rr_renderer_context_state_free(r, &state);
}

static void draw_floating_bone(struct rr_renderer *r, float x, float y, float rot, float sc)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, x, y);
    rr_renderer_rotate(r, rot);
    rr_renderer_scale(r, sc);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -14.0f, -5.0f);
    rr_renderer_line_to(r, 14.0f, -5.0f);
    rr_renderer_arc(r, 16.0f, -6.0f, 6.0f);
    rr_renderer_arc(r, 16.0f, 6.0f, 6.0f);
    rr_renderer_line_to(r, -14.0f, 5.0f);
    rr_renderer_arc(r, -16.0f, 6.0f, 6.0f);
    rr_renderer_arc(r, -16.0f, -6.0f, 6.0f);
    rr_renderer_close_path(r);

    rr_renderer_set_fill(r, 0xfff5f0e6);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, 0xff9e9589);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &state);
}

static void draw_game_pumpkin_mob(struct rr_renderer *r, float x, float y, float sc, uint8_t glowing, float time_sec)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, x, y);
    rr_renderer_scale(r, sc);

    float leaf_sway = sinf(time_sec * 3.2f) * 0.06f;

    // Stem curl
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -8.0f, -48.0f);
    rr_renderer_bezier_curve_to(r, -28.0f, -64.0f, -44.0f, -50.0f, -36.0f, -38.0f);
    rr_renderer_bezier_curve_to(r, -30.0f, -30.0f, -20.0f, -38.0f, -27.0f, -46.0f);
    rr_renderer_set_line_width(r, 9.5f);
    rr_renderer_set_stroke(r, 0xff42761a);
    rr_renderer_stroke(r);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, 0xff63b325);
    rr_renderer_stroke(r);

    // Main wooden stem
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -14.0f, -45.0f);
    rr_renderer_quadratic_curve_to(r, -10.0f, -70.0f, 7.0f, -80.0f);
    rr_renderer_quadratic_curve_to(r, 17.0f, -83.0f, 21.0f, -73.0f);
    rr_renderer_quadratic_curve_to(r, 11.0f, -62.0f, 14.0f, -45.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, -38.0f, -14.0f, -45.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff63b325);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 7.0f);
    rr_renderer_set_stroke(r, 0xff42761a);
    rr_renderer_stroke(r);

    // Swaying sprout leaf
    struct rr_renderer_context_state lf_st;
    rr_renderer_context_state_init(r, &lf_st);
    rr_renderer_translate(r, 13.0f, -48.0f);
    rr_renderer_rotate(r, 0.28f + leaf_sway);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, 0.0f);
    rr_renderer_quadratic_curve_to(r, 16.0f, -15.0f, 31.0f, -6.0f);
    rr_renderer_quadratic_curve_to(r, 24.0f, 7.0f, 13.0f, 9.0f);
    rr_renderer_quadratic_curve_to(r, 5.0f, 8.0f, 0.0f, 0.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff63b325);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 6.0f);
    rr_renderer_set_stroke(r, 0xff42761a);
    rr_renderer_stroke(r);
    rr_renderer_context_state_free(r, &lf_st);

    // Pumpkin 3-lobe Hull
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -48.0f);
    rr_renderer_bezier_curve_to(r, 18.0f, -56.0f, 52.0f, -54.0f, 68.0f, -28.0f);
    rr_renderer_bezier_curve_to(r, 83.0f, -2.0f, 80.0f, 32.0f, 58.0f, 48.0f);
    rr_renderer_bezier_curve_to(r, 41.0f, 58.0f, 19.0f, 54.0f, 0.0f, 50.0f);
    rr_renderer_bezier_curve_to(r, -19.0f, 54.0f, -41.0f, 58.0f, -58.0f, 48.0f);
    rr_renderer_bezier_curve_to(r, -80.0f, 32.0f, -83.0f, -2.0f, -68.0f, -28.0f);
    rr_renderer_bezier_curve_to(r, -52.0f, -54.0f, -18.0f, -56.0f, 0.0f, -48.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_PUMPKIN_FILL);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 7.4f);
    rr_renderer_set_stroke(r, PAL_PUMPKIN_STROKE);
    rr_renderer_stroke(r);

    // Rib grooves
    for (int dir = -1; dir <= 1; dir += 2)
    {
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, (float)dir * 24.0f, -47.0f);
        rr_renderer_bezier_curve_to(r, (float)dir * 40.0f, -18.0f, (float)dir * 40.0f, 20.0f, (float)dir * 26.0f, 44.0f);
        rr_renderer_set_line_width(r, 6.8f);
        rr_renderer_set_stroke(r, PAL_PUMPKIN_STROKE);
        rr_renderer_stroke(r);
    }

    // Carved Face
    float blink_wave = sinf(time_sec * 2.4f);
    float blink = (blink_wave > 0.95f) ? (1.0f - blink_wave) * 15.0f : 1.0f;
    if (blink < 0.15f) blink = 0.15f;

    // Triangular Eyes
    for (int dir = -1; dir <= 1; dir += 2)
    {
        struct rr_renderer_context_state eye_st;
        rr_renderer_context_state_init(r, &eye_st);
        rr_renderer_translate(r, (float)dir * 25.0f, -11.0f);
        rr_renderer_rotate(r, (float)dir * 0.14f);
        rr_renderer_scale2(r, 1.0f, blink);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, (float)-dir * 13.0f, 6.0f);
        rr_renderer_line_to(r, (float)-dir * 2.0f, -13.0f);
        rr_renderer_line_to(r, (float)dir * 14.0f, 4.0f);
        rr_renderer_quadratic_curve_to(r, 0.0f, 9.0f, (float)-dir * 13.0f, 6.0f);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, glowing ? PAL_CARVE_GLOW : PAL_CAVITY_DEEP);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 4.5f);
        rr_renderer_set_stroke(r, PAL_CARVE_RIM);
        rr_renderer_stroke(r);

        rr_renderer_context_state_free(r, &eye_st);
    }

    // Triangular Nose
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0.0f, -3.0f);
    rr_renderer_line_to(r, 7.0f, 8.0f);
    rr_renderer_line_to(r, -7.0f, 8.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, glowing ? PAL_CARVE_GLOW : PAL_CAVITY_DEEP);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, PAL_CARVE_RIM);
    rr_renderer_stroke(r);

    // Zig-zag grinning mouth
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -38.0f, 12.0f);
    rr_renderer_line_to(r, -24.0f, 19.0f);
    rr_renderer_line_to(r, -18.0f, 13.0f);
    rr_renderer_line_to(r, -9.0f, 20.0f);
    rr_renderer_line_to(r, 0.0f, 14.0f);
    rr_renderer_line_to(r, 9.0f, 20.0f);
    rr_renderer_line_to(r, 18.0f, 13.0f);
    rr_renderer_line_to(r, 24.0f, 19.0f);
    rr_renderer_line_to(r, 38.0f, 12.0f);
    rr_renderer_quadratic_curve_to(r, 30.0f, 34.0f, 18.0f, 35.0f);
    rr_renderer_line_to(r, 12.0f, 27.0f);
    rr_renderer_line_to(r, 5.0f, 36.0f);
    rr_renderer_line_to(r, -5.0f, 36.0f);
    rr_renderer_line_to(r, -12.0f, 27.0f);
    rr_renderer_line_to(r, -18.0f, 35.0f);
    rr_renderer_quadratic_curve_to(r, -30.0f, 34.0f, -38.0f, 12.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, glowing ? PAL_CARVE_GLOW : PAL_CAVITY_DEEP);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.5f);
    rr_renderer_set_stroke(r, PAL_CARVE_RIM);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &state);
}

// ==============================================================================
// 3. CÂY CỔ THỤ HALLOWEEN & NGÔI NHÀ PHÙ THỦY KHỔNG LỒ (3.0x SCALE)
// ==============================================================================
static void draw_dead_tree(struct rr_renderer *r, float tx, float ty, uint8_t flip, float sway, float t)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, tx, ty);
    if (flip)
        rr_renderer_scale2(r, -1.0f, 1.0f);

    // Pass 1: Outer dark border
    rr_renderer_set_stroke(r, 0xff180e1c);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_line_join(r, 1);

    // Roots
    rr_renderer_set_line_width(r, 14.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, 4);
    rr_renderer_quadratic_curve_to(r, -18, 12, -34, 22);
    rr_renderer_move_to(r, 0, 4);
    rr_renderer_quadratic_curve_to(r, 0, 16, 4, 26);
    rr_renderer_move_to(r, 0, 4);
    rr_renderer_quadratic_curve_to(r, 18, 12, 36, 20);
    rr_renderer_stroke(r);

    // Trunk
    rr_renderer_set_line_width(r, 26.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, 8);
    rr_renderer_quadratic_curve_to(r, -14, -55, -4, -115);
    rr_renderer_stroke(r);

    // Main Branch 1
    rr_renderer_set_line_width(r, 18.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -4, -115);
    rr_renderer_quadratic_curve_to(r, -26, -170, -42 + sway * 0.4f, -230);
    rr_renderer_stroke(r);

    // Branch 1 twigs
    rr_renderer_set_line_width(r, 10.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -42 + sway * 0.4f, -230);
    rr_renderer_quadratic_curve_to(r, -60, -255, -72 + sway * 0.6f, -285);
    rr_renderer_move_to(r, -42 + sway * 0.4f, -230);
    rr_renderer_quadratic_curve_to(r, -34, -265, -30 + sway * 0.5f, -295);
    rr_renderer_stroke(r);

    // Main Branch 2
    rr_renderer_set_line_width(r, 17.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -4, -115);
    rr_renderer_quadratic_curve_to(r, 24, -165, 48 + sway * 0.5f, -220);
    rr_renderer_stroke(r);

    // Branch 2 twigs
    rr_renderer_set_line_width(r, 9.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 48 + sway * 0.5f, -220);
    rr_renderer_quadratic_curve_to(r, 42, -255, 36 + sway * 0.6f, -285);
    rr_renderer_move_to(r, 48 + sway * 0.5f, -220);
    rr_renderer_quadratic_curve_to(r, 72, -245, 88 + sway * 0.7f, -265);
    rr_renderer_stroke(r);

    // Lower side branch
    rr_renderer_set_line_width(r, 13.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -10, -90);
    rr_renderer_quadratic_curve_to(r, -45, -105, -75, -98);
    rr_renderer_stroke(r);

    // Pass 2: Inner Wood
    rr_renderer_set_stroke(r, 0xff3e2514);
    rr_renderer_set_line_width(r, 18.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, 8);
    rr_renderer_quadratic_curve_to(r, -14, -55, -4, -115);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 11.5f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -4, -115);
    rr_renderer_quadratic_curve_to(r, -26, -170, -42 + sway * 0.4f, -230);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 11.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -4, -115);
    rr_renderer_quadratic_curve_to(r, 24, -165, 48 + sway * 0.5f, -220);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 8.0f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -10, -90);
    rr_renderer_quadratic_curve_to(r, -45, -105, -75, -98);
    rr_renderer_stroke(r);

    // Cobweb between branches
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_set_stroke(r, 0x55d7d7eb);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -42 + sway * 0.4f, -230);
    rr_renderer_line_to(r, 48 + sway * 0.5f, -220);
    rr_renderer_move_to(r, -4, -115);
    rr_renderer_line_to(r, 0, -225);
    rr_renderer_stroke(r);

    // Blood vine on trunk
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -18, 14);
    rr_renderer_bezier_curve_to(r, -6, -25, 12, -50, -4, -80);
    rr_renderer_bezier_curve_to(r, -18, -105, -12, -140, -28, -175);
    stroke_blood_vine_path(r, 7.5f, 3.4f, PAL_BLOOD_VINE_FILL);

    draw_blood_vine_thorn(r, 8, -55, 0.45f, 0.85f);
    draw_blood_vine_leaf(r, -16, -110, -0.65f, 0.80f);

    // Hanging Mob Pumpkin lantern swinging from lower branch
    float rope_sway = sinf(t * 2.2f + (flip ? 1.0f : 0.0f)) * 0.12f;
    struct rr_renderer_context_state p_st;
    rr_renderer_context_state_init(r, &p_st);
    rr_renderer_translate(r, -75, -98);
    rr_renderer_rotate(r, rope_sway);

    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, 0xff7a5836);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, 0);
    rr_renderer_line_to(r, 0, 22);
    rr_renderer_stroke(r);

    draw_game_pumpkin_mob(r, 0, 36, 0.28f, 1, t);
    rr_renderer_context_state_free(r, &p_st);

    rr_renderer_context_state_free(r, &state);
}

static void draw_witch_cottage(struct rr_renderer *r, float t)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);

    // 1. Foundation Cobblestone Base
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -320, 52);
    rr_renderer_line_to(r, 320, 52);
    rr_renderer_line_to(r, 310, 80);
    rr_renderer_line_to(r, -310, 80);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff221a2c);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 6.4f);
    rr_renderer_set_stroke(r, 0xff120d18);
    rr_renderer_stroke(r);

    // Vertical mortar joints
    float base_xs[11] = {-270, -215, -160, -105, -50, 0, 50, 105, 160, 215, 270};
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_set_stroke(r, 0xff120d18);
    for (int i = 0; i < 11; ++i)
    {
        float bx = base_xs[i];
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, bx, 52);
        rr_renderer_line_to(r, bx + (bx < 0 ? -4 : 4), 80);
        rr_renderer_stroke(r);
    }

    // Stone Steps
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -60, 56);
    rr_renderer_line_to(r, 60, 56);
    rr_renderer_line_to(r, 68, 76);
    rr_renderer_line_to(r, -68, 76);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff2c2238);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, 0xff120d18);
    rr_renderer_stroke(r);

    // 2. Ground Floor Timber Walls
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -290, 52);
    rr_renderer_line_to(r, -280, -42);
    rr_renderer_line_to(r, 280, -42);
    rr_renderer_line_to(r, 290, 52);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff2a1e3c);
    rr_renderer_fill(r);

    // Horizontal planks
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_stroke(r, 0xff1b1327);
    for (float wy = -25.0f; wy <= 45.0f; wy += 20.0f)
    {
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -286, wy);
        rr_renderer_line_to(r, 286, wy);
        rr_renderer_stroke(r);
    }

    // Cross beams on ground floor
    rr_renderer_set_line_width(r, 6.0f);
    rr_renderer_set_stroke(r, 0xff150e20);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -285, 52); rr_renderer_line_to(r, -140, -42);
    rr_renderer_move_to(r, -140, 52); rr_renderer_line_to(r, -285, -42);
    rr_renderer_move_to(r, 140, 52);  rr_renderer_line_to(r, 285, -42);
    rr_renderer_move_to(r, 285, 52);  rr_renderer_line_to(r, 140, -42);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 6.8f);
    rr_renderer_set_stroke(r, 0xff120d18);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -290, 52);
    rr_renderer_line_to(r, -280, -42);
    rr_renderer_line_to(r, 280, -42);
    rr_renderer_line_to(r, 290, 52);
    rr_renderer_close_path(r);
    rr_renderer_stroke(r);

    // 3. Arched Oak Doorway
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -40, 54);
    rr_renderer_line_to(r, -40, -18);
    rr_renderer_quadratic_curve_to(r, 0, -48, 40, -18);
    rr_renderer_line_to(r, 40, 54);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff3e200d);
    rr_renderer_fill(r);

    // Vertical oak planks
    rr_renderer_set_line_width(r, 2.2f);
    rr_renderer_set_stroke(r, 0xff281308);
    for (float dx = -24.0f; dx <= 24.0f; dx += 16.0f)
    {
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, dx, -28);
        rr_renderer_line_to(r, dx, 54);
        rr_renderer_stroke(r);
    }

    // Hinges & glowing gold knob
    rr_renderer_set_fill(r, 0xff120d18);
    rr_renderer_fill_rect(r, -38, -4, 18, 5.5f);
    rr_renderer_fill_rect(r, -38, 32, 18, 5.5f);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 20, 16, 5.5f);
    rr_renderer_set_fill(r, PAL_CARVE_GLOW);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_stroke(r, 0xff120d18);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 6.4f);
    rr_renderer_set_stroke(r, 0xff1e0e05);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -40, 54);
    rr_renderer_line_to(r, -40, -18);
    rr_renderer_quadratic_curve_to(r, 0, -48, 40, -18);
    rr_renderer_line_to(r, 40, 54);
    rr_renderer_close_path(r);
    rr_renderer_stroke(r);

    // 4. Two Gothic Windows with Jack-o'-Lantern warm glow
    float win_xs[2] = {-175.0f, 175.0f};
    for (int i = 0; i < 2; ++i)
    {
        float wx = win_xs[i];
        // Outer glow
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, wx, -8, 48);
        rr_renderer_set_fill(r, 0x33ffe14a);
        rr_renderer_fill(r);

        // Gothic window frame
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, wx - 32, 28);
        rr_renderer_line_to(r, wx - 32, -22);
        rr_renderer_quadratic_curve_to(r, wx, -54, wx + 32, -22);
        rr_renderer_line_to(r, wx + 32, 28);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, PAL_CARVE_GLOW);
        rr_renderer_fill(r);

        // Orange core
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, wx - 25, 24);
        rr_renderer_line_to(r, wx - 25, -18);
        rr_renderer_quadratic_curve_to(r, wx, -44, wx + 25, -18);
        rr_renderer_line_to(r, wx + 25, 24);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, PAL_PUMPKIN_FILL);
        rr_renderer_fill(r);

        // Window mullions
        rr_renderer_set_line_width(r, 4.8f);
        rr_renderer_set_stroke(r, 0xff170e22);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, wx, -48);
        rr_renderer_line_to(r, wx, 28);
        rr_renderer_move_to(r, wx - 32, -4);
        rr_renderer_line_to(r, wx + 32, -4);
        rr_renderer_stroke(r);

        rr_renderer_set_line_width(r, 6.6f);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, wx - 32, 28);
        rr_renderer_line_to(r, wx - 32, -22);
        rr_renderer_quadratic_curve_to(r, wx, -54, wx + 32, -22);
        rr_renderer_line_to(r, wx + 32, 28);
        rr_renderer_close_path(r);
        rr_renderer_stroke(r);
    }

    // 5. Upper Floor Overhang
    float brk_xs[7] = {-295, -200, -100, 0, 100, 200, 295};
    rr_renderer_set_fill(r, 0xff1d1226);
    rr_renderer_set_stroke(r, 0xff120d18);
    rr_renderer_set_line_width(r, 4.0f);
    for (int b = 0; b < 7; ++b)
    {
        float bx = brk_xs[b];
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, bx - 6, -38);
        rr_renderer_line_to(r, bx + 6, -38);
        rr_renderer_line_to(r, bx + 4, -54);
        rr_renderer_line_to(r, bx - 4, -54);
        rr_renderer_close_path(r);
        rr_renderer_fill(r);
        rr_renderer_stroke(r);
    }

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -305, -42);
    rr_renderer_line_to(r, -295, -125);
    rr_renderer_line_to(r, 295, -125);
    rr_renderer_line_to(r, 305, -42);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff322346);
    rr_renderer_fill(r);

    // Cross braces upper floor
    rr_renderer_set_line_width(r, 6.4f);
    rr_renderer_set_stroke(r, 0xff180f25);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -295, -42); rr_renderer_line_to(r, -150, -125);
    rr_renderer_move_to(r, -150, -42); rr_renderer_line_to(r, -295, -125);
    rr_renderer_move_to(r, 0, -42);    rr_renderer_line_to(r, 150, -125);
    rr_renderer_move_to(r, 150, -42);  rr_renderer_line_to(r, 0, -125);
    rr_renderer_move_to(r, 150, -42);  rr_renderer_line_to(r, 295, -125);
    rr_renderer_move_to(r, 295, -42);  rr_renderer_line_to(r, 150, -125);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 7.2f);
    rr_renderer_set_stroke(r, 0xff120d18);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -305, -42);
    rr_renderer_line_to(r, -295, -125);
    rr_renderer_line_to(r, 295, -125);
    rr_renderer_line_to(r, 305, -42);
    rr_renderer_close_path(r);
    rr_renderer_stroke(r);

    // 6. Crooked Chimney with Purple & Green mystic smoke
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 125, -118);
    rr_renderer_line_to(r, 118, -295);
    rr_renderer_line_to(r, 168, -304);
    rr_renderer_line_to(r, 176, -110);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff444c58);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 7.0f);
    rr_renderer_set_stroke(r, 0xff1c2128);
    rr_renderer_stroke(r);

    // Chimney cap
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, 112, -310, 62, 18, 4);
    rr_renderer_set_fill(r, 0xff303640);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.8f);
    rr_renderer_set_stroke(r, 0xff1c2128);
    rr_renderer_stroke(r);

    // Smoke puffs
    for (int sm = 0; sm < 6; ++sm)
    {
        float sm_phase = t * 1.5f + (float)sm * 1.25f;
        float progress = fmodf(sm_phase, 5.5f) / 5.5f;
        float sx = 143.0f + sinf(sm_phase * 1.8f) * (20.0f + progress * 38.0f);
        float sy = -320.0f - progress * 105.0f;
        float sr = 10.0f + progress * 26.0f;
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, sx, sy, sr);
        rr_renderer_set_fill(r, (sm % 2 == 0) ? 0x66b359ff : 0x557eef6d);
        rr_renderer_fill(r);
    }

    // 7. Curved Spire Witch Roof (Curved peak with gold celestial orb)
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -335, -115);
    rr_renderer_bezier_curve_to(r, -220, -165, -115, -255, -35, -375);
    rr_renderer_quadratic_curve_to(r, -22, -390, -8, -380);
    rr_renderer_quadratic_curve_to(r, -18, -355, -4, -332);
    rr_renderer_bezier_curve_to(r, 105, -265, 220, -175, 335, -115);
    rr_renderer_bezier_curve_to(r, 220, -138, -220, -138, -335, -115);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff52337a);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 9.0f);
    rr_renderer_set_stroke(r, 0xff1a0e28);
    rr_renderer_stroke(r);

    // Roof shingle ridges
    rr_renderer_set_line_width(r, 4.8f);
    rr_renderer_set_stroke(r, 0xff361d52);
    for (int r_idx = 0; r_idx < 5; ++r_idx)
    {
        float ry = -160.0f - (float)r_idx * 38.0f;
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -280.0f + (float)r_idx * 44.0f, ry + 28.0f);
        rr_renderer_quadratic_curve_to(r, -30.0f, ry - 22.0f, 280.0f - (float)r_idx * 44.0f, ry + 28.0f);
        rr_renderer_stroke(r);
    }

    // Gold Celestial Orb on Roof Peak
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -22, -386, 22.0f);
    rr_renderer_set_fill(r, 0x44ffe14a);
    rr_renderer_fill(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -22, -386, 11.5f);
    rr_renderer_set_fill(r, PAL_CARVE_GLOW);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_set_stroke(r, 0xff1a0e28);
    rr_renderer_stroke(r);

    // 8. Round Attic Dormer Window
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, -212, 26.0f);
    rr_renderer_set_fill(r, PAL_CARVE_GLOW);
    rr_renderer_fill(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, -212, 20.0f);
    rr_renderer_set_fill(r, PAL_PUMPKIN_FILL);
    rr_renderer_fill(r);

    rr_renderer_set_line_width(r, 4.6f);
    rr_renderer_set_stroke(r, 0xff1a0e28);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -26.0f, -212.0f); rr_renderer_line_to(r, 26.0f, -212.0f);
    rr_renderer_move_to(r, 0.0f, -238.0f);   rr_renderer_line_to(r, 0.0f, -186.0f);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, -212, 26.0f);
    rr_renderer_set_line_width(r, 6.6f);
    rr_renderer_stroke(r);

    // 9. Blood vines creeping up cottage walls & roof
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -285, 52);
    rr_renderer_bezier_curve_to(r, -255, 4, -215, -24, -220, -78);
    rr_renderer_bezier_curve_to(r, -225, -125, -195, -155, -170, -195);
    stroke_blood_vine_path(r, 12.0f, 6.0f, PAL_BLOOD_VINE_FILL);

    draw_blood_vine_thorn(r, -245, -10, -0.6f, 1.0f);
    draw_blood_vine_leaf(r, -220, -55, 0.7f, 0.95f);
    draw_blood_vine_thorn(r, -195, -145, 0.45f, 0.90f);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 280, 52);
    rr_renderer_bezier_curve_to(r, 250, 6, 210, -26, 215, -76);
    rr_renderer_bezier_curve_to(r, 220, -122, 190, -150, 165, -190);
    stroke_blood_vine_path(r, 12.0f, 6.0f, PAL_BLOOD_VINE_FILL);

    draw_blood_vine_thorn(r, 245, -10, 0.6f, 1.0f);
    draw_blood_vine_leaf(r, 210, -55, -0.7f, 0.95f);

    // 10. Porch Props: Mob Pumpkin on left porch, Witch's Broom on right wall
    draw_game_pumpkin_mob(r, -175, 54, 0.42f, 1, t);

    // Witch's flying broom leaning against right wall
    struct rr_renderer_context_state br_st;
    rr_renderer_context_state_init(r, &br_st);
    rr_renderer_translate(r, 165, 16);
    rr_renderer_rotate(r, 0.24f);

    rr_renderer_set_line_width(r, 8.0f);
    rr_renderer_set_stroke(r, PAL_WOOD_STROKE);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, -56);
    rr_renderer_line_to(r, 0, 40);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, PAL_WOOD_FILL);
    rr_renderer_stroke(r);

    // Broom straw bristle
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -10, 36);
    rr_renderer_line_to(r, -18, 64);
    rr_renderer_line_to(r, 18, 64);
    rr_renderer_line_to(r, 10, 36);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xffe8b849);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, 0xff875e16);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, PAL_BLOOD_VINE_STR);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -10, 40);
    rr_renderer_line_to(r, 10, 40);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &br_st);

    rr_renderer_context_state_free(r, &state);
}

// ==============================================================================
// 4. KHUÔN VIÊN SÂN LÁT ĐÁ & VÒNG PHÁP TRẬN MA THUẬT
// ==============================================================================
static void draw_witch_courtyard(struct rr_renderer *r, float t, uint8_t active)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);

    // 1. Ground mound
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 62, 235, 27);
    rr_renderer_set_fill(r, 0xff1b1425);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.2f);
    rr_renderer_set_stroke(r, 0xff100b18);
    rr_renderer_stroke(r);

    // 2. Cobblestone Flagstones (13 pavers with bevel highlight)
    struct { float x, y, rx, ry, rot; } pavers[13] = {
        { -195, 64, 16, 7.5f, -0.1f },
        { -155, 70, 18, 8.5f, 0.08f },
        { -115, 65, 15, 7.0f, -0.05f },
        {  -70, 74, 20, 9.0f, 0.04f },
        {  -25, 76, 18, 8.0f, -0.06f },
        {   25, 76, 18, 8.0f, 0.06f },
        {   70, 74, 20, 9.0f, -0.04f },
        {  115, 65, 15, 7.0f, 0.05f },
        {  155, 70, 18, 8.5f, -0.08f },
        {  195, 64, 16, 7.5f, 0.1f },
        {  -45, 56, 14, 6.5f, 0.12f },
        {    0, 54, 16, 7.0f, 0.0f },
        {   45, 56, 14, 6.5f, -0.12f }
    };

    for (int p = 0; p < 13; ++p)
    {
        struct rr_renderer_context_state pv_st;
        rr_renderer_context_state_init(r, &pv_st);
        rr_renderer_translate(r, pavers[p].x, pavers[p].y);
        rr_renderer_rotate(r, pavers[p].rot);

        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 0, 0, pavers[p].rx, pavers[p].ry);
        rr_renderer_set_fill(r, 0xff3e4652);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 3.6f);
        rr_renderer_set_stroke(r, 0xff222830);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, -pavers[p].rx * 0.28f, -pavers[p].ry * 0.25f,
                            pavers[p].rx * 0.38f, pavers[p].ry * 0.32f);
        rr_renderer_set_fill(r, 0xff5a6575);
        rr_renderer_fill(r);

        rr_renderer_context_state_free(r, &pv_st);
    }

    // 3. Alchemical Transmutation Circle
    float pulse = active ? (1.0f + sinf(t * 12.0f) * 0.15f) : (1.0f + sinf(t * 2.5f) * 0.08f);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 62, 94 * pulse, 24 * pulse);
    rr_renderer_set_fill(r, active ? 0x47b359ff : 0x22b359ff);
    rr_renderer_fill(r);

    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 62, 88, 22);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_stroke(r, active ? 0xffdf9cff : 0x88b359ff);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 62, 76, 18.5f);
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_set_stroke(r, active ? PAL_CARVE_GLOW : 0x55b359ff);
    rr_renderer_stroke(r);

    // Rotating Magic Runes
    for (int i = 0; i < 6; ++i)
    {
        float a = t * 0.25f + ((float)i * (float)M_PI * 2.0f) / 6.0f;
        float sx = cosf(a) * 82.0f;
        float sy = 62.0f + sinf(a) * 20.5f;
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, sx, sy, active ? 3.0f : 2.2f);
        rr_renderer_set_fill(r, active ? PAL_CARVE_GLOW : 0xffdf9cff);
        rr_renderer_fill(r);
    }

    rr_renderer_context_state_free(r, &state);
}

// ==============================================================================
// 5. NỘI THẤT & PHỤ KIỆN KHU VỰC NPC (HÀNG RÀO, ĐUỐC TÍM, BÀN ĐỘC DƯỢC, BIỂN HIỆU)
// ==============================================================================
static void draw_witch_props_and_furniture(struct rr_renderer *r, float t, uint8_t active)
{
    (void)active;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);

    // 1. Fence posts flanking courtyard
    struct { float x, y, h, rot; uint8_t torch; } posts[4] = {
        { -218, 32, 36, -0.05f, 1 },
        { -176, 38, 30,  0.04f, 0 },
        {  176, 38, 30, -0.04f, 0 },
        {  218, 32, 36,  0.05f, 1 }
    };

    // Horizontal rails left & right
    rr_renderer_set_line_width(r, 6.2f);
    rr_renderer_set_stroke(r, 0xff2a1808);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -222, 46); rr_renderer_line_to(r, -172, 49);
    rr_renderer_move_to(r, -220, 58); rr_renderer_line_to(r, -172, 60);
    rr_renderer_move_to(r,  172, 49); rr_renderer_line_to(r,  222, 46);
    rr_renderer_move_to(r,  172, 60); rr_renderer_line_to(r,  220, 58);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 3.4f);
    rr_renderer_set_stroke(r, 0xff5a3515);
    rr_renderer_stroke(r);

    for (int p = 0; p < 4; ++p)
    {
        struct rr_renderer_context_state pst;
        rr_renderer_context_state_init(r, &pst);
        rr_renderer_translate(r, posts[p].x, posts[p].y);
        rr_renderer_rotate(r, posts[p].rot);

        // Pointed post
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -6.5f, posts[p].h);
        rr_renderer_line_to(r, -6.5f, 0);
        rr_renderer_line_to(r, 0, -9.0f);
        rr_renderer_line_to(r, 6.5f, 0);
        rr_renderer_line_to(r, 6.5f, posts[p].h);
        rr_renderer_close_path(r);
        rr_renderer_set_fill(r, 0xff5a3515);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 3.6f);
        rr_renderer_set_stroke(r, 0xff2a1808);
        rr_renderer_stroke(r);

        // Blood vine on post
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, -7.0f, posts[p].h - 6.0f);
        rr_renderer_bezier_curve_to(r, 0, posts[p].h - 14.0f, 8.0f, posts[p].h - 10.0f, 4.0f, posts[p].h - 22.0f);
        stroke_blood_vine_path(r, 6.0f, 2.8f, PAL_BLOOD_VINE_FILL);

        // Purple mystic torch on outer posts
        if (posts[p].torch)
        {
            // Iron bracket
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, -8, -2);
            rr_renderer_line_to(r, 8, -2);
            rr_renderer_line_to(r, 6, -11);
            rr_renderer_line_to(r, -6, -11);
            rr_renderer_close_path(r);
            rr_renderer_set_fill(r, 0xff222832);
            rr_renderer_fill(r);
            rr_renderer_set_line_width(r, 2.4f);
            rr_renderer_set_stroke(r, 0xff12161d);
            rr_renderer_stroke(r);

            // Flickering violet flame
            float tf = sinf(t * 8.5f + (posts[p].x > 0 ? 1.5f : 0.0f)) * 2.0f;
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, -7, -10);
            rr_renderer_quadratic_curve_to(r, -10, -22, tf * 0.5f, -31.0f - fabsf(tf));
            rr_renderer_quadratic_curve_to(r, 10, -22, 7, -10);
            rr_renderer_close_path(r);
            rr_renderer_set_fill(r, 0xff8e24aa);
            rr_renderer_fill(r);
            rr_renderer_set_line_width(r, 2.2f);
            rr_renderer_set_stroke(r, 0xff4a148c);
            rr_renderer_stroke(r);

            // Light purple core
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, -4.5f, -10);
            rr_renderer_quadratic_curve_to(r, -6, -19, tf * 0.4f, -25);
            rr_renderer_quadratic_curve_to(r, 6, -19, 4.5f, -10);
            rr_renderer_close_path(r);
            rr_renderer_set_fill(r, 0xffdf9cff);
            rr_renderer_fill(r);

            // White flame heart
            rr_renderer_begin_path(r);
            rr_renderer_move_to(r, -2.2f, -10);
            rr_renderer_quadratic_curve_to(r, -2.5f, -15, 0, -18);
            rr_renderer_quadratic_curve_to(r, 2.5f, -15, 2.2f, -10);
            rr_renderer_close_path(r);
            rr_renderer_set_fill(r, 0xfffff8eb);
            rr_renderer_fill(r);
        }

        rr_renderer_context_state_free(r, &pst);
    }

    // 2. Signpost on Left (x = -178, y = 48)
    struct rr_renderer_context_state sgn_st;
    rr_renderer_context_state_init(r, &sgn_st);
    rr_renderer_translate(r, -178, 48);
    rr_renderer_rotate(r, -0.06f);

    rr_renderer_set_line_width(r, 7.0f);
    rr_renderer_set_stroke(r, 0xff2a1808);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, -28);
    rr_renderer_line_to(r, 0, 22);
    rr_renderer_stroke(r);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, 0xff5a3515);
    rr_renderer_stroke(r);

    // Hanging wooden board
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -22, -26, 44, 25, 4);
    rr_renderer_set_fill(r, 0xff6b421e);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.6f);
    rr_renderer_set_stroke(r, 0xff2a1808);
    rr_renderer_stroke(r);

    // Golden cauldron emblem on signpost
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, -13, 6.2f);
    rr_renderer_set_fill(r, PAL_CARVE_GLOW);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_set_stroke(r, 0xff2a1808);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, -13, 6.2f, 2.4f);
    rr_renderer_set_fill(r, PAL_MAGIC_GREEN);
    rr_renderer_fill(r);

    rr_renderer_context_state_free(r, &sgn_st);

    // 3. Alchemy Workbench on Right (x = 162, y = 54)
    struct rr_renderer_context_state tbl_st;
    rr_renderer_context_state_init(r, &tbl_st);
    rr_renderer_translate(r, 162, 54);

    // Table legs
    rr_renderer_set_line_width(r, 6.0f);
    rr_renderer_set_stroke(r, 0xff2a1808);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -18, -4); rr_renderer_line_to(r, -18, 16);
    rr_renderer_move_to(r,  18, -4); rr_renderer_line_to(r,  18, 16);
    rr_renderer_stroke(r);

    // Table top
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -24, -10, 48, 8, 2.5f);
    rr_renderer_set_fill(r, 0xff5a3515);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.4f);
    rr_renderer_set_stroke(r, 0xff2a1808);
    rr_renderer_stroke(r);

    // Ruby Flask
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -20, -10);
    rr_renderer_line_to(r, -8, -10);
    rr_renderer_line_to(r, -11.5f, -19);
    rr_renderer_line_to(r, -16.5f, -19);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xffff3838);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_set_stroke(r, 0xff8e1616);
    rr_renderer_stroke(r);

    // Violet Potion Orb
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -2.0f, -14.5f, 5.5f);
    rr_renderer_set_fill(r, PAL_MAGIC_PURPLE);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_set_stroke(r, PAL_MAGIC_PURP_STR);
    rr_renderer_stroke(r);

    // Open Spellbook
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 5, -8);
    rr_renderer_line_to(r, 5, -15);
    rr_renderer_quadratic_curve_to(r, 15, -18, 25, -15);
    rr_renderer_line_to(r, 25, -8);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xfff7eeda);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_set_stroke(r, 0xff3d2619);
    rr_renderer_stroke(r);

    // Toxic mushrooms below table
    draw_toxic_mushroom(r, -8, 12, -0.2f, 0.55f);
    draw_toxic_mushroom(r, 24, 13, 0.25f, 0.62f);

    rr_renderer_context_state_free(r, &tbl_st);

    rr_renderer_context_state_free(r, &state);
}

// ==============================================================================
// 6. PHÙ THỦY FLOWER (RenderFlower.c) ĐỨNG KHUẤY VẠC
// ==============================================================================
static void draw_witch_flower(struct rr_renderer *r, float t, float stir_x, float bob_y, uint8_t is_watching_up)
{
    float flower_scale = 1.18f;
    float witch_bob = sinf(t * 3.2f) * 1.8f;
    float head_tilt = stir_x * 0.003f + sinf(t * 2.8f) * 0.025f;

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, 0, -74.0f + witch_bob + bob_y * 0.25f);

    // 1. Purple Cloak & High Standing Collar
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -26, -2);
    rr_renderer_line_to(r, -46, -16);
    rr_renderer_quadratic_curve_to(r, -44, 6, -34, 18);
    rr_renderer_line_to(r, 34, 18);
    rr_renderer_quadratic_curve_to(r, 44, 6, 46, -16);
    rr_renderer_line_to(r, 26, -2);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff452369);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.5f);
    rr_renderer_set_stroke(r, 0xff2e1647);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -34, 10);
    rr_renderer_bezier_curve_to(r, -48, 22, -56, 36, -52, 52);
    rr_renderer_line_to(r, 52, 52);
    rr_renderer_bezier_curve_to(r, 56, 36, 48, 22, 34, 10);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xff583082);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.8f);
    rr_renderer_set_stroke(r, 0xff2e1647);
    rr_renderer_stroke(r);

    // Gold decorative brooch
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 25, 5.2f);
    rr_renderer_set_fill(r, PAL_CARVE_GLOW);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_set_stroke(r, 0xff2e1647);
    rr_renderer_stroke(r);

    // 2. Flower Head
    struct rr_renderer_context_state hd_st;
    rr_renderer_context_state_init(r, &hd_st);
    rr_renderer_rotate(r, head_tilt);
    rr_renderer_scale(r, flower_scale);

    // Body circle (r = 25, #FFE763)
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 25);
    rr_renderer_set_fill(r, 0xffffe763);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.4f);
    rr_renderer_set_stroke(r, 0xffcfbb50);
    rr_renderer_stroke(r);

    // Blush cheeks
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -13.5f, 4.5f, 4.2f, 2.5f);
    rr_renderer_ellipse(r,  13.5f, 4.5f, 4.2f, 2.5f);
    rr_renderer_set_fill(r, 0x55fa8136);
    rr_renderer_fill(r);

    // Eyes (-7, -5) & (7, -5)
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -7, -5, 3.25f, 6.5f);
    rr_renderer_ellipse(r,  7, -5, 3.25f, 6.5f);
    rr_renderer_set_fill(r, 0xff222222);
    rr_renderer_fill(r);

    // Looking pupil highlight
    float eye_x = is_watching_up ? 0.0f : fmaxf(-1.8f, fminf(1.8f, stir_x * 0.05f));
    float eye_y = is_watching_up ? -2.2f : 2.0f;
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -7.0f + eye_x, -5.0f + eye_y, 2.6f);
    rr_renderer_arc(r,  7.0f + eye_x, -5.0f + eye_y, 2.6f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill(r);

    // Eyebrows
    float brow_lift = is_watching_up ? -1.8f : 0.0f;
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -11.5f, -12.5f + brow_lift);
    rr_renderer_quadratic_curve_to(r, -7.0f, -11.2f + brow_lift, -3.2f, -9.8f);
    rr_renderer_move_to(r, 11.5f, -12.5f + brow_lift);
    rr_renderer_quadratic_curve_to(r, 7.0f, -11.2f + brow_lift, 3.2f, -9.8f);
    rr_renderer_stroke(r);

    // Smiling mouth
    float lerp_mouth = is_watching_up ? 15.2f : 13.5f;
    rr_renderer_set_line_width(r, 1.6f);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -6.2f, 10.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, lerp_mouth, 6.2f, 10.0f);
    rr_renderer_stroke(r);

    // 3. Pointed Witch Hat
    struct rr_renderer_context_state hat_st;
    rr_renderer_context_state_init(r, &hat_st);
    rr_renderer_translate(r, 0, -18.0f);
    rr_renderer_scale(r, 1.0f / flower_scale);

    // Hat Cone
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -26, 2);
    rr_renderer_bezier_curve_to(r, -22, -18, -12, -38, 6, -48);
    rr_renderer_bezier_curve_to(r, 20, -54, 34, -46, 38, -34);
    rr_renderer_bezier_curve_to(r, 26, -38, 16, -32, 14, -20);
    rr_renderer_quadratic_curve_to(r, 20, -10, 26, 2);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_CAULDRON_FILL);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.2f);
    rr_renderer_set_stroke(r, PAL_CAULDRON_STROKE);
    rr_renderer_stroke(r);

    // Hat Ribbon
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -26, -6);
    rr_renderer_quadratic_curve_to(r, 0, 1, 26, -6);
    rr_renderer_line_to(r, 27, 3);
    rr_renderer_quadratic_curve_to(r, 0, 10, -27, 3);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_BLOOD_VINE_FILL);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, PAL_BLOOD_VINE_STR);
    rr_renderer_stroke(r);

    // Hat Buckle
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -7.5f, -5.5f, 15.0f, 11.0f, 2.2f);
    rr_renderer_set_fill(r, PAL_CARVE_GLOW);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.4f);
    rr_renderer_set_stroke(r, PAL_PUMPKIN_STROKE);
    rr_renderer_stroke(r);

    // Hat Brim
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -46, 4);
    rr_renderer_bezier_curve_to(r, -24, -6, 24, -6, 46, 4);
    rr_renderer_bezier_curve_to(r, 52, 8, 42, 14, 26, 11);
    rr_renderer_quadratic_curve_to(r, 0, 5, -26, 11);
    rr_renderer_bezier_curve_to(r, -42, 14, -52, 8, -46, 4);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_CAULDRON_DARK);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 5.2f);
    rr_renderer_set_stroke(r, PAL_CAULDRON_STROKE);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &hat_st);
    rr_renderer_context_state_free(r, &hd_st);
    rr_renderer_context_state_free(r, &state);
}

// ==============================================================================
// 7. VẠC NẤU THUỐC, BẾP LỬA, MUÔI KHUẤY & NGUYÊN LIỆU NỔI
// ==============================================================================
static void draw_cauldron_transmuter(struct rr_renderer *r, float t, uint8_t craft_active,
                                     float stir_x, float bob_y, float shake_x, float jump_y,
                                     float flame_boost, float vine_pulse)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, 0, 18.0f);

    // 1. Hearth Stones (5 stones)
    struct { float x, y, rx, ry, rot; } hearth[5] = {
        { -62, 60, 14, 8, -0.2f },
        { -38, 68, 16, 9, -0.08f },
        {   0, 71, 18, 9,  0.0f },
        {  38, 68, 16, 9,  0.08f },
        {  62, 60, 14, 8,  0.2f }
    };
    for (int st = 0; st < 5; ++st)
    {
        struct rr_renderer_context_state s_st;
        rr_renderer_context_state_init(r, &s_st);
        rr_renderer_translate(r, hearth[st].x, hearth[st].y);
        rr_renderer_rotate(r, hearth[st].rot);

        rr_renderer_begin_path(r);
        rr_renderer_ellipse(r, 0, 0, hearth[st].rx, hearth[st].ry);
        rr_renderer_set_fill(r, PAL_STONE_FACE);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 4.8f);
        rr_renderer_set_stroke(r, PAL_STONE_BORDER);
        rr_renderer_stroke(r);

        rr_renderer_begin_path(r);
        rr_renderer_arc(r, -hearth[st].rx * 0.3f, -hearth[st].ry * 0.25f, hearth[st].rx * 0.35f);
        rr_renderer_set_fill(r, PAL_STONE_BEVEL);
        rr_renderer_fill(r);

        rr_renderer_context_state_free(r, &s_st);
    }

    // 2. Firewood logs
    for (int dir = -1; dir <= 1; dir += 2)
    {
        rr_renderer_set_line_width(r, 18.0f);
        rr_renderer_set_stroke(r, PAL_WOOD_STROKE);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, (float)-dir * 12.0f, 46.0f);
        rr_renderer_line_to(r, (float)dir * 66.0f, 70.0f);
        rr_renderer_stroke(r);

        rr_renderer_set_line_width(r, 9.5f);
        rr_renderer_set_stroke(r, PAL_WOOD_FILL);
        rr_renderer_stroke(r);
    }

    rr_renderer_set_line_width(r, 17.0f);
    rr_renderer_set_stroke(r, PAL_WOOD_STROKE);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -44.0f, 66.0f);
    rr_renderer_line_to(r,  44.0f, 66.0f);
    rr_renderer_stroke(r);
    rr_renderer_set_line_width(r, 8.8f);
    rr_renderer_set_stroke(r, PAL_WOOD_SHADE);
    rr_renderer_stroke(r);

    // 3. Campfire Flames (3-tier flickering flame)
    float flicker = sinf(t * 7.5f) * 3.5f * flame_boost;
    float flame_top = 18.0f - (flame_boost - 1.0f) * 22.0f;

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -56, 60);
    rr_renderer_quadratic_curve_to(r, -70 * flame_boost, 34, -44 + flicker * 0.5f, flame_top + 2);
    rr_renderer_quadratic_curve_to(r, -30, 38, -18, flame_top - flicker);
    rr_renderer_quadratic_curve_to(r, 0, flame_top - 18, 18, flame_top + flicker);
    rr_renderer_quadratic_curve_to(r, 30, 38, 44 - flicker * 0.5f, flame_top + 2);
    rr_renderer_quadratic_curve_to(r, 70 * flame_boost, 34, 56, 60);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_PUMPKIN_FILL);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 6.0f);
    rr_renderer_set_stroke(r, PAL_PUMPKIN_STROKE);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -36, 58);
    rr_renderer_quadratic_curve_to(r, -24, 34, 0, flame_top + 4 - flicker * 0.8f);
    rr_renderer_quadratic_curve_to(r, 24, 34, 36, 58);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_CARVE_GLOW);
    rr_renderer_fill(r);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -18, 58);
    rr_renderer_quadratic_curve_to(r, -10, 42, 0, 34 + flicker * 0.5f);
    rr_renderer_quadratic_curve_to(r, 10, 42, 18, 58);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, 0xfffff8eb);
    rr_renderer_fill(r);

    // Floating fire embers
    for (int em = 0; em < 4; ++em)
    {
        float side = (em % 2 == 0) ? -1.0f : 1.0f;
        float phase = t * (3.2f * flame_boost) + (float)em * 1.5f;
        float lift = fmodf(phase, 2.0f) * 15.0f;
        float ex = side * (56.0f + (float)(em % 3) * 8.0f) + sinf(phase * 2.0f) * 3.0f;
        float ey = 46.0f - lift;
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, ex, ey, 2.8f - (lift / 30.0f) * 1.2f);
        rr_renderer_set_fill(r, (em % 2 == 0) ? PAL_CARVE_GLOW : PAL_PUMPKIN_FILL);
        rr_renderer_fill(r);
    }

    // 4. Cauldron Pot Group (Shake & Jump)
    struct rr_renderer_context_state c_st;
    rr_renderer_context_state_init(r, &c_st);
    rr_renderer_translate(r, shake_x, jump_y);

    // Legs & Handles
    for (int dir = -1; dir <= 1; dir += 2)
    {
        // Legs
        rr_renderer_set_line_width(r, 17.0f);
        rr_renderer_set_stroke(r, PAL_CAULDRON_STROKE);
        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, (float)dir * 34, 38);
        rr_renderer_quadratic_curve_to(r, (float)dir * 46, 46, (float)dir * 50, 60);
        rr_renderer_stroke(r);

        // Ring handle
        rr_renderer_set_line_width(r, 11.5f);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, (float)dir * 72, -2, 15.5f);
        rr_renderer_stroke(r);
        rr_renderer_set_line_width(r, 5.2f);
        rr_renderer_set_stroke(r, PAL_CAULDRON_BEVEL);
        rr_renderer_stroke(r);

        // Blood vine curling from leg over handle
        struct rr_renderer_context_state v_st;
        rr_renderer_context_state_init(r, &v_st);
        rr_renderer_translate(r, (float)dir * 52, 42);
        rr_renderer_scale2(r, (float)dir, 1.0f);

        rr_renderer_begin_path(r);
        rr_renderer_move_to(r, 0, 0);
        rr_renderer_bezier_curve_to(r, 22, -10, 38, -32, 26, -54);
        rr_renderer_bezier_curve_to(r, 18, -68, 4, -60, 12, -48);
        stroke_blood_vine_path(r, 11.0f * vine_pulse, 5.4f * vine_pulse, PAL_BLOOD_VINE_FILL);

        draw_blood_vine_leaf(r, 28, -28, -0.35f, 0.78f);
        draw_blood_vine_thorn(r, 21, -14, 0.85f, 0.90f);

        rr_renderer_context_state_free(r, &v_st);
    }

    // Cauldron Rim & Boiling Magic Potion Liquid
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, -38, 63, 20.5f);
    rr_renderer_set_fill(r, PAL_CAULDRON_DARK);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 7.5f);
    rr_renderer_set_stroke(r, PAL_CAULDRON_STROKE);
    rr_renderer_stroke(r);

    // Glowing Neon Green potion liquid
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, -36, 55, 16.0f);
    rr_renderer_set_fill(r, PAL_MAGIC_GREEN);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.5f);
    rr_renderer_set_stroke(r, PAL_MAGIC_GREEN_STR);
    rr_renderer_stroke(r);

    // Swirling purple potion vortex
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -stir_x * 0.18f, -36, 40, 11.0f);
    rr_renderer_set_fill(r, PAL_MAGIC_PURPLE);
    rr_renderer_fill(r);

    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, stir_x * 0.25f, -36, 26, 7.2f);
    rr_renderer_set_fill(r, craft_active ? PAL_CARVE_GLOW : PAL_MAGIC_GREEN_LT);
    rr_renderer_fill(r);

    // Floating Ingredients inside cauldron
    struct rr_renderer_context_state ing_st;
    rr_renderer_context_state_init(r, &ing_st);
    rr_renderer_translate(r, 0, bob_y);

    draw_floating_bone(r, -28.0f - stir_x * 0.22f, -41, -0.35f, 0.84f);
    draw_toxic_mushroom(r, 31.0f - stir_x * 0.18f, -40, 0.28f, 0.88f);
    draw_spooky_eyeball(r, -10.0f + stir_x * 0.15f, -31,
                        fmaxf(-2.2f, fminf(2.2f, stir_x * 0.08f)), -0.5f, 0.88f);

    // Stirring Wooden Ladle & Hands
    struct rr_renderer_context_state ld_st;
    rr_renderer_context_state_init(r, &ld_st);
    rr_renderer_translate(r, stir_x * 0.85f, -40.0f);
    rr_renderer_rotate(r, 0.22f + stir_x * 0.011f);

    rr_renderer_set_line_width(r, 11.5f);
    rr_renderer_set_stroke(r, PAL_WOOD_STROKE);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 0, 8);
    rr_renderer_line_to(r, 12, -38);
    rr_renderer_stroke(r);

    rr_renderer_set_line_width(r, 5.8f);
    rr_renderer_set_stroke(r, PAL_WOOD_FILL);
    rr_renderer_stroke(r);

    // Ladle spoon bowl
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 1.5f, 4, 5.2f);
    rr_renderer_set_fill(r, PAL_MAGIC_GREEN);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_set_stroke(r, PAL_MAGIC_GREEN_STR);
    rr_renderer_stroke(r);

    // Flower's Yellow Hands holding the ladle
    float hands[2][2] = { {5.5f, -15.0f}, {9.2f, -27.0f} };
    for (int h = 0; h < 2; ++h)
    {
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, hands[h][0], hands[h][1], 5.5f);
        rr_renderer_set_fill(r, 0xffffe763);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 3.4f);
        rr_renderer_set_stroke(r, 0xffcfbb50);
        rr_renderer_stroke(r);
    }
    rr_renderer_context_state_free(r, &ld_st);

    // Floating potion bubbles
    float b1y = sinf(t * 4.6f) * 4.0f;
    float b2y = cosf(t * 5.2f) * 4.0f;
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, -16, -50 + b1y, 8.5f);
    rr_renderer_set_fill(r, PAL_MAGIC_GREEN);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, PAL_MAGIC_GREEN_STR);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 20, -48 + b2y, 7.2f);
    rr_renderer_set_fill(r, PAL_MAGIC_PURPLE);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, PAL_MAGIC_PURP_STR);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &ing_st);

    // Cauldron Pot Belly Front Hull
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -58, -36);
    rr_renderer_bezier_curve_to(r, -32, -21, 32, -21, 58, -36);
    rr_renderer_bezier_curve_to(r, 78, -22, 82, 16, 62, 38);
    rr_renderer_bezier_curve_to(r, 44, 56, -44, 56, -62, 38);
    rr_renderer_bezier_curve_to(r, -82, 16, -78, -22, -58, -36);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_CAULDRON_FILL);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 7.8f);
    rr_renderer_set_stroke(r, PAL_CAULDRON_STROKE);
    rr_renderer_stroke(r);

    // Cauldron Belly Highlight & Shade
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, -28, 0, 34, 28);
    rr_renderer_set_fill(r, PAL_CAULDRON_BEVEL);
    rr_renderer_fill(r);

    // Blood Vines wrapping Cauldron Belly
    float vine_sway = sinf(t * 3.8f) * 2.2f;
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 46, 44);
    rr_renderer_bezier_curve_to(r, 22, 30 + vine_sway, -12, 34 - vine_sway, -48, 16);
    rr_renderer_bezier_curve_to(r, -64, 8, -70, -8, -58, -22);
    stroke_blood_vine_path(r, 10.5f * vine_pulse, 5.0f * vine_pulse, PAL_BLOOD_VINE_DK);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -66, 20);
    rr_renderer_bezier_curve_to(r, -36, 4 + vine_sway, -6, 24 - vine_sway, 26, 8);
    rr_renderer_bezier_curve_to(r, 50, -4, 66, -12, 54, -30);
    stroke_blood_vine_path(r, 13.0f * vine_pulse, 6.4f * vine_pulse, PAL_BLOOD_VINE_FILL);

    draw_blood_vine_thorn(r, -40, 12 + vine_sway * 0.5f, -0.45f, 0.95f);
    draw_blood_vine_thorn(r, 12, 14 - vine_sway * 0.4f, -0.55f, 0.95f);
    draw_blood_vine_leaf(r, 4, 16, 0.55f, 0.82f);
    draw_blood_vine_leaf(r, 48, -10, -0.45f, 0.76f);

    // Front Rim Lip of Cauldron
    rr_renderer_set_line_width(r, 14.5f);
    rr_renderer_set_stroke(r, PAL_CAULDRON_STROKE);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -63, -38);
    rr_renderer_bezier_curve_to(r, -34, -20, 34, -20, 63, -38);
    rr_renderer_stroke(r);
    rr_renderer_set_line_width(r, 7.4f);
    rr_renderer_set_stroke(r, PAL_CAULDRON_BEVEL);
    rr_renderer_stroke(r);

    // Potion overflow spills over front lip
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -36, -29);
    rr_renderer_quadratic_curve_to(r, -28, -26, -26, -12);
    rr_renderer_quadratic_curve_to(r, -24, -2, -19, -11);
    rr_renderer_quadratic_curve_to(r, -17, -20, -12, -15);
    rr_renderer_quadratic_curve_to(r, -8, -8, -4, -18);
    rr_renderer_quadratic_curve_to(r, -2, -23, 4, -24);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_MAGIC_GREEN);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_set_stroke(r, PAL_MAGIC_GREEN_STR);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, 22, -25);
    rr_renderer_quadratic_curve_to(r, 27, -14, 31, -14);
    rr_renderer_quadratic_curve_to(r, 35, -14, 37, -27);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_MAGIC_PURPLE);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, PAL_MAGIC_PURP_STR);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &c_st);
    rr_renderer_context_state_free(r, &state);
}

// ==============================================================================
// 8. ĐỊNH DANH NPC & BONG BÓNG LỜI THOẠI ĐỘNG (NPC BADGE & SPEECH BUBBLE)
// ==============================================================================
static void draw_npc_badge_and_speech(struct rr_renderer *r, float t, uint8_t craft_active, float u, uint8_t near_player)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);

    // 1. Nhãn Tương Tác: "Nhấn [E] để nói chuyện" (Bo góc 2% theo yêu cầu người dùng, không ghi tên NPC)
    float badge_w = 152.0f;
    float badge_h = 26.0f;
    float badge_r = badge_h * 0.02f; // Bo góc 2% (khoảng 0.52f ~ 1.5f px)
    if (badge_r < 1.5f) badge_r = 1.5f;
    float badge_y = -122.0f;

    struct rr_renderer_context_state bg_st;
    rr_renderer_context_state_init(r, &bg_st);
    rr_renderer_translate(r, 0, badge_y);

    // Drop shadow
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -badge_w * 0.5f, -badge_h * 0.5f + 2.0f, badge_w, badge_h, badge_r);
    rr_renderer_set_fill(r, 0x88000000);
    rr_renderer_fill(r);

    // Badge frame (chữ nhật nẹp vàng viền ấm, bo góc 2%)
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -badge_w * 0.5f, -badge_h * 0.5f, badge_w, badge_h, badge_r);
    rr_renderer_set_fill(r, 0xf0181224);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.4f);
    rr_renderer_set_stroke(r, PAL_CARVE_GLOW);
    rr_renderer_stroke(r);

    // Keycap icon [E] on left
    float key_w = 20.0f;
    float key_h = 18.0f;
    float key_x = -badge_w * 0.5f + 14.0f;
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, key_x - key_w * 0.5f, -key_h * 0.5f, key_w, key_h, 2.0f);
    rr_renderer_set_fill(r, PAL_CARVE_GLOW);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.2f);
    rr_renderer_set_stroke(r, 0xff78310e);
    rr_renderer_stroke(r);

    rr_renderer_set_text_align(r, 1);    // Center
    rr_renderer_set_text_baseline(r, 1); // Middle
    rr_renderer_set_text_size(r, 11.5f);
    rr_renderer_set_fill(r, 0xff1d1405);
    rr_renderer_fill_text(r, "E", key_x, 0.5f);

    // Text: "Press [E] to talk" (English prompt, replacing NPC name)
    rr_renderer_set_text_align(r, 0);    // Left
    rr_renderer_set_text_size(r, 11.5f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill_text(r, "Press [E] to talk", key_x + key_w * 0.5f + 7.0f, 0.5f);

    rr_renderer_context_state_free(r, &bg_st);

    // 2. Dynamic Speech Bubble: Rotates every 5 seconds (All English)
    char dialogue_text[128] = "Greetings traveler! Press [E] to talk";
    if (craft_active)
    {
        if (u < 0.48f)
            snprintf(dialogue_text, sizeof(dialogue_text), "Adding ingredients into cauldron... Brewing!");
        else if (u < 0.62f)
            snprintf(dialogue_text, sizeof(dialogue_text), "Hehe! Stirring cauldron... Almost ready!");
        else
            snprintf(dialogue_text, sizeof(dialogue_text), "Mystic potion is ready! Take it!");
    }
    else
    {
        // Rotate speech text every 6 seconds through 5 approved lines
        int cycle = ((int)(t / 6.0f)) % 5;
        switch (cycle)
        {
            case 0:
                snprintf(dialogue_text, sizeof(dialogue_text), "Welcome, adventurer! Bring wild petals and I shall brew wondrous magical potions!");
                break;
            case 1:
                snprintf(dialogue_text, sizeof(dialogue_text), "My ancient cauldron is bubbling... The essence of rare flora blends in harmony!");
                break;
            case 2:
                snprintf(dialogue_text, sizeof(dialogue_text), "Speed, iron skin, or vitality? Every draught holds the secret arts of the wild.");
                break;
            case 3:
                snprintf(dialogue_text, sizeof(dialogue_text), "Tread carefully in the deep zones; a single sip of elixir may save your life.");
                break;
            case 4:
            default:
                snprintf(dialogue_text, sizeof(dialogue_text), "Step closer and press [E] to brew your potions and magical concoctions!");
                break;
        }
    }

    char line1[80] = {0};
    char line2[80] = {0};
    size_t len = strlen(dialogue_text);
    float font_size = 11.0f;
    float line_w1 = 0.0f;
    float line_w2 = 0.0f;
    int is_two_lines = 0;

    if (len > 38)
    {
        size_t split = len / 2;
        size_t best_space = 0;
        int min_diff = 999;
        for (size_t i = 12; i < len - 8; ++i)
        {
            if (dialogue_text[i] == ' ')
            {
                int diff = abs((int)i - (int)split);
                if (diff < min_diff)
                {
                    min_diff = diff;
                    best_space = i;
                }
            }
        }
        if (best_space > 0)
        {
            strncpy(line1, dialogue_text, best_space);
            line1[best_space] = '\0';
            strncpy(line2, dialogue_text + best_space + 1, sizeof(line2) - 1);
            is_two_lines = 1;
            line_w1 = rr_renderer_get_text_size(line1) * font_size;
            line_w2 = rr_renderer_get_text_size(line2) * font_size;
        }
        else
        {
            strncpy(line1, dialogue_text, sizeof(line1) - 1);
            line_w1 = rr_renderer_get_text_size(line1) * font_size;
        }
    }
    else
    {
        strncpy(line1, dialogue_text, sizeof(line1) - 1);
        line_w1 = rr_renderer_get_text_size(line1) * font_size;
    }

    float max_text_w = fmaxf(line_w1, line_w2);
    float fallback_w = (float)strlen(is_two_lines ? (strlen(line1) > strlen(line2) ? line1 : line2) : line1) * (font_size * 0.58f);
    if (max_text_w < fallback_w) max_text_w = fallback_w;

    float bubble_w = fmaxf(140.0f, max_text_w + 32.0f);
    float bubble_h = is_two_lines ? 44.0f : 30.0f;
    float bubble_r = 8.5f;
    float bubble_y = (is_two_lines ? -165.0f : -158.0f) + sinf(t * 3.0f) * 1.5f;

    struct rr_renderer_context_state bbl_st;
    rr_renderer_context_state_init(r, &bbl_st);
    rr_renderer_translate(r, 0, bubble_y);

    // Drop shadow
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -bubble_w * 0.5f, -bubble_h * 0.5f + 3.0f, bubble_w, bubble_h, bubble_r);
    rr_renderer_set_fill(r, 0x55000000);
    rr_renderer_fill(r);

    // White speech bubble
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -bubble_w * 0.5f, -bubble_h * 0.5f, bubble_w, bubble_h, bubble_r);
    rr_renderer_move_to(r, -8, bubble_h * 0.5f);
    rr_renderer_line_to(r, 0, bubble_h * 0.5f + 9.0f);
    rr_renderer_line_to(r, 8, bubble_h * 0.5f);
    rr_renderer_set_fill(r, 0xfffffdf7);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.6f);
    rr_renderer_set_stroke(r, 0xff381f54);
    rr_renderer_stroke(r);

    // Dialogue text
    rr_renderer_set_text_align(r, 1);    // Center
    rr_renderer_set_text_baseline(r, 1); // Middle
    rr_renderer_set_text_size(r, font_size);
    rr_renderer_set_fill(r, 0xff2a153e);

    if (is_two_lines)
    {
        rr_renderer_fill_text(r, line1, 0, -8.0f);
        rr_renderer_fill_text(r, line2, 0,  8.0f);
    }
    else
    {
        rr_renderer_fill_text(r, line1, 0, 0);
    }

    rr_renderer_context_state_free(r, &bbl_st);
    rr_renderer_context_state_free(r, &state);
}

// ==============================================================================
// 9. LỌ THUỐC ĐỘC DƯỢC RIÊNG LẺ
// ==============================================================================
void render_potion_bottle(struct rr_renderer *r, uint8_t potion_type,
                          uint8_t rarity, float scale)
{
    (void)rarity;
    if (scale <= 0.02f)
        return;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_scale(r, scale);

    // Wooden cork
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -5.5f, -18.0f);
    rr_renderer_line_to(r, -7.0f, -26.0f);
    rr_renderer_line_to(r, 7.0f, -26.0f);
    rr_renderer_line_to(r, 5.5f, -18.0f);
    rr_renderer_close_path(r);
    rr_renderer_set_fill(r, PAL_WOOD_FILL);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.6f);
    rr_renderer_set_stroke(r, PAL_WOOD_STROKE);
    rr_renderer_stroke(r);

    // Glass neck
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -7.5f, -19.0f, 15.0f, 8.0f, 3.0f);
    rr_renderer_set_fill(r, 0xffd8f6ff);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.8f);
    rr_renderer_set_stroke(r, 0xff3b596a);
    rr_renderer_stroke(r);

    // Glass bulb
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0.0f, 3.0f, 18.5f);
    rr_renderer_set_fill(r, 0xffd8f6ff);
    rr_renderer_fill(r);

    // Liquid fill
    uint32_t liquid_col = PAL_MAGIC_GREEN;
    if (potion_type == RR_POTION_SWIFTNESS)
        liquid_col = 0xffffd54f; // Swiftness Amber Gold
    else if (potion_type == RR_POTION_STRENGTH)
        liquid_col = 0xffef5350; // Strength Crimson Red
    else if (potion_type == RR_POTION_QUICK_PETAL)
        liquid_col = 0xff66bb6a; // Quick Petal Emerald
    else if (potion_type == RR_POTION_VITALITY)
        liquid_col = 0xff42a5f5; // Vitality Ocean Blue
    else if (potion_type == RR_POTION_FORTUNE)
        liquid_col = 0xffab47bc; // Fortune Amethyst Purple
    else if (potion_type == RR_POTION_SHIELD)
        liquid_col = 0xff26c6da; // Shield Cyan Blue

    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0.0f, 6.0f, 14.0f, 12.0f);
    rr_renderer_set_fill(r, liquid_col);
    rr_renderer_fill(r);

    // Glass rim contour
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0.0f, 3.0f, 18.5f);
    rr_renderer_set_line_width(r, 4.2f);
    rr_renderer_set_stroke(r, 0xff3b596a);
    rr_renderer_stroke(r);

    // Specular highlight
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0.0f, 3.0f, 14.0f);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, 0xffffffff);
    rr_renderer_stroke(r);

    // Blood vine wrap on neck
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -8.5f, -12.0f);
    rr_renderer_quadratic_curve_to(r, 0.0f, -9.0f, 8.5f, -12.0f);
    stroke_blood_vine_path(r, 5.5f, 2.6f, PAL_BLOOD_VINE_FILL);

    rr_renderer_context_state_free(r, &state);
}

// ==============================================================================
// 10. HÀM CHÍNH RENDER TOÀN BỘ KHU VỰC NPC PHÙ THỦY (MẪU 1 CHUẨN 100%)
// ==============================================================================
void render_witch_npc_zone(struct rr_renderer *r, float world_x, float world_y,
                           float time_sec, struct rr_game *game)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_translate(r, world_x, world_y);

    float t = time_sec;
    float sway = sinf(t * 1.6f) * 1.8f;
    uint8_t craft_active = (game && game->witch_cauldron_anim.active);

    float stir_x = sinf(t * 2.8f) * 13.0f;
    float bob_y  = sinf(t * 3.4f) * 2.5f;
    float shake_x = 0.0f;
    float jump_y = 0.0f;
    float flame_boost = 1.0f;
    float vine_pulse = 1.0f + sinf(t * 3.6f) * 0.03f;
    uint8_t is_watching_up = 0;
    float potion_pop_y = -36.0f;
    float potion_scale = 0.0f;
    float u = 0.0f;

    if (craft_active)
    {
        float elapsed = t - game->witch_cauldron_anim.start_time;
        u = elapsed / 2.6f;
        if (u >= 1.0f)
        {
            game->witch_cauldron_anim.active = 0;
            craft_active = 0;
        }
        else if (u < 0.48f)
        {
            float p = u / 0.48f;
            stir_x = sinf(t * 18.0f) * (14.0f + 8.0f * p);
            shake_x = sinf(t * 36.0f) * 2.2f * p;
            flame_boost = 1.0f + 0.45f * p;
            vine_pulse = 1.0f + 0.14f * p;
        }
        else if (u < 0.62f)
        {
            stir_x = sinf(t * 22.0f) * 18.0f;
            shake_x = sinf(t * 40.0f) * 3.5f;
            jump_y = sinf(t * 30.0f) * 2.0f;
            flame_boost = 1.50f;
            vine_pulse = 1.15f;
        }
        else if (u < 0.88f)
        {
            float p = (u - 0.62f) / 0.26f;
            is_watching_up = 1;
            jump_y = -8.0f * sinf(fminf(1.0f, p * 1.5f) * (float)M_PI);
            potion_scale = (p < 0.5f) ? (p * 2.0f) : 1.0f;
            potion_pop_y = -36.0f - 60.0f * sinf(p * (float)M_PI * 0.5f);
            flame_boost = 1.35f - 0.35f * p;
        }
        else
        {
            potion_scale = 1.0f;
            potion_pop_y = -80.0f + sinf(t * 3.0f) * 2.5f;
        }
    }

    // --- 0A. NGÔI NHÀ PHÙ THỦY KHỔNG LỒ & CÂY KHÔ MA QUÁI PHÍA SAU (SCALED 3.0x) ---
    struct rr_renderer_context_state house_st;
    rr_renderer_context_state_init(r, &house_st);
    rr_renderer_translate(r, 0.0f, 68.0f);
    rr_renderer_scale(r, 3.0f);
    rr_renderer_translate(r, 0.0f, -68.0f);

    draw_dead_tree(r, -380, 68, 0, sway, t);
    draw_dead_tree(r,  380, 68, 1, sway, t);
    draw_witch_cottage(r, t);

    rr_renderer_context_state_free(r, &house_st);

    // --- 0B. KHUÔN VIÊN SÂN LÁT ĐÁ 13 VIÊN & PHÁP TRẬN MA THUẬT ---
    draw_witch_courtyard(r, t, craft_active);

    // --- 0C. NỘI THẤT & PHỤ KIỆN (HÀNG RÀO, ĐUỐC TÍM, BIỂN HIỆU, BÀN ĐỘC DƯỢC) ---
    draw_witch_props_and_furniture(r, t, craft_active);

    // --- 0D. PHÙ THỦY FLOWER ĐỨNG KHUẤY VẠC PHÍA SAU ---
    struct rr_renderer_context_state flw_st;
    rr_renderer_context_state_init(r, &flw_st);
    rr_renderer_translate(r, 0, -6.0f);
    rr_renderer_scale(r, 0.80f);
    draw_witch_flower(r, t, stir_x, bob_y, is_watching_up);
    rr_renderer_context_state_free(r, &flw_st);

    // --- 0E. VẠC NẤU THUỐC, BẾP LỬA, NGUYÊN LIỆU NỔI & MUÔI KHUẤY ---
    draw_cauldron_transmuter(r, t, craft_active, stir_x, bob_y, shake_x, jump_y, flame_boost, vine_pulse);

    // --- 0F. LỌ THUỐC MỚI NẤU BẬT LÊN KHI HOÀN THÀNH (PHA 3-4) ---
    if (craft_active && potion_scale > 0.05f)
    {
        struct rr_renderer_context_state p_st;
        rr_renderer_context_state_init(r, &p_st);
        rr_renderer_translate(r, 0, potion_pop_y);
        render_potion_bottle(r, game->witch_cauldron_anim.potion_id,
                             game->witch_cauldron_anim.rarity, potion_scale * 1.25f);
        rr_renderer_context_state_free(r, &p_st);
    }

    // --- 0G. BẢNG TÊN NPC VÀ BONG BÓNG LỜI THOẠI ĐỘNG ---
    float dist = 9999.0f;
    uint8_t near_player = rr_witch_npc_is_near_player(game, &dist);
    draw_npc_badge_and_speech(r, t, craft_active, u, near_player);

    rr_renderer_context_state_free(r, &state);
}

uint8_t rr_witch_npc_is_near_player(struct rr_game *game, float *out_dist)
{
    if (!game || !game->simulation_ready || !game->player_info ||
        game->player_info->flower_id == RR_NULL_ENTITY)
        return 0;

    struct rr_component_physical *physical =
        rr_simulation_get_physical(game->simulation, game->player_info->flower_id);
    if (!physical)
        return 0;

    float dx = physical->x - (float)RR_WITCH_NPC_WORLD_X;
    float dy = physical->y - (float)RR_WITCH_NPC_WORLD_Y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (out_dist)
        *out_dist = dist;

    return (dist <= RR_WITCH_INTERACT_RADIUS);
}

void rr_witch_npc_draw_avatar(struct rr_renderer *r, float cx, float cy, float radius, float t)
{
    // Background disc
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, radius);
    rr_renderer_set_fill(r, 0xff251336);
    rr_renderer_fill(r);

    // Inner clipped region
    struct rr_renderer_context_state clip_st;
    rr_renderer_context_state_init(r, &clip_st);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, radius - 2.0f);
    rr_renderer_clip(r);

    // Subtle background glowing ring
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, radius * 0.72f);
    rr_renderer_set_fill(r, 0x556e3a9c);
    rr_renderer_fill(r);

    // Witch head center is around y = -74.0f in draw_witch_flower.
    // Height from hat tip (-122) to collar (-22) is ~100px.
    float target_h = radius * 2.2f;
    float sc = target_h / 125.0f;
    struct rr_renderer_context_state witch_st;
    rr_renderer_context_state_init(r, &witch_st);
    rr_renderer_translate(r, cx, cy + 74.0f * sc + radius * 0.15f);
    rr_renderer_scale(r, sc);
    draw_witch_flower(r, t, 0.0f, 0.0f, 0);
    rr_renderer_context_state_free(r, &witch_st);

    rr_renderer_context_state_free(r, &clip_st);

    // Outer magical glowing border
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, radius);
    rr_renderer_set_line_width(r, 4.0f);
    rr_renderer_set_stroke(r, 0xffc48aff);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_arc(r, cx, cy, radius - 3.0f);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_set_stroke(r, 0xffffd768);
    rr_renderer_stroke(r);
}
