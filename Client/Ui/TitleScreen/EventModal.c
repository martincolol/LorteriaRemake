#include <Client/Ui/TitleScreen/EventModal.h>
#include <Client/Ui/Ui.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>
#include <Client/Assets/Render.h>
#include <Shared/StaticData.h>
#include <Shared/pb.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* =========================================================================
 * 1. EVENT BUTTON (placed on Title Screen next to Biome buttons)
 * ========================================================================= */

static void event_button_animate(struct rr_ui_element *this,
                                 struct rr_game *game)
{
    rr_ui_default_animate(this, game);
    struct rr_ui_labeled_button_metadata *data = this->data;

    if (game->selected_biome == rr_biome_id_halloween)
    {
        data->text = "🎃 Halloween";
        rr_ui_set_background(this, 0xffd35400); // Glowing Pumpkin Orange
        this->stroke = 0xffffe14a;             // Gold accent rim
        this->stroke_width = 3.2f;
    }
    else
    {
        data->text = "🎃 Event";
        rr_ui_set_background(this, 0xff5a2a82); // Royal Spooky Violet
        this->stroke = 0xffba5c21;             // Pumpkin outline
        this->stroke_width = 2.4f;
    }
}

static void event_button_on_event(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        game->event_modal_open ^= 1;
        game->pressed = NULL;
    }
    game->cursor = rr_game_cursor_pointer;
    data->clickable = 1;
}

struct rr_ui_element *rr_ui_event_button_init(void)
{
    struct rr_ui_element *this = rr_ui_labeled_button_init("🎃 Event", 36, 0);
    this->animate = event_button_animate;
    this->on_event = event_button_on_event;
    this->stroke = 0xffba5c21;
    this->stroke_width = 2.4f;
    return this;
}

/* =========================================================================
 * 2. PROCEDURAL ICONS FOR EVENT MODAL
 * ========================================================================= */

static void draw_vector_padlock(struct rr_renderer *renderer, float cx, float cy, float s)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, cx, cy);
    rr_renderer_scale(renderer, s);

    // 1. Shackle (inverted U arch)
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_width(renderer, 2.2f);
    rr_renderer_set_stroke(renderer, 0xff8a9ba8);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -3.5f, 0.0f);
    rr_renderer_line_to(renderer, -3.5f, -3.0f);
    rr_renderer_bezier_curve_to(renderer, -3.5f, -6.5f, 3.5f, -6.5f, 3.5f, -3.0f);
    rr_renderer_line_to(renderer, 3.5f, 0.0f);
    rr_renderer_stroke(renderer);

    // 2. Body (rounded rect)
    rr_renderer_set_fill(renderer, 0xff4f5d6b);
    rr_renderer_set_stroke(renderer, 0xff2f3942);
    rr_renderer_set_line_width(renderer, 1.3f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -6.0f, -0.5f, 12.0f, 9.0f, 2.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3. Keyhole
    rr_renderer_set_fill(renderer, 0xff1c242a);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, 2.6f, 1.3f);
    rr_renderer_fill(renderer);

    rr_renderer_set_stroke(renderer, 0xff1c242a);
    rr_renderer_set_line_width(renderer, 1.2f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 2.6f);
    rr_renderer_line_to(renderer, 0.0f, 5.4f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &state);
}

static void draw_mini_christmas_icon(struct rr_renderer *renderer, float cx, float cy, float s)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, cx, cy);
    rr_renderer_scale(renderer, s);

    // Tree tiers
    rr_renderer_set_fill(renderer, 0xff2e4053);
    rr_renderer_set_stroke(renderer, 0xff1b2631);
    rr_renderer_set_line_width(renderer, 2.0f);

    // Top tier
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -22.0f);
    rr_renderer_line_to(renderer, 10.0f, -10.0f);
    rr_renderer_line_to(renderer, -10.0f, -10.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Mid tier
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -12.0f);
    rr_renderer_line_to(renderer, 15.0f, 2.0f);
    rr_renderer_line_to(renderer, -15.0f, 2.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Bottom tier
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 0.0f);
    rr_renderer_line_to(renderer, 19.0f, 14.0f);
    rr_renderer_line_to(renderer, -19.0f, 14.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Trunk
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, -3.5f, 14.0f, 7.0f, 7.0f);
    rr_renderer_set_fill(renderer, 0xff423326);
    rr_renderer_fill(renderer);

    // Snowflake dots
    rr_renderer_set_fill(renderer, 0xff85929e);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, -6.0f, -4.0f, 1.8f);
    rr_renderer_fill(renderer);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 5.0f, 6.0f, 1.8f);
    rr_renderer_fill(renderer);

    rr_renderer_context_state_free(renderer, &state);
}

/* =========================================================================
 * 3. EVENT SELECTOR POPUP MODAL
 * ========================================================================= */

static uint8_t event_modal_should_show(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    (void)this;
    return (!game->simulation_ready &&
            (game->event_modal_open || game->event_modal_anim > 0.005f));
}

static void event_modal_animate(struct rr_ui_element *this,
                                struct rr_game *game)
{
    float dt = (game->lerp_delta > 0.0f && game->lerp_delta < 0.1f) ? game->lerp_delta : 0.016f;
    float target_anim = game->event_modal_open ? 1.0f : 0.0f;
    float speed = 12.0f;
    game->event_modal_anim += (target_anim - game->event_modal_anim) * (1.0f - expf(-speed * dt));

    if (fabsf(target_anim - game->event_modal_anim) < 0.002f)
        game->event_modal_anim = target_anim;

    this->width = this->abs_width = 540.0f;
    this->height = this->abs_height = 360.0f;
    this->h_justify = 0; // Centered
    this->v_justify = 0; // Centered
    this->x = 0.0f;
    this->y = 0.0f;
}

static void event_modal_on_render(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    float scale = renderer->scale;
    rr_renderer_scale(renderer, scale);

    float t_anim = game->event_modal_anim;
    float ease = 1.0f - powf(1.0f - t_anim, 3.0f);
    if (ease < 0.005f)
        return;

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // 1. Semi-transparent dark vignette backdrop
    float scr_w = renderer->width / scale;
    float scr_h = renderer->height / scale;
    rr_renderer_set_global_alpha(renderer, ease * 0.72f);
    rr_renderer_set_fill(renderer, 0xff090611);
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, -scr_w * 0.5f, -scr_h * 0.5f, scr_w, scr_h);
    rr_renderer_fill(renderer);

    // Apply modal pop zoom
    rr_renderer_set_global_alpha(renderer, ease);
    float pop = 0.88f + 0.12f * ease;
    rr_renderer_scale(renderer, pop);

    float w = 540.0f;
    float h = 360.0f;
    float half_w = w * 0.5f;
    float half_h = h * 0.5f;
    // Exactly 5% border radius
    float corner_radius = h * 0.05f; // 18.0f

    // 2. Modal Frame (5% corner radius)
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w, -half_h, w, h, corner_radius);
    rr_renderer_set_fill(renderer, 0xf0161124); // Rich Deep Navy Violet
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xff4b316f);
    rr_renderer_set_line_width(renderer, 3.5f);
    rr_renderer_stroke(renderer);

    // Top Glowing Accent Line
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -half_w + 3.0f, -half_h + 3.0f, w - 6.0f, 5.0f, 2.5f);
    rr_renderer_set_fill(renderer, 0xfffa8136);
    rr_renderer_fill(renderer);

    // 3. Header: Pumpkin render + Title text (NO EMOJI)
    // Procedural mob pumpkin render next to title
    struct rr_renderer_context_state h_pstate;
    rr_renderer_context_state_init(renderer, &h_pstate);
    rr_renderer_translate(renderer, -145.0f, -half_h + 38.0f);
    rr_renderer_scale(renderer, 0.16f);
    rr_pumpkin_draw(renderer, 0.0f, 1);
    rr_renderer_context_state_free(renderer, &h_pstate);

    rr_renderer_set_text_align(renderer, 0);    // Left align next to pumpkin icon
    rr_renderer_set_text_baseline(renderer, 1); // Center
    rr_renderer_set_text_size(renderer, 20.0f);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_set_stroke(renderer, 0xff000000);
    rr_renderer_stroke_text(renderer, "SPECIAL EVENT EXPEDITIONS", -122.0f, -half_h + 38.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, "SPECIAL EVENT EXPEDITIONS", -122.0f, -half_h + 38.0f);

    // Subtitle
    rr_renderer_set_text_align(renderer, 1);    // Center
    rr_renderer_set_text_size(renderer, 13.0f);
    rr_renderer_set_fill(renderer, 0xffa89dbf);
    rr_renderer_fill_text(renderer, "Select an event to explore exclusive seasonal maps and mobs", 0.0f, -half_h + 64.0f);

    // Close 'X' Button at top-right (IDENTICAL to Settings panel close button style)
    float close_size = 25.0f;
    float close_x = half_w - close_size * 0.5f - 8.0f;
    float close_y = -half_h + close_size * 0.5f + 8.0f;
    float mouse_x = (game->input_data->mouse_x - this->abs_x) / scale;
    float mouse_y = (game->input_data->mouse_y - this->abs_y) / scale;
    uint8_t hover_close = (fabsf(mouse_x - close_x) <= close_size * 0.5f &&
                           fabsf(mouse_y - close_y) <= close_size * 0.5f);

    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_translate(renderer, close_x, close_y);
    if (hover_close)
        rr_renderer_add_color_filter(renderer, 0xff000000, 0.2f);
    rr_renderer_set_fill(renderer, 0x80fc3434);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -close_size * 0.5f, -close_size * 0.5f,
                           close_size, close_size, close_size * 0.25f);
    rr_renderer_fill(renderer);

    rr_renderer_set_line_width(renderer, close_size / 6.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_stroke(renderer, 0xcfffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -close_size * 0.25f, -close_size * 0.25f);
    rr_renderer_line_to(renderer, close_size * 0.25f, close_size * 0.25f);
    rr_renderer_move_to(renderer, -close_size * 0.25f, close_size * 0.25f);
    rr_renderer_line_to(renderer, close_size * 0.25f, -close_size * 0.25f);
    rr_renderer_stroke(renderer);
    rr_renderer_context_state_free(renderer, &cstate);

    // 4. Card 1: Halloween Event (ACTIVE / SELECTABLE)
    float card_w = 484.0f;
    float card_h = 98.0f;
    float card1_y = -half_h + 138.0f;
    uint8_t is_halloween_selected = (game->selected_biome == rr_biome_id_halloween);
    uint8_t hover_c1 = (fabsf(mouse_x) <= card_w * 0.5f && fabsf(mouse_y - card1_y) <= card_h * 0.5f);

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -card_w * 0.5f, card1_y - card_h * 0.5f, card_w, card_h, 12.0f);
    if (is_halloween_selected)
        rr_renderer_set_fill(renderer, 0xff35174c);
    else
        rr_renderer_set_fill(renderer, hover_c1 ? 0xff381b53 : 0xff25133a);
    rr_renderer_fill(renderer);

    if (is_halloween_selected)
    {
        rr_renderer_set_stroke(renderer, 0xffffe14a); // Gold outline
        rr_renderer_set_line_width(renderer, 3.2f);
    }
    else
    {
        rr_renderer_set_stroke(renderer, hover_c1 ? 0xfffa8136 : 0xff994e1d);
        rr_renderer_set_line_width(renderer, hover_c1 ? 2.6f : 2.0f);
    }
    rr_renderer_stroke(renderer);

    // Mob Pumpkin render inside Card 1 (reusing real mob pumpkin render)
    struct rr_renderer_context_state p1state;
    rr_renderer_context_state_init(renderer, &p1state);
    rr_renderer_translate(renderer, -card_w * 0.5f + 44.0f, card1_y);
    rr_renderer_scale(renderer, 0.32f);
    rr_pumpkin_draw(renderer, 0.0f, 1);
    rr_renderer_context_state_free(renderer, &p1state);

    // Text details (ample space, completely separated from action button)
    float text_x = -card_w * 0.5f + 84.0f;
    rr_renderer_set_text_align(renderer, 0); // Left align
    rr_renderer_set_text_size(renderer, 17.0f);
    rr_renderer_set_line_width(renderer, 2.5f);
    rr_renderer_set_stroke(renderer, 0xff1b0e27);
    rr_renderer_stroke_text(renderer, "Halloween Spooky Mire", text_x, card1_y - 20.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, "Halloween Spooky Mire", text_x, card1_y - 20.0f);

    rr_renderer_set_text_size(renderer, 12.0f);
    rr_renderer_set_fill(renderer, 0xffccafe6);
    rr_renderer_fill_text(renderer, "Face wild Pumpkins in the eerie marsh", text_x, card1_y + 3.0f);

    // Status tag: "● ACTIVE EVENT"
    rr_renderer_set_text_size(renderer, 11.0f);
    rr_renderer_set_fill(renderer, 0xff2ecc71);
    rr_renderer_fill_text(renderer, "● ACTIVE EVENT", text_x, card1_y + 24.0f);

    // Action button on right of Card 1
    float btn_w = 98.0f;
    float btn_h = 34.0f;
    float btn_x = card_w * 0.5f - btn_w * 0.5f - 14.0f;
    float btn_y = card1_y;

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, btn_x - btn_w * 0.5f, btn_y - btn_h * 0.5f, btn_w, btn_h, 8.0f);
    if (is_halloween_selected)
    {
        rr_renderer_set_fill(renderer, 0xffffe14a);
        rr_renderer_fill(renderer);
        rr_renderer_set_stroke(renderer, 0xffc4a618);
        rr_renderer_set_line_width(renderer, 2.0f);
        rr_renderer_stroke(renderer);

        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_size(renderer, 13.0f);
        rr_renderer_set_fill(renderer, 0xff1a1424);
        rr_renderer_fill_text(renderer, "✓ SELECTED", btn_x, btn_y);
    }
    else
    {
        rr_renderer_set_fill(renderer, 0xfffa8136);
        rr_renderer_fill(renderer);
        rr_renderer_set_stroke(renderer, 0xffba5c21);
        rr_renderer_set_line_width(renderer, 2.0f);
        rr_renderer_stroke(renderer);

        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_size(renderer, 13.0f);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_fill_text(renderer, "SELECT", btn_x, btn_y);
    }

    // 5. Card 2: Christmas Event (DISABLED / COMING SOON)
    float card2_y = -half_h + 252.0f;

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -card_w * 0.5f, card2_y - card_h * 0.5f, card_w, card_h, 12.0f);
    rr_renderer_set_fill(renderer, 0xff181c22); // Muted dark slate
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xff28313b);
    rr_renderer_set_line_width(renderer, 2.0f);
    rr_renderer_stroke(renderer);

    // Mini pine tree icon on left
    draw_mini_christmas_icon(renderer, -card_w * 0.5f + 44.0f, card2_y, 1.35f);

    // Text details (muted colors, ample space, no overlap)
    rr_renderer_set_text_align(renderer, 0); // Left align
    rr_renderer_set_text_size(renderer, 17.0f);
    rr_renderer_set_fill(renderer, 0xff667584);
    rr_renderer_fill_text(renderer, "Christmas Wonderland", text_x, card2_y - 20.0f);

    rr_renderer_set_text_size(renderer, 12.0f);
    rr_renderer_set_fill(renderer, 0xff47525d);
    rr_renderer_fill_text(renderer, "Snowy biome, winter monsters & gifts", text_x, card2_y + 3.0f);

    rr_renderer_set_text_size(renderer, 11.0f);
    rr_renderer_set_fill(renderer, 0xff515f6d);
    rr_renderer_fill_text(renderer, "● WINTER SEASON", text_x, card2_y + 24.0f);

    // Coming soon badge on right of Card 2 (disabled / non-clickable)
    float btn2_w = 120.0f;
    float btn2_h = 34.0f;
    float btn2_x = card_w * 0.5f - btn2_w * 0.5f - 14.0f;
    float btn2_y = card2_y;

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, btn2_x - btn2_w * 0.5f, btn2_y - btn2_h * 0.5f, btn2_w, btn2_h, 8.0f);
    rr_renderer_set_fill(renderer, 0xff222930);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xff35404b);
    rr_renderer_set_line_width(renderer, 1.6f);
    rr_renderer_stroke(renderer);

    // Procedural Vector Padlock (NO EMOJI!)
    float lock_x = btn2_x - 36.0f;
    float lock_y = btn2_y;
    draw_vector_padlock(renderer, lock_x, lock_y, 1.0f);

    // Text "COMING SOON" (NO EMOJI!)
    rr_renderer_set_text_align(renderer, 0); // Left align next to padlock
    rr_renderer_set_text_size(renderer, 11.5f);
    rr_renderer_set_fill(renderer, 0xff7a8996);
    rr_renderer_fill_text(renderer, "COMING SOON", lock_x + 10.0f, btn2_y);

    rr_renderer_context_state_free(renderer, &state);
}

static void event_modal_on_event(struct rr_ui_element *this,
                                 struct rr_game *game)
{
    float scale = game->renderer->scale;
    float mx = (game->input_data->mouse_x - this->abs_x) / scale;
    float my = (game->input_data->mouse_y - this->abs_y) / scale;
    uint8_t lmb_up = (game->input_data->mouse_buttons_up_this_tick & 1);

    float half_w = 540.0f * 0.5f;
    float half_h = 360.0f * 0.5f;

    // Check Close 'X' button (matches Settings panel close button)
    float close_size = 25.0f;
    float close_x = half_w - close_size * 0.5f - 8.0f;
    float close_y = -half_h + close_size * 0.5f + 8.0f;
    if (fabsf(mx - close_x) <= close_size * 0.5f && fabsf(my - close_y) <= close_size * 0.5f)
    {
        game->cursor = rr_game_cursor_pointer;
        if (lmb_up)
        {
            game->event_modal_open = 0;
            game->pressed = NULL;
            return;
        }
    }

    // Check Card 1: Halloween Event (Clickable)
    float card_w = 484.0f;
    float card_h = 98.0f;
    float card1_y = -half_h + 138.0f;
    if (fabsf(mx) <= card_w * 0.5f && fabsf(my - card1_y) <= card_h * 0.5f)
    {
        game->cursor = rr_game_cursor_pointer;
        if (lmb_up)
        {
            game->selected_biome = rr_biome_id_halloween;

            // If player is in a squad, broadcast the biome update to squad
            if (game->socket_ready)
            {
                struct proto_bug encoder;
                proto_bug_init(&encoder, RR_OUTGOING_PACKET);
                proto_bug_write_uint8(&encoder, game->socket.quick_verification, "qv");
                proto_bug_write_uint8(&encoder, rr_serverbound_squad_join, "header");
                proto_bug_write_uint8(&encoder, 2, "join type");
                proto_bug_write_uint8(&encoder, rr_biome_id_halloween, "biome");
                proto_bug_write_uint8(&encoder, game->wave_mode, "is_wave");
                proto_bug_write_uint8(&encoder, game->ancient_mode, "is_ancient");
                rr_websocket_send(&game->socket, encoder.current - encoder.start);
            }

            // Close modal after selecting
            game->event_modal_open = 0;
            game->pressed = NULL;
            return;
        }
    }

    // Card 2: Christmas Event is strictly non-clickable (preview only)

    // Click outside modal closes it
    if (lmb_up)
    {
        if (fabsf(mx) > half_w || fabsf(my) > half_h)
        {
            game->event_modal_open = 0;
            game->pressed = NULL;
            return;
        }
    }
}

static void event_modal_poll_events(struct rr_ui_element *this,
                                    struct rr_game *game)
{
    if (this->completely_hidden)
        return;

    rr_ui_element_check_if_focused(this, game);
}

struct rr_ui_element *rr_ui_event_modal_init(struct rr_game *game)
{
    (void)game;
    struct rr_ui_element *this = rr_ui_element_init();
    this->h_justify = 0;
    this->v_justify = 0;
    this->x = 0.0f;
    this->y = 0.0f;
    this->width = this->abs_width = 540.0f;
    this->height = this->abs_height = 360.0f;
    this->should_show = event_modal_should_show;
    this->animate = event_modal_animate;
    this->on_render = event_modal_on_render;
    this->on_event = event_modal_on_event;
    this->poll_events = event_modal_poll_events;
    this->allow_overlap = 1;
    return this;
}
