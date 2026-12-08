// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov
//
// Daily Streak Rewards UI - Top-right Season Pass Track & Dual-State Panel

#include <Client/Ui/Ui.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include <Client/DOM.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>
#include <Client/Assets/Render.h>
#include <Shared/StaticData.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// User Theme Colors:
// Panel Background: #8E6BB5
// Panel Border:     #735793
// Star Fill:        #1DD129
// Star Border:      #17A921
#define RR_COLOR_PANEL_BG      0xff8e6bb5
#define RR_COLOR_PANEL_BORDER  0xff735793
#define RR_COLOR_STAR_FILL     0xff1dd129
#define RR_COLOR_STAR_BORDER   0xff17a921

// Halloween In-Game Asset Colors (Requested by User):
// Pumpkin: Nền #FA8136, Border #BA5C21
// Cuống xanh pumpkin: Border #42771C, Nền #63B325
#define RR_COLOR_PUMPKIN_BG        0xfffa8136
#define RR_COLOR_PUMPKIN_BORDER    0xffba5c21
#define RR_COLOR_PUMPKIN_STEM_BG   0xff63b325
#define RR_COLOR_PUMPKIN_STEM_BD   0xff42771c

// Spider: 6 chân #323032, Body nền #4F412E, Body border #433727
#define RR_COLOR_SPIDER_LEG        0xff323032
#define RR_COLOR_SPIDER_BODY_BG    0xff4f412e
#define RR_COLOR_SPIDER_BODY_BD    0xff433727

// Spooky Halloween Dark accents & Petal Web
#define RR_COLOR_SPOOKY_BLACK_BAR  0xff120c1a
#define RR_COLOR_SPOOKY_WELL_BG    0xff140d1e
#define RR_COLOR_SPOOKY_DIVIDER    0xff3d2652
#define RR_COLOR_WEB_LINE          0x48ffffff

// Helper function to draw a 5-pointed star
static void draw_star(struct rr_renderer *renderer, float cx, float cy,
                      float r_outer, float r_inner, uint32_t fill_color,
                      uint32_t stroke_color, float stroke_w)
{
    rr_renderer_begin_path(renderer);
    for (int i = 0; i < 5; ++i)
    {
        float angle_outer = -M_PI / 2.0f + i * (2.0f * M_PI / 5.0f);
        float angle_inner = angle_outer + (M_PI / 5.0f);
        float x1 = cx + cosf(angle_outer) * r_outer;
        float y1 = cy + sinf(angle_outer) * r_outer;
        float x2 = cx + cosf(angle_inner) * r_inner;
        float y2 = cy + sinf(angle_inner) * r_inner;
        if (i == 0)
            rr_renderer_move_to(renderer, x1, y1);
        else
            rr_renderer_line_to(renderer, x1, y1);
        rr_renderer_line_to(renderer, x2, y2);
    }
    rr_renderer_close_path(renderer);
    if (fill_color)
    {
        rr_renderer_set_fill(renderer, fill_color);
        rr_renderer_fill(renderer);
    }
    if (stroke_color && stroke_w > 0.0f)
    {
        rr_renderer_set_stroke(renderer, stroke_color);
        rr_renderer_set_line_width(renderer, stroke_w);
        rr_renderer_stroke(renderer);
    }
}

// Helper function to draw a stylized Treasure Chest for milestone days
static void draw_chest(struct rr_renderer *renderer, float cx, float cy, float w, float h)
{
    float half_w = w / 2.0f;
    float half_h = h / 2.0f;
    float lid_h = h * 0.42f;

    // Chest Body (Lower portion)
    rr_renderer_set_fill(renderer, 0xffa16207);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - half_w, cy - half_h + lid_h, w, h - lid_h, 3.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, 0xff713f12);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - half_w, cy - half_h + lid_h, w, h - lid_h, 3.0f);
    rr_renderer_stroke(renderer);

    // Chest Lid (Upper portion)
    rr_renderer_set_fill(renderer, 0xffca8a04);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - half_w - 2.0f, cy - half_h, w + 4.0f, lid_h + 1.0f, 4.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, 0xff713f12);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - half_w - 2.0f, cy - half_h, w + 4.0f, lid_h + 1.0f, 4.0f);
    rr_renderer_stroke(renderer);

    // Golden Trim / Straps
    rr_renderer_set_fill(renderer, 0xfffde047);
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, cx - half_w + 5.0f, cy - half_h, 4.0f, h);
    rr_renderer_rect(renderer, cx + half_w - 9.0f, cy - half_h, 4.0f, h);
    rr_renderer_fill(renderer);

    // Center Golden Lock Latch
    rr_renderer_set_fill(renderer, 0xfffacc15);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - 5.0f, cy - half_h + lid_h - 4.0f, 10.0f, 9.0f, 2.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, 0xff713f12);
    rr_renderer_set_line_width(renderer, 1.2f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - 5.0f, cy - half_h + lid_h - 4.0f, 10.0f, 9.0f, 2.0f);
    rr_renderer_stroke(renderer);

    // Keyhole dot
    rr_renderer_set_fill(renderer, 0xff451a03);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, cx, cy - half_h + lid_h + 0.5f, 1.8f);
    rr_renderer_fill(renderer);
}

// Vector In-Game Pumpkin Mob (reusing real mob pumpkin render)
static void draw_pumpkin(struct rr_renderer *renderer, float cx, float cy, float r)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, cx, cy);
    rr_renderer_scale(renderer, r / 70.0f);
    rr_pumpkin_draw(renderer, 0.0f, 1);
    rr_renderer_context_state_free(renderer, &state);
}

// Vector Spider Mob (6 curved legs, circular body)
// Matches user-provided image 2:
// - 6 chân: #323032
// - Body nền: #4F412E, Body border: #433727
static void draw_spider(struct rr_renderer *renderer, float cx, float cy, float r)
{
    float leg_w = fmaxf(1.6f, r * 0.28f);
    float body_stroke_w = fmaxf(1.8f, r * 0.30f);

    rr_renderer_set_stroke(renderer, RR_COLOR_SPIDER_LEG);
    rr_renderer_set_line_cap(renderer, 1);  // Round cap
    rr_renderer_set_line_join(renderer, 1); // Round join
    rr_renderer_set_line_width(renderer, leg_w);

    // 6 legs (Image 2):
    // Leg 1: Upper-left (~11:00) reaching up & slightly left
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx - r * 0.35f, cy - r * 0.60f);
    rr_renderer_quadratic_curve_to(renderer, cx - r * 0.50f, cy - r * 1.35f,
                                   cx - r * 0.65f, cy - r * 1.85f);
    rr_renderer_stroke(renderer);

    // Leg 2: Upper-right/center (~12:30) reaching straight up
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx + r * 0.20f, cy - r * 0.65f);
    rr_renderer_quadratic_curve_to(renderer, cx + r * 0.25f, cy - r * 1.40f,
                                   cx + r * 0.22f, cy - r * 1.95f);
    rr_renderer_stroke(renderer);

    // Leg 3: Right side (~2:30) reaching right and curling upwards!
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx + r * 0.65f, cy - r * 0.25f);
    rr_renderer_bezier_curve_to(renderer, cx + r * 1.25f, cy - r * 0.40f,
                                cx + r * 1.65f, cy - r * 0.10f,
                                cx + r * 1.80f, cy - r * 0.60f);
    rr_renderer_stroke(renderer);

    // Leg 4: Bottom (~5:30) reaching downwards
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx + r * 0.15f, cy + r * 0.65f);
    rr_renderer_quadratic_curve_to(renderer, cx + r * 0.20f, cy + r * 1.40f,
                                   cx + r * 0.05f, cy + r * 1.95f);
    rr_renderer_stroke(renderer);

    // Leg 5: Lower-left (~7:30) reaching down and left
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx - r * 0.50f, cy + r * 0.55f);
    rr_renderer_quadratic_curve_to(renderer, cx - r * 1.15f, cy + r * 0.95f,
                                   cx - r * 1.45f, cy + r * 1.15f);
    rr_renderer_stroke(renderer);

    // Leg 6: Middle-left (~9:30) reaching left and curving down
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx - r * 0.65f, cy - r * 0.10f);
    rr_renderer_quadratic_curve_to(renderer, cx - r * 1.40f, cy - r * 0.05f,
                                   cx - r * 1.70f, cy + r * 0.45f);
    rr_renderer_stroke(renderer);

    // Spider body: solid circle on top of legs
    // Nền: #4F412E, Border: #433727
    rr_renderer_set_fill(renderer, RR_COLOR_SPIDER_BODY_BG);
    rr_renderer_set_stroke(renderer, RR_COLOR_SPIDER_BODY_BD);
    rr_renderer_set_line_width(renderer, body_stroke_w);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, cx, cy, r);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

// Translucent White Spider Web (Petal Web style: radial lines + sagging curved cross-threads)
static void draw_spiderweb_corner(struct rr_renderer *renderer, float corner_x, float corner_y,
                                  float size, int dir_x, int dir_y)
{
    rr_renderer_set_stroke(renderer, RR_COLOR_WEB_LINE);
    rr_renderer_set_line_width(renderer, 1.4f);
    rr_renderer_set_line_cap(renderer, 1);

    // 5 radial spokes
    float angles[5] = { 0.0f, 0.38f, 0.785398f, 1.18f, 1.570796f };
    for (int i = 0; i < 5; ++i)
    {
        float a = angles[i];
        float ex = corner_x + dir_x * cosf(a) * size;
        float ey = corner_y + dir_y * sinf(a) * size;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, corner_x, corner_y);
        rr_renderer_line_to(renderer, ex, ey);
        rr_renderer_stroke(renderer);
    }

    // 3 concentric web rings
    float tiers[3] = { 0.35f, 0.65f, 0.95f };
    for (int t = 0; t < 3; ++t)
    {
        float r_tier = size * tiers[t];
        rr_renderer_begin_path(renderer);
        float start_x = corner_x + dir_x * cosf(angles[0]) * r_tier;
        float start_y = corner_y + dir_y * sinf(angles[0]) * r_tier;
        rr_renderer_move_to(renderer, start_x, start_y);

        for (int i = 0; i < 4; ++i)
        {
            float a1 = angles[i];
            float a2 = angles[i + 1];
            float a_mid = (a1 + a2) * 0.5f;
            float dip_r = r_tier * 0.82f;
            float cpx = corner_x + dir_x * cosf(a_mid) * dip_r;
            float cpy = corner_y + dir_y * sinf(a_mid) * dip_r;
            float x2 = corner_x + dir_x * cosf(a2) * r_tier;
            float y2 = corner_y + dir_y * sinf(a2) * r_tier;
            rr_renderer_quadratic_curve_to(renderer, cpx, cpy, x2, y2);
        }
        rr_renderer_stroke(renderer);
    }
}

// Dangling spider on a silken vertical web thread
static void draw_dangling_spider(struct rr_renderer *renderer, float top_x, float top_y,
                                 float drop_len, float spider_size)
{
    rr_renderer_set_stroke(renderer, 0x55ffffff);
    rr_renderer_set_line_width(renderer, 1.2f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, top_x, top_y);
    rr_renderer_line_to(renderer, top_x, top_y + drop_len);
    rr_renderer_stroke(renderer);

    draw_spider(renderer, top_x, top_y + drop_len, spider_size);
}

// Vector Spooky Bat
static void draw_bat(struct rr_renderer *renderer, float cx, float cy, float span)
{
    float h = span * 0.55f;
    rr_renderer_set_fill(renderer, 0xdd2d124d); // Gothic purple-black
    rr_renderer_set_stroke(renderer, 0xff1f0838);
    rr_renderer_set_line_width(renderer, 1.0f);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, cx - span * 0.15f, cy - h * 0.65f);
    rr_renderer_line_to(renderer, cx, cy - h * 0.35f);
    rr_renderer_line_to(renderer, cx + span * 0.15f, cy - h * 0.65f);
    rr_renderer_quadratic_curve_to(renderer, cx + span * 0.45f, cy - h * 0.5f,
                                   cx + span, cy - h * 0.2f);
    rr_renderer_quadratic_curve_to(renderer, cx + span * 0.70f, cy + h * 0.1f,
                                   cx + span * 0.55f, cy + h * 0.4f);
    rr_renderer_quadratic_curve_to(renderer, cx + span * 0.35f, cy + h * 0.15f,
                                   cx + span * 0.15f, cy + h * 0.35f);
    rr_renderer_line_to(renderer, cx, cy + h * 0.45f);
    rr_renderer_line_to(renderer, cx - span * 0.15f, cy + h * 0.35f);
    rr_renderer_quadratic_curve_to(renderer, cx - span * 0.35f, cy + h * 0.15f,
                                   cx - span * 0.55f, cy + h * 0.4f);
    rr_renderer_quadratic_curve_to(renderer, cx - span * 0.70f, cy + h * 0.1f,
                                   cx - span, cy - h * 0.2f);
    rr_renderer_quadratic_curve_to(renderer, cx - span * 0.45f, cy - h * 0.5f,
                                   cx - span * 0.15f, cy - h * 0.65f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

// Stylized Spooky Halloween Milestone Chest
static void draw_spooky_chest(struct rr_renderer *renderer, float cx, float cy, float w, float h)
{
    float half_w = w / 2.0f;
    float half_h = h / 2.0f;
    float lid_h = h * 0.42f;

    // Chest Body: Dark spooky gothic purple
    rr_renderer_set_fill(renderer, 0xff3b1d52);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - half_w, cy - half_h + lid_h, w, h - lid_h, 3.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, 0xff240e34);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - half_w, cy - half_h + lid_h, w, h - lid_h, 3.0f);
    rr_renderer_stroke(renderer);

    // Chest Lid: Spooky purple
    rr_renderer_set_fill(renderer, 0xff581c87);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - half_w - 2.0f, cy - half_h, w + 4.0f, lid_h + 1.0f, 4.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, 0xff240e34);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, cx - half_w - 2.0f, cy - half_h, w + 4.0f, lid_h + 1.0f, 4.0f);
    rr_renderer_stroke(renderer);

    // Orange Halloween Trim / Straps
    rr_renderer_set_fill(renderer, 0xffea580c);
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, cx - half_w + 5.0f, cy - half_h, 4.0f, h);
    rr_renderer_rect(renderer, cx + half_w - 9.0f, cy - half_h, 4.0f, h);
    rr_renderer_fill(renderer);

    // Center Pumpkin latch (segmented mob pumpkin)
    draw_pumpkin(renderer, cx, cy - half_h + lid_h + 1.0f, 6.5f);
}


// =========================================================================
// DAILY STREAK PANEL (anchored firmly at top-right corner of screen)
//    - State 1 (view_mode == 0): Compact Card (Image 1)
//    - State 2 (view_mode == 1): Season Pass Track (Image 2)
// =========================================================================

static uint8_t daily_streak_modal_should_show(struct rr_ui_element *this,
                                              struct rr_game *game)
{
    if (game->simulation_ready)
        return 0;
    if (game->cache.hide_ui)
        return 0;
    return 1;
}

static void daily_streak_modal_animate(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    struct rr_daily_streak_state *streak = &game->daily_streak;
    float dt = (game->lerp_delta > 0.0f && game->lerp_delta < 0.1f) ? game->lerp_delta : 0.016f;
    streak->local_timer += dt;

    // 1. Initial entry animation (smooth slide down & fade in when opening game)
    if (streak->entry_anim < 1.0f)
    {
        streak->entry_anim += dt * 3.5f;
        if (streak->entry_anim > 1.0f)
            streak->entry_anim = 1.0f;
    }

    // 2. Open / Close mode animation (0 = compact card, 1 = expanded season pass track)
    float target_open = (streak->view_mode == 1) ? 1.0f : 0.0f;
    float open_speed = 8.5f;
    streak->open_anim += (target_open - streak->open_anim) * (1.0f - expf(-open_speed * dt));
    if (fabsf(target_open - streak->open_anim) < 0.002f)
        streak->open_anim = target_open;

    // Smooth cubic ease out with subtle spring overshoot
    float t_open = streak->open_anim;
    float ease_open = 1.0f - powf(1.0f - t_open, 3.0f);
    float spring = (streak->view_mode == 1) ? sinf(ease_open * 3.14159265f) * 0.035f : 0.0f;
    float ease_entry = 1.0f - powf(1.0f - streak->entry_anim, 3.0f);

    float compact_w = 210.0f;
    float compact_h = 210.0f;
    float target_w = 740.0f;
    float target_h = 360.0f;

    float screen_w = game->renderer->width / game->renderer->scale;
    if (screen_w < 760.0f && screen_w > 300.0f)
    {
        target_w = screen_w - 20.0f;
    }

    // Interpolate size smoothly between compact and expanded track with spring pop
    float w = compact_w + (target_w - compact_w) * (ease_open + spring);
    float h = compact_h + (target_h - compact_h) * (ease_open + spring);

    // Smooth scroll interpolation when in expanded mode
    if (streak->view_mode == 1 || streak->open_anim > 0.2f)
    {
        float card_w = 110.0f;
        float card_spacing = 126.0f;
        float vp_w = target_w - 68.0f;
        float max_scroll = 27.0f * card_spacing - (vp_w - card_w - 24.0f);
        if (max_scroll < 0.0f)
            max_scroll = 0.0f;
        if (streak->target_scroll_x < 0.0f)
            streak->target_scroll_x = 0.0f;
        if (streak->target_scroll_x > max_scroll)
            streak->target_scroll_x = max_scroll;

        streak->scroll_x += (streak->target_scroll_x - streak->scroll_x) * 0.25f;
        if (fabsf(streak->target_scroll_x - streak->scroll_x) < 0.2f)
            streak->scroll_x = streak->target_scroll_x;
    }

    this->width = this->abs_width = w;
    this->height = this->abs_height = h;
    this->h_justify = 1;
    this->v_justify = -1;
    this->x = -10.0f;
    // Slide down smoothly on entry
    this->y = -35.0f * (1.0f - ease_entry) + 10.0f;
}

// Render State 1: Compact Card (Image 1)
static void render_state_compact(struct rr_ui_element *this,
                                 struct rr_game *game,
                                 struct rr_renderer *renderer,
                                 float scale)
{
    float w = 210.0f;
    float h = 210.0f;
    float half_w = w / 2.0f;
    float half_h = h / 2.0f;
    float corner_r = 0.0f; // Square corners

    struct rr_daily_streak_state *streak = &game->daily_streak;
    uint32_t current_day = streak->streak_count;
    uint32_t display_day = current_day == 0 ? 1 : current_day;
    uint32_t next_day = (current_day % 28) + 1;
    uint8_t next_is_chest = (next_day % 7 == 0);

    // 1. Box Shadow
    rr_renderer_set_fill(renderer, 0x25000000);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w + 3.0f, -half_h + 4.0f, w, h, corner_r);
    rr_renderer_fill(renderer);

    // 2. Main Card Background (#8E6BB5)
    rr_renderer_set_fill(renderer, RR_COLOR_PANEL_BG);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w, -half_h, w, h, corner_r);
    rr_renderer_fill(renderer);

    // Spooky Black Header Bar (#120c1a)
    rr_renderer_set_fill(renderer, RR_COLOR_SPOOKY_BLACK_BAR);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w, -half_h, w, 36.0f, 0.0f);
    rr_renderer_fill(renderer);

    // Divider line below header
    rr_renderer_set_stroke(renderer, RR_COLOR_SPOOKY_DIVIDER);
    rr_renderer_set_line_width(renderer, 1.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -half_w, -half_h + 36.0f);
    rr_renderer_line_to(renderer, half_w, -half_h + 36.0f);
    rr_renderer_stroke(renderer);

    // Corner Spiderweb in top-left
    draw_spiderweb_corner(renderer, -half_w, -half_h, 48.0f, 1, 1);

    // Cute dangling spider on top-left thread
    draw_dangling_spider(renderer, -half_w + 14.0f, -half_h, 16.0f, 3.8f);

    // Pumpkin mob on header right
    draw_pumpkin(renderer, half_w - 20.0f, -half_h + 18.0f, 8.5f);

    // Header: "Halloween Streak #X"
    char header_buf[64];
    snprintf(header_buf, sizeof header_buf, "Halloween Streak #%u", display_day);
    rr_renderer_set_text_align(renderer, 1); // Center
    rr_renderer_set_text_baseline(renderer, 1); // Middle
    rr_renderer_set_text_size(renderer, 13.5f);
    rr_renderer_set_fill(renderer, 0xfffef08a); // Golden yellow
    rr_renderer_fill_text(renderer, header_buf, 4.0f, -half_h + 18.0f);

    // 5. Center: Big Green Star (#1DD129, border #17A921) + Tier number
    uint32_t day_in_cycle = ((display_day - 1) % 28) + 1;
    uint32_t star_tier = ((day_in_cycle - 1) / 7) + 1;
    if (star_tier > 4) star_tier = 4;

    float star_cx = -12.0f;
    float star_cy = -half_h + 55.0f;
    draw_star(renderer, star_cx, star_cy, 18.0f, 8.5f,
              RR_COLOR_STAR_FILL, RR_COLOR_STAR_BORDER, 2.4f);

    // Tier number next to star
    char star_text[16];
    snprintf(star_text, sizeof star_text, "%u", star_tier);
    rr_renderer_set_text_align(renderer, 0); // Left align
    rr_renderer_set_text_size(renderer, 22.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, star_text, 10.0f, star_cy);
    rr_renderer_set_text_align(renderer, 1); // Restore center

    // 6. Status Area
    float status_y = -half_h + 96.0f;
    float mx = (game->input_data->mouse_x - this->abs_x) / scale;
    float my = (game->input_data->mouse_y - this->abs_y) / scale;

    if (streak->can_claim)
    {
        // Glowing Claim Button
        float pulse = 1.0f + 0.03f * sinf(streak->local_timer * 6.0f);
        float btn_w = 170.0f * pulse;
        float btn_h = 28.0f * pulse;
        float btn_r = 3.0f;

        uint8_t hover_claim = (fabsf(mx) <= btn_w / 2.0f &&
                               fabsf(my - status_y) <= btn_h / 2.0f);

        rr_renderer_set_fill(renderer, hover_claim ? 0xff22c55e : RR_COLOR_STAR_FILL);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, -btn_w / 2.0f, status_y - btn_h / 2.0f,
                               btn_w, btn_h, btn_r);
        rr_renderer_fill(renderer);

        rr_renderer_set_stroke(renderer, RR_COLOR_STAR_BORDER);
        rr_renderer_set_line_width(renderer, 2.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, -btn_w / 2.0f, status_y - btn_h / 2.0f,
                               btn_w, btn_h, btn_r);
        rr_renderer_stroke(renderer);

        rr_renderer_set_text_size(renderer, 13.0f);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_fill_text(renderer,
                              next_is_chest ? "OPEN CHEST - 100 STARS" : "CLAIM REWARD!",
                              0.0f, status_y);

        // Warning if nearing 48h reset window
        if (streak->last_claim_time > 0)
        {
            time_t now = time(NULL);
            if (now > 0 && (uint32_t)now < streak->last_claim_time + 172800)
            {
                uint32_t reset_left = (streak->last_claim_time + 172800) - (uint32_t)now;
                uint32_t rh = reset_left / 3600;
                uint32_t rm = (reset_left % 3600) / 60;
                char warn_buf[64];
                snprintf(warn_buf, sizeof warn_buf, "Resets to Day 1 in %02uh %02um!", rh, rm);
                rr_renderer_set_text_size(renderer, 9.5f);
                rr_renderer_set_fill(renderer, 0xfffde047);
                rr_renderer_fill_text(renderer, warn_buf, 0.0f, status_y + 19.0f);
            }
        }
    }
    else
    {
        // Countdown text
        uint32_t secs = streak->cooldown_seconds_left;
        uint32_t hours = secs / 3600;
        uint32_t mins = (secs % 3600) / 60;
        uint32_t rem_secs = secs % 60;

        char time_buf[64];
        snprintf(time_buf, sizeof time_buf, "Next drop in %02uh %02um %02us",
                 hours, mins, rem_secs);
        rr_renderer_set_text_size(renderer, 11.5f);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_fill_text(renderer, time_buf, 0.0f, status_y - 8.0f);

        // Display exact date, month, year, hour, minute, second of last claim
        if (streak->last_claim_time > 0)
        {
            time_t lt_sec = (time_t)streak->last_claim_time;
            struct tm *lt = localtime(&lt_sec);
            if (lt)
            {
                char claim_str[64];
                snprintf(claim_str, sizeof claim_str, "%02d/%02d/%04d %02d:%02d:%02d",
                         lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900,
                         lt->tm_hour, lt->tm_min, lt->tm_sec);
                rr_renderer_set_text_size(renderer, 10.0f);
                rr_renderer_set_fill(renderer, 0xffd8b4fe);
                rr_renderer_fill_text(renderer, claim_str, 0.0f, status_y + 8.0f);
            }
        }
        else
        {
            rr_renderer_set_text_size(renderer, 11.0f);
            rr_renderer_set_fill(renderer, 0xffedd8ff);
            rr_renderer_fill_text(renderer, "to claim rewards.", 0.0f, status_y + 7.0f);
        }

        // Next chest milestone info
        char chest_buf[64];
        if (next_is_chest)
            snprintf(chest_buf, sizeof chest_buf, "Chest ready: 100 stars");
        else
        {
            uint32_t days_to_chest = 7 - (next_day % 7);
            snprintf(chest_buf, sizeof chest_buf, "Chest in %u day%s (100 stars)",
                     days_to_chest, days_to_chest == 1 ? "" : "s");
        }
        rr_renderer_set_text_size(renderer, 10.0f);
        rr_renderer_set_fill(renderer, 0xfffde047);
        rr_renderer_fill_text(renderer, chest_buf, 0.0f, status_y + 20.0f);
    }

    // 7. Active Drop Buff / (OVER) Pill (Image 1)
    float pill_y = half_h - 48.0f;
    float pill_w = 172.0f;
    float pill_h = 26.0f;
    float pill_r = 13.0f; // capsule

    rr_renderer_set_fill(renderer, 0xee2c1f3c); // Dark capsule
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -pill_w / 2.0f, pill_y - pill_h / 2.0f,
                           pill_w, pill_h, pill_r);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, RR_COLOR_PANEL_BORDER);
    rr_renderer_set_line_width(renderer, 1.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -pill_w / 2.0f, pill_y - pill_h / 2.0f,
                           pill_w, pill_h, pill_r);
    rr_renderer_stroke(renderer);

    // Pill indicator dot & text
    float dot_x = -pill_w / 2.0f + 16.0f;
    char buff_buf[64];

    if (streak->drop_buff_seconds_left > 0 && streak->drop_multiplier > 1)
    {
        // Buff ACTIVE: green pulsing dot
        float pulse = 1.0f + 0.15f * sinf(streak->local_timer * 5.0f);
        rr_renderer_set_fill(renderer, RR_COLOR_STAR_FILL);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, dot_x, pill_y, 4.5f * pulse);
        rr_renderer_fill(renderer);

        uint32_t b_mins = streak->drop_buff_seconds_left / 60;
        uint32_t b_secs = streak->drop_buff_seconds_left % 60;
        snprintf(buff_buf, sizeof buff_buf, "%ux drops (%02um %02us)",
                 streak->drop_multiplier, b_mins, b_secs);
    }
    else
    {
        // Buff EXPIRED: amber circle, "(OVER)" text like Image 1
        rr_renderer_set_fill(renderer, 0xffeab308);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, dot_x, pill_y, 5.0f);
        rr_renderer_fill(renderer);

        uint8_t disp_mult = streak->drop_multiplier > 1 ? streak->drop_multiplier : 2;
        snprintf(buff_buf, sizeof buff_buf, "%ux drops (OVER)", disp_mult);
    }

    rr_renderer_set_text_size(renderer, 12.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, buff_buf, 6.0f, pill_y);

    // 8. "View Rewards" Button
    float view_btn_y = half_h - 18.0f;
    float view_btn_w = 140.0f;
    float view_btn_h = 24.0f;
    float view_btn_r = 3.0f;

    uint8_t hover_view = (fabsf(mx) <= view_btn_w / 2.0f &&
                          fabsf(my - view_btn_y) <= view_btn_h / 2.0f);

    rr_renderer_set_fill(renderer, hover_view ? 0xffa882d2 : 0xff7e5ca6);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -view_btn_w / 2.0f, view_btn_y - view_btn_h / 2.0f,
                           view_btn_w, view_btn_h, view_btn_r);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, RR_COLOR_PANEL_BORDER);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -view_btn_w / 2.0f, view_btn_y - view_btn_h / 2.0f,
                           view_btn_w, view_btn_h, view_btn_r);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_size(renderer, 12.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, "View Rewards", 0.0f, view_btn_y);

    // 9. Card Outer Border (#735793) - drawn at top layer
    rr_renderer_set_stroke(renderer, RR_COLOR_PANEL_BORDER);
    rr_renderer_set_line_width(renderer, 3.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w, -half_h, w, h, corner_r);
    rr_renderer_stroke(renderer);
}

// // Render State 2: Season Pass Horizontal Track
static void render_state_season_pass_track(struct rr_ui_element *this,
                                           struct rr_game *game,
                                           struct rr_renderer *renderer,
                                           float scale)
{
    float w = this->width;
    float h = this->height;
    float half_w = w / 2.0f;
    float half_h = h / 2.0f;
    float corner_r = 0.0f; // Square outer corners

    struct rr_daily_streak_state *streak = &game->daily_streak;
    uint32_t current_streak = streak->streak_count;

    // 1. Box Shadow
    rr_renderer_set_fill(renderer, 0x33000000);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w + 3.0f, -half_h + 4.0f, w, h, corner_r);
    rr_renderer_fill(renderer);

    // 2. Background (#8E6BB5)
    rr_renderer_set_fill(renderer, RR_COLOR_PANEL_BG);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w, -half_h, w, h, corner_r);
    rr_renderer_fill(renderer);

    // Spooky Black Header Banner (#120c1a)
    rr_renderer_set_fill(renderer, RR_COLOR_SPOOKY_BLACK_BAR);
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, -half_w, -half_h, w, 44.0f);
    rr_renderer_fill(renderer);

    // Divider line below header
    rr_renderer_set_stroke(renderer, RR_COLOR_SPOOKY_DIVIDER);
    rr_renderer_set_line_width(renderer, 1.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -half_w, -half_h + 44.0f);
    rr_renderer_line_to(renderer, half_w, -half_h + 44.0f);
    rr_renderer_stroke(renderer);

    // Corner Cobwebs (Translucent White Petal Web Style)
    draw_spiderweb_corner(renderer, -half_w, -half_h, 75.0f, 1, 1);
    draw_spiderweb_corner(renderer, half_w, -half_h, 68.0f, -1, 1);
    draw_spiderweb_corner(renderer, -half_w, half_h, 54.0f, 1, -1);

    // Hanging Spider from top-left web
    draw_dangling_spider(renderer, -half_w + 58.0f, -half_h, 24.0f, 5.0f);

    // Crawling Spider on bottom-left web
    draw_spider(renderer, -half_w + 32.0f, half_h - 26.0f, 4.5f);

    // 3. Header Bar:
    // Left: Stars Counter Badge with Halloween Mob Pumpkin
    float star_badge_x = -half_w + 24.0f;
    float star_badge_y = -half_h + 22.0f;
    draw_pumpkin(renderer, star_badge_x, star_badge_y, 11.0f);
    draw_star(renderer, star_badge_x + 22.0f, star_badge_y, 9.0f, 4.2f,
              RR_COLOR_STAR_FILL, RR_COLOR_STAR_BORDER, 1.5f);

    char star_buf[64];
    snprintf(star_buf, sizeof star_buf, "%u STARS  |  Day #%u/28",
             streak->stars, current_streak == 0 ? 1 : current_streak);
    rr_renderer_set_text_align(renderer, 0); // Left align
    rr_renderer_set_text_baseline(renderer, 1); // Middle
    rr_renderer_set_text_size(renderer, 13.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, star_buf, star_badge_x + 36.0f, star_badge_y);

    // Center: Halloween Spooky Ribbon Title with Bats
    draw_bat(renderer, -160.0f, -half_h + 22.0f, 13.0f);
    draw_bat(renderer, 160.0f, -half_h + 22.0f, 13.0f);

    rr_renderer_set_text_align(renderer, 1); // Center
    rr_renderer_set_text_size(renderer, 16.5f);
    rr_renderer_set_fill(renderer, 0xfffde047); // Spooky glowing gold
    rr_renderer_fill_text(renderer, "HALLOWEEN EVENT: SPOOKY STREAK", 0.0f, -half_h + 22.0f);

    // Right: Close 'X' Button
    float close_x = half_w - 22.0f;
    float close_y = -half_h + 22.0f;
    float close_size = 24.0f;
    float mx = (game->input_data->mouse_x - this->abs_x) / scale;
    float my = (game->input_data->mouse_y - this->abs_y) / scale;
    uint8_t hover_close = (fabsf(mx - close_x) <= close_size / 2.0f &&
                           fabsf(my - close_y) <= close_size / 2.0f);

    rr_renderer_set_fill(renderer, hover_close ? 0xffef4444 : 0xffdc2626);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, close_x - close_size / 2.0f,
                           close_y - close_size / 2.0f, close_size, close_size, 3.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, 0xff991b1b);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, close_x - close_size / 2.0f,
                           close_y - close_size / 2.0f, close_size, close_size, 3.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_size(renderer, 14.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, "X", close_x, close_y);

    // 4. Track Viewport & Geometry (28 Days)
    float card_w = 110.0f;
    float card_h = 175.0f;
    float card_spacing = 126.0f;
    float card_cy = 10.0f;

    float vp_x = -half_w + 34.0f;
    float vp_w = w - 68.0f;
    float vp_y = -half_h + 44.0f;
    float vp_h = h - 44.0f - 38.0f;

    float start_x = vp_x + 12.0f + card_w / 2.0f;
    float rail_y = card_cy - card_h / 2.0f + 24.0f;
    float rail_left = start_x - streak->scroll_x;
    float rail_right = start_x + 27.0f * card_spacing - streak->scroll_x;

    // Viewport Clipping: Rail and cards NEVER poke outside the track area!
    struct rr_renderer_context_state vp_clip;
    rr_renderer_context_state_init(renderer, &vp_clip);
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, vp_x, vp_y, vp_w, vp_h);
    rr_renderer_clip(renderer);

    // Spooky Black Track Well Background (#140d1e)
    rr_renderer_set_fill(renderer, RR_COLOR_SPOOKY_WELL_BG);
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, vp_x, vp_y, vp_w, vp_h);
    rr_renderer_fill(renderer);

    // Rail background line (strictly clamped within viewport)
    float draw_rail_l = fmaxf(rail_left, vp_x);
    float draw_rail_r = fminf(rail_right, vp_x + vp_w);
    if (draw_rail_r > draw_rail_l)
    {
        rr_renderer_set_stroke(renderer, 0xff5a397e);
        rr_renderer_set_line_width(renderer, 5.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, draw_rail_l, rail_y);
        rr_renderer_line_to(renderer, draw_rail_r, rail_y);
        rr_renderer_stroke(renderer);
    }

    // Filled green rail line up to current streak (strictly clamped within viewport)
    if (current_streak > 0)
    {
        uint32_t active_node = current_streak > 28 ? 28 : current_streak;
        float filled_right = start_x + (active_node - 1) * card_spacing - streak->scroll_x;
        float draw_f_l = fmaxf(rail_left, vp_x);
        float draw_f_r = fminf(filled_right, vp_x + vp_w);
        if (draw_f_r > draw_f_l)
        {
            rr_renderer_set_stroke(renderer, RR_COLOR_STAR_FILL);
            rr_renderer_set_line_width(renderer, 5.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, draw_f_l, rail_y);
            rr_renderer_line_to(renderer, draw_f_r, rail_y);
            rr_renderer_stroke(renderer);
        }
    }

    // Render cards within visible viewport
    for (uint32_t day = 1; day <= 28; ++day)
    {
        float cx = start_x + (day - 1) * card_spacing - streak->scroll_x;
        if (cx < vp_x - card_w * 0.6f || cx > vp_x + vp_w + card_w * 0.6f)
            continue; // Clipped out of screen

        uint32_t week = (day - 1) / 7;
        uint32_t day_of_week = (day - 1) % 7;
        uint8_t is_claimed = (day <= current_streak);
        uint8_t is_today = (day == current_streak + 1);
        uint8_t is_milestone = (day == 7 || day == 14 || day == 21 || day == 28);

        // Multipliers:
        // Week 1 (Days 1..7): 2x drop
        // Week 2+ (Days 8..28): Mon-Fri = 3x drop, Sat-Sun = 4x drop
        uint32_t mult = 2;
        if (week > 0)
        {
            mult = (day_of_week >= 5) ? 4 : 3;
        }

        uint32_t base_stars = week + 1;
        uint32_t stars = is_milestone ? 100
                                      : ((day_of_week >= 5) ? (base_stars * 2) : base_stars);

        // Card styling
        uint32_t card_bg = 0xff75539b;
        uint32_t card_border = 0xff5a397e;
        float border_w = 1.8f;

        if (is_claimed)
        {
            card_bg = 0xff66468c;
            card_border = 0xff4d2e70;
        }
        else if (is_today)
        {
            card_bg = 0xff8c63b8;
            card_border = RR_COLOR_STAR_FILL;
            border_w = 2.5f;
        }
        else if (is_milestone)
        {
            card_bg = 0xff7e5ba7;
            card_border = 0xfffacc15; // Golden milestone border
            border_w = 2.0f;
        }

        // Card Shadow
        rr_renderer_set_fill(renderer, 0x18000000);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, cx - card_w / 2.0f + 1.5f,
                               card_cy - card_h / 2.0f + 2.0f, card_w, card_h, 3.0f);
        rr_renderer_fill(renderer);

        // Card Background
        rr_renderer_set_fill(renderer, card_bg);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, cx - card_w / 2.0f,
                               card_cy - card_h / 2.0f, card_w, card_h, 3.0f);
        rr_renderer_fill(renderer);

        // Card Border
        rr_renderer_set_stroke(renderer, card_border);
        rr_renderer_set_line_width(renderer, border_w);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, cx - card_w / 2.0f,
                               card_cy - card_h / 2.0f, card_w, card_h, 3.0f);
        rr_renderer_stroke(renderer);

        // Day Header Tag at top of card
        char day_title[32];
        snprintf(day_title, sizeof day_title, "DAY %u", day);

        rr_renderer_set_text_align(renderer, 1); // Center
        rr_renderer_set_text_size(renderer, 12.0f);
        rr_renderer_set_fill(renderer, is_milestone ? 0xfffef08a : 0xffffffff);
        rr_renderer_fill_text(renderer, day_title, cx, card_cy - card_h / 2.0f + 13.0f);

        // Milestone Diamond node on the rail
        float node_size = 6.0f;
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, cx, rail_y - node_size);
        rr_renderer_line_to(renderer, cx + node_size, rail_y);
        rr_renderer_line_to(renderer, cx, rail_y + node_size);
        rr_renderer_line_to(renderer, cx - node_size, rail_y);
        rr_renderer_close_path(renderer);

        if (is_claimed)
        {
            rr_renderer_set_fill(renderer, RR_COLOR_STAR_FILL);
            rr_renderer_fill(renderer);
        }
        else if (is_today)
        {
            rr_renderer_set_fill(renderer, RR_COLOR_STAR_FILL);
            rr_renderer_fill(renderer);
            rr_renderer_set_stroke(renderer, 0xffffffff);
            rr_renderer_set_line_width(renderer, 1.5f);
            rr_renderer_stroke(renderer);
        }
        else
        {
            rr_renderer_set_fill(renderer, 0xff5a397e);
            rr_renderer_fill(renderer);
        }

        // Visual Graphic:
        if (is_milestone)
        {
            // Draw Spooky Halloween Milestone Chest
            draw_spooky_chest(renderer, cx, card_cy - 12.0f, 38.0f, 32.0f);

            // Stars bonus below chest
            draw_star(renderer, cx - 18.0f, card_cy + 16.0f, 8.5f, 4.0f,
                      RR_COLOR_STAR_FILL, RR_COLOR_STAR_BORDER, 1.4f);
            char st_str[16];
            snprintf(st_str, sizeof st_str, "+%u", stars);
            rr_renderer_set_text_align(renderer, 0); // Left align
            rr_renderer_set_text_size(renderer, 13.0f);
            rr_renderer_set_fill(renderer, 0xfffef08a);
            rr_renderer_fill_text(renderer, st_str, cx - 6.0f, card_cy + 16.0f);
            rr_renderer_set_text_align(renderer, 1); // Center
        }
        else
        {
            // Big Green Star
            draw_star(renderer, cx - 16.0f, card_cy - 10.0f, 15.0f, 7.0f,
                      RR_COLOR_STAR_FILL, RR_COLOR_STAR_BORDER, 2.0f);
            char st_str[16];
            snprintf(st_str, sizeof st_str, "+%u", stars);
            rr_renderer_set_text_align(renderer, 0); // Left align
            rr_renderer_set_text_size(renderer, 16.0f);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_fill_text(renderer, st_str, cx + 5.0f, card_cy - 10.0f);
            rr_renderer_set_text_align(renderer, 1); // Center
        }

        // Drop Buff Badge Pill
        float buff_pill_y = card_cy + 36.0f;
        float buff_pill_w = 88.0f;
        float buff_pill_h = 19.0f;
        rr_renderer_set_fill(renderer, 0xbb2c1f3c); // Dark backing
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, cx - buff_pill_w / 2.0f,
                               buff_pill_y - buff_pill_h / 2.0f,
                               buff_pill_w, buff_pill_h, 9.5f);
        rr_renderer_fill(renderer);

        char drop_label[32];
        snprintf(drop_label, sizeof drop_label, "%ux DROP", mult);
        rr_renderer_set_text_size(renderer, 10.5f);
        if (mult == 2)
            rr_renderer_set_fill(renderer, 0xfffef08a);
        else if (mult == 3)
            rr_renderer_set_fill(renderer, 0xff93c5fd);
        else
            rr_renderer_set_fill(renderer, 0xff4ade80);
        rr_renderer_fill_text(renderer, drop_label, cx, buff_pill_y);

        // Bottom Action Button / Badge
        float btn_y = card_cy + card_h / 2.0f - 18.0f;
        float btn_w = 92.0f;
        float btn_h = 24.0f;

        if (is_claimed)
        {
            // Claimed Badge
            rr_renderer_set_fill(renderer, 0x44000000);
            rr_renderer_begin_path(renderer);
            rr_renderer_round_rect(renderer, cx - btn_w / 2.0f,
                                   btn_y - btn_h / 2.0f, btn_w, btn_h, 3.0f);
            rr_renderer_fill(renderer);

            rr_renderer_set_text_size(renderer, 11.0f);
            rr_renderer_set_fill(renderer, 0xff86efac);
            rr_renderer_fill_text(renderer, "CLAIMED", cx, btn_y);
        }
        else if (is_today && streak->can_claim)
        {
            // Glowing CLAIM! button
            float pulse = 1.0f + 0.04f * sinf(streak->local_timer * 7.0f);
            float c_w = btn_w * pulse;
            float c_h = btn_h * pulse;

            uint8_t hover_btn = (fabsf(mx - cx) <= c_w / 2.0f &&
                                 fabsf(my - btn_y) <= c_h / 2.0f);

            rr_renderer_set_fill(renderer, hover_btn ? 0xff22c55e : RR_COLOR_STAR_FILL);
            rr_renderer_begin_path(renderer);
            rr_renderer_round_rect(renderer, cx - c_w / 2.0f,
                                   btn_y - c_h / 2.0f, c_w, c_h, 3.0f);
            rr_renderer_fill(renderer);

            rr_renderer_set_stroke(renderer, RR_COLOR_STAR_BORDER);
            rr_renderer_set_line_width(renderer, 1.8f);
            rr_renderer_begin_path(renderer);
            rr_renderer_round_rect(renderer, cx - c_w / 2.0f,
                                   btn_y - c_h / 2.0f, c_w, c_h, 3.0f);
            rr_renderer_stroke(renderer);

            rr_renderer_set_text_size(renderer, 12.0f);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_fill_text(renderer, "CLAIM!", cx, btn_y);
        }
        else if (is_today && !streak->can_claim)
        {
            // Waiting timer badge
            uint32_t secs = streak->cooldown_seconds_left;
            uint32_t hours = secs / 3600;
            uint32_t mins = (secs % 3600) / 60;
            char timer_str[32];
            snprintf(timer_str, sizeof timer_str, "in %02uh %02um", hours, mins);

            rr_renderer_set_fill(renderer, 0x44000000);
            rr_renderer_begin_path(renderer);
            rr_renderer_round_rect(renderer, cx - btn_w / 2.0f,
                                   btn_y - btn_h / 2.0f, btn_w, btn_h, 3.0f);
            rr_renderer_fill(renderer);

            rr_renderer_set_text_size(renderer, 10.5f);
            rr_renderer_set_fill(renderer, 0xffedd8ff);
            rr_renderer_fill_text(renderer, timer_str, cx, btn_y);
        }
        else
        {
            // Locked future day
            rr_renderer_set_fill(renderer, 0x33000000);
            rr_renderer_begin_path(renderer);
            rr_renderer_round_rect(renderer, cx - btn_w / 2.0f,
                                   btn_y - btn_h / 2.0f, btn_w, btn_h, 3.0f);
            rr_renderer_fill(renderer);

            rr_renderer_set_text_size(renderer, 10.5f);
            rr_renderer_set_fill(renderer, 0xffd8b4fe);
            rr_renderer_fill_text(renderer, "LOCKED", cx, btn_y);
        }
    }

    // Free Viewport Clipping
    rr_renderer_context_state_free(renderer, &vp_clip);

    // 5. Navigation Buttons on Sides (Drawn on top outside clip):
    float nav_w = 26.0f;
    float nav_h = 58.0f;
    float left_btn_x = -half_w + 17.0f;
    float right_btn_x = half_w - 17.0f;
    float nav_y = card_cy;

    uint8_t hover_left = (fabsf(mx - left_btn_x) <= nav_w / 2.0f &&
                          fabsf(my - nav_y) <= nav_h / 2.0f);
    uint8_t hover_right = (fabsf(mx - right_btn_x) <= nav_w / 2.0f &&
                           fabsf(my - nav_y) <= nav_h / 2.0f);

    // Left Button '<'
    rr_renderer_set_fill(renderer, hover_left ? 0xcc4c2d73 : 0xaa3b215c);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, left_btn_x - nav_w / 2.0f,
                           nav_y - nav_h / 2.0f, nav_w, nav_h, 4.0f);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, RR_COLOR_PANEL_BORDER);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, left_btn_x - nav_w / 2.0f,
                           nav_y - nav_h / 2.0f, nav_w, nav_h, 4.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_size(renderer, 17.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, "<", left_btn_x, nav_y);

    // Right Button '>'
    rr_renderer_set_fill(renderer, hover_right ? 0xcc4c2d73 : 0xaa3b215c);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, right_btn_x - nav_w / 2.0f,
                           nav_y - nav_h / 2.0f, nav_w, nav_h, 4.0f);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, RR_COLOR_PANEL_BORDER);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, right_btn_x - nav_w / 2.0f,
                           nav_y - nav_h / 2.0f, nav_w, nav_h, 4.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_size(renderer, 17.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, ">", right_btn_x, nav_y);

    // 6. Footer Bar (Halloween Event Decoration & Spooky Black #120c1a)
    rr_renderer_set_fill(renderer, RR_COLOR_SPOOKY_BLACK_BAR);
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, -half_w, half_h - 36.0f, w, 36.0f);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, RR_COLOR_SPOOKY_DIVIDER);
    rr_renderer_set_line_width(renderer, 1.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -half_w, half_h - 36.0f);
    rr_renderer_line_to(renderer, half_w, half_h - 36.0f);
    rr_renderer_stroke(renderer);

    float footer_y = half_h - 18.0f;
    float footer_pumpkin_x = -half_w + 24.0f;
    draw_pumpkin(renderer, footer_pumpkin_x, footer_y, 9.5f);

    rr_renderer_set_text_align(renderer, 0); // Left align
    rr_renderer_set_text_size(renderer, 11.0f);
    if (streak->last_claim_time > 0)
    {
        time_t lt_sec = (time_t)streak->last_claim_time;
        struct tm *lt = localtime(&lt_sec);
        if (lt)
        {
            char claim_footer[96];
            snprintf(claim_footer, sizeof claim_footer,
                     "Last Claim: %02d/%02d/%04d %02d:%02d:%02d | 24h Cooldown (48h Reset)",
                     lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900,
                     lt->tm_hour, lt->tm_min, lt->tm_sec);
            rr_renderer_set_fill(renderer, 0xffe9d5ff);
            rr_renderer_fill_text(renderer, claim_footer, footer_pumpkin_x + 16.0f, footer_y);
        }
        else
        {
            rr_renderer_set_fill(renderer, 0xfff5d0fe);
            rr_renderer_fill_text(renderer,
                                  "Spooky Halloween Event  |  Log in daily to claim Spooky Stars & Drop Buffs!",
                                  footer_pumpkin_x + 16.0f, footer_y);
        }
    }
    else
    {
        rr_renderer_set_fill(renderer, 0xfff5d0fe);
        rr_renderer_fill_text(renderer,
                              "Spooky Halloween Event  |  Log in daily to claim Spooky Stars & Drop Buffs!",
                              footer_pumpkin_x + 16.0f, footer_y);
    }

    // Footer right: Drop Buff status / Reset countdown
    char buff_info[64];
    if (streak->can_claim && streak->last_claim_time > 0)
    {
        time_t now = time(NULL);
        if (now > 0 && (uint32_t)now < streak->last_claim_time + 172800)
        {
            uint32_t reset_left = (streak->last_claim_time + 172800) - (uint32_t)now;
            uint32_t rh = reset_left / 3600;
            uint32_t rm = (reset_left % 3600) / 60;
            snprintf(buff_info, sizeof buff_info, "Ready! Resets to Day 1 in %02uh %02um", rh, rm);
        }
        else
        {
            snprintf(buff_info, sizeof buff_info, "Ready to Claim!");
        }
    }
    else if (streak->drop_buff_seconds_left > 0 && streak->drop_multiplier > 1)
    {
        uint32_t bm = streak->drop_buff_seconds_left / 60;
        uint32_t bs = streak->drop_buff_seconds_left % 60;
        snprintf(buff_info, sizeof buff_info, "Current Buff: %ux drops (%02um %02us left)",
                 streak->drop_multiplier, bm, bs);
    }
    else
    {
        uint8_t dm = streak->drop_multiplier > 1 ? streak->drop_multiplier : 2;
        snprintf(buff_info, sizeof buff_info, "Drop Buff: %ux drops (OVER)", dm);
    }

    rr_renderer_set_text_align(renderer, 2); // Right align
    rr_renderer_set_text_size(renderer, 11.5f);
    rr_renderer_set_fill(renderer, (streak->drop_buff_seconds_left > 0) ? 0xff86efac : 0xfffde047);
    rr_renderer_fill_text(renderer, buff_info, half_w - 16.0f, footer_y);
    rr_renderer_set_text_align(renderer, 1); // Restore center

    // 7. Outer Border (#735793) - drawn at the very top layer
    rr_renderer_set_stroke(renderer, RR_COLOR_PANEL_BORDER);
    rr_renderer_set_line_width(renderer, 3.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w, -half_h, w, h, corner_r);
    rr_renderer_stroke(renderer);
}

static void daily_streak_modal_on_render(struct rr_ui_element *this,
                                         struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    float scale = renderer->scale;
    rr_renderer_scale(renderer, scale);

    struct rr_daily_streak_state *streak = &game->daily_streak;
    float ease_entry = 1.0f - powf(1.0f - streak->entry_anim, 3.0f);
    float t_open = streak->open_anim;
    float ease_open = 1.0f - powf(1.0f - t_open, 3.0f);

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // Apply smooth entry fade
    if (ease_entry < 0.999f)
        rr_renderer_set_global_alpha(renderer, ease_entry);

    if (streak->view_mode == 1)
    {
        if (t_open < 0.35f)
        {
            // First phase of opening: gracefully fade out compact card while expanding
            float card_fade = 1.0f - (t_open / 0.35f);
            rr_renderer_set_global_alpha(renderer, (ease_entry < 0.999f ? ease_entry : 1.0f) * card_fade);
            float pop = 1.0f - t_open * 0.12f;
            rr_renderer_scale(renderer, pop);
            render_state_compact(this, game, renderer, scale);
        }
        else
        {
            // Second phase of opening: smoothly pop in and fade in season pass track
            float track_fade = (t_open - 0.35f) / 0.65f;
            if (track_fade > 1.0f) track_fade = 1.0f;
            rr_renderer_set_global_alpha(renderer, (ease_entry < 0.999f ? ease_entry : 1.0f) * track_fade);
            float pop = 0.92f + 0.08f * ease_open;
            rr_renderer_scale(renderer, pop);
            render_state_season_pass_track(this, game, renderer, scale);
        }
    }
    else
    {
        if (t_open > 0.65f)
        {
            // First phase of closing: fade out season pass track
            float track_fade = (t_open - 0.65f) / 0.35f;
            rr_renderer_set_global_alpha(renderer, (ease_entry < 0.999f ? ease_entry : 1.0f) * track_fade);
            float pop = 0.94f + 0.06f * ease_open;
            rr_renderer_scale(renderer, pop);
            render_state_season_pass_track(this, game, renderer, scale);
        }
        else
        {
            // Second phase of closing: smoothly settle compact card
            float card_fade = 1.0f - (t_open / 0.65f);
            if (card_fade > 1.0f) card_fade = 1.0f;
            rr_renderer_set_global_alpha(renderer, (ease_entry < 0.999f ? ease_entry : 1.0f) * card_fade);
            float pop = 0.94f + 0.06f * (1.0f - ease_open);
            rr_renderer_scale(renderer, pop);
            render_state_compact(this, game, renderer, scale);
        }
    }

    rr_renderer_context_state_free(renderer, &state);
}

static void daily_streak_modal_on_event(struct rr_ui_element *this,
                                        struct rr_game *game)
{
    float scale = game->renderer->scale;
    float mx = (game->input_data->mouse_x - this->abs_x) / scale;
    float my = (game->input_data->mouse_y - this->abs_y) / scale;
    uint8_t lmb_up = (game->input_data->mouse_buttons_up_this_tick & 1);
    struct rr_daily_streak_state *streak = &game->daily_streak;

    if (streak->view_mode == 0)
    {
        // Ignore clicks during opening/closing transition
        if (streak->open_anim > 0.15f)
            return;

        // State 1: Compact Card
        float half_w = 210.0f / 2.0f;
        float half_h = 210.0f / 2.0f;

        // Check "View Rewards" button
        float view_btn_y = half_h - 18.0f;
        float view_btn_w = 140.0f;
        float view_btn_h = 24.0f;
        if (fabsf(mx) <= view_btn_w / 2.0f &&
            fabsf(my - view_btn_y) <= view_btn_h / 2.0f)
        {
            game->cursor = rr_game_cursor_pointer;
            if (lmb_up)
            {
                streak->view_mode = 1;
                // Auto-center scroll on current day
                float card_spacing = 126.0f;
                float vp_w = 740.0f - 68.0f;
                float max_sc = 27.0f * card_spacing - (vp_w - 110.0f - 24.0f);
                if (max_sc < 0.0f) max_sc = 0.0f;
                uint32_t cur = streak->streak_count;
                float center = (cur > 0 ? (float)(cur - 1) : 0.0f) * card_spacing - (vp_w * 0.5f - card_spacing * 0.5f);
                if (center < 0.0f)
                    center = 0.0f;
                if (center > max_sc)
                    center = max_sc;
                streak->scroll_x = streak->target_scroll_x = center;
                game->pressed = NULL;
                return;
            }
        }

        // Check "CLAIM REWARD!" button (when can_claim)
        float status_y = -half_h + 96.0f;
        if (streak->can_claim)
        {
            float claim_btn_w = 170.0f;
            float claim_btn_h = 28.0f;
            if (fabsf(mx) <= claim_btn_w / 2.0f &&
                fabsf(my - status_y) <= claim_btn_h / 2.0f)
            {
                game->cursor = rr_game_cursor_pointer;
                if (lmb_up)
                {
                    streak->can_claim = 0;
                    rr_game_send_claim_daily_streak(game);
                    game->pressed = NULL;
                    return;
                }
            }
        }
    }
    else
    {
        // Ignore clicks while opening animation is still transitioning
        if (streak->open_anim < 0.85f)
            return;

        // State 2: Season Pass Horizontal Track
        float half_w = this->width / 2.0f;
        float half_h = this->height / 2.0f;

        // Check Close 'X' Button
        float close_x = half_w - 22.0f;
        float close_y = -half_h + 22.0f;
        float close_size = 24.0f;
        if (fabsf(mx - close_x) <= close_size / 2.0f &&
            fabsf(my - close_y) <= close_size / 2.0f)
        {
            game->cursor = rr_game_cursor_pointer;
            if (lmb_up)
            {
                streak->view_mode = 0;
                game->pressed = NULL;
                return;
            }
        }

        // Navigation button '<'
        float nav_w = 26.0f;
        float nav_h = 58.0f;
        float left_btn_x = -half_w + 17.0f;
        float right_btn_x = half_w - 17.0f;
        float nav_y = 10.0f;
        float card_spacing = 126.0f;
        float vp_w = this->width - 68.0f;
        float max_sc = 27.0f * card_spacing - (vp_w - 110.0f - 24.0f);
        if (max_sc < 0.0f) max_sc = 0.0f;

        if (fabsf(mx - left_btn_x) <= nav_w / 2.0f &&
            fabsf(my - nav_y) <= nav_h / 2.0f)
        {
            game->cursor = rr_game_cursor_pointer;
            if (lmb_up)
            {
                streak->target_scroll_x -= card_spacing * 2.0f;
                if (streak->target_scroll_x < 0.0f)
                    streak->target_scroll_x = 0.0f;
                game->pressed = NULL;
                return;
            }
        }

        // Navigation button '>'
        if (fabsf(mx - right_btn_x) <= nav_w / 2.0f &&
            fabsf(my - nav_y) <= nav_h / 2.0f)
        {
            game->cursor = rr_game_cursor_pointer;
            if (lmb_up)
            {
                streak->target_scroll_x += card_spacing * 2.0f;
                if (streak->target_scroll_x > max_sc)
                    streak->target_scroll_x = max_sc;
                game->pressed = NULL;
                return;
            }
        }

        // Mouse wheel scrolling
        if (fabsf(game->input_data->scroll_delta) > 0.001f)
        {
            game->block_fov_adjustment = 1;
            streak->target_scroll_x -= game->input_data->scroll_delta * 40.0f;
            if (streak->target_scroll_x < 0.0f)
                streak->target_scroll_x = 0.0f;
            if (streak->target_scroll_x > max_sc)
                streak->target_scroll_x = max_sc;
        }

        // Check today's CLAIM! button on the card
        if (streak->can_claim)
        {
            uint32_t target_day = streak->streak_count + 1;
            if (target_day <= 28)
            {
                float start_x = (-half_w + 34.0f) + 12.0f + 110.0f / 2.0f;
                float today_cx = start_x + (target_day - 1) * card_spacing - streak->scroll_x;
                float btn_y = 10.0f + 175.0f / 2.0f - 18.0f;
                float btn_w = 92.0f;
                float btn_h = 24.0f;

                if (fabsf(mx - today_cx) <= btn_w / 2.0f &&
                    fabsf(my - btn_y) <= btn_h / 2.0f)
                {
                    game->cursor = rr_game_cursor_pointer;
                    if (lmb_up)
                    {
                        streak->can_claim = 0;
                        rr_game_send_claim_daily_streak(game);
                        game->pressed = NULL;
                        return;
                    }
                }
            }
        }
    }
}

static void daily_streak_modal_poll_events(struct rr_ui_element *this,
                                           struct rr_game *game)
{
    if (this->completely_hidden)
        return;

    rr_ui_element_check_if_focused(this, game);

    // If in State 2 (Season Pass Track), clicking outside collapses back to State 1
    if (game->daily_streak.view_mode == 1 &&
        (game->input_data->mouse_buttons_up_this_tick & 1))
    {
        if (!rr_ui_mouse_over(this, game))
        {
            game->daily_streak.view_mode = 0;
        }
    }
}

struct rr_ui_element *rr_ui_daily_streak_modal_init(struct rr_game *game)
{
    (void)game;
    struct rr_ui_element *this = rr_ui_element_init();
    this->h_justify = 1;
    this->v_justify = -1;
    this->x = -10.0f;
    this->y = 10.0f;
    this->width = this->abs_width = 210.0f;
    this->height = this->abs_height = 210.0f;
    this->should_show = daily_streak_modal_should_show;
    this->animate = daily_streak_modal_animate;
    this->on_render = daily_streak_modal_on_render;
    this->on_event = daily_streak_modal_on_event;
    this->poll_events = daily_streak_modal_poll_events;
    this->allow_overlap = 1;
    return this;
}
