#include <Client/Ui/InGame/PotionBuffDisplay.h>
#include <Client/Ui/Engine.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Renderer/RenderWitchNPC.h>
#include <Client/InputData.h>
#include <Shared/Component/PlayerInfo.h>
#include <Client/Storage.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define RR_GET_NOW_SEC() (emscripten_get_now() / 1000.0)
#else
#include <time.h>
static inline double rr_get_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}
#define RR_GET_NOW_SEC() rr_get_now_sec()
#endif

extern bool rr_player_has_sponge(struct rr_game *game);
static struct rr_ui_element *potion_tooltip = NULL;

static float s_potion_x[7] = {0};

static const char *s_potion_names[7] = {
    "", "Swiftness", "Strength", "Quick Petal", "Vitality", "Fortune", "Iron Skin"
};

static const char *s_potion_effects[7] = {
    "",
    "+Movement Speed",
    "+Damage",
    "+Reload Speed",
    "+Max HP & Regen",
    "+Rare Drop Luck",
    "-Damage Taken"
};

static void get_potion_effect_display_str(uint8_t pid, uint8_t rarity, char *out, size_t out_sz)
{
    int buff_pct = 2 + 2 * (int)rarity;
    switch (pid)
    {
        case 1: snprintf(out, out_sz, "+%d%% Movement Speed", buff_pct); break;
        case 2: snprintf(out, out_sz, "+%d%% Damage", buff_pct); break;
        case 3: snprintf(out, out_sz, "+%d%% Reload Speed", buff_pct); break;
        case 4: snprintf(out, out_sz, "+%d%% Max HP & Regen", buff_pct); break;
        case 5: snprintf(out, out_sz, "+%d%% Rare Drop Luck", buff_pct); break;
        case 6: snprintf(out, out_sz, "-%d%% Damage Taken", buff_pct); break;
        default: snprintf(out, out_sz, "+%d%% Buff", buff_pct); break;
    }
}

static uint8_t potion_buff_display_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (game->cache.hide_ui || !game->simulation_ready || !game->player_info ||
        game->player_info->flower_id == RR_NULL_ENTITY)
        return 0;

    for (uint8_t p = 1; p < 7; ++p)
    {
        if (game->potion_buffs[p].active && game->potion_buffs[p].seconds_left > 0.0f)
            return 1;
    }
    return 0;
}

static void potion_buff_display_animate(struct rr_ui_element *this, struct rr_game *game)
{
    double now = RR_GET_NOW_SEC();

    // Countdown remaining seconds for each active potion independently using wall clock time
    for (uint8_t p = 1; p < 7; ++p)
    {
        if (game->potion_buffs[p].active)
        {
            if (game->potion_buffs[p].expire_time <= 0.0)
            {
                game->potion_buffs[p].expire_time = now + (double)game->potion_buffs[p].seconds_left;
            }

            double rem = game->potion_buffs[p].expire_time - now;
            if (rem <= 0.0)
            {
                game->potion_buffs[p].seconds_left = 0.0f;
                game->potion_buffs[p].expire_time = 0.0;
                game->potion_buffs[p].active = 0;
                game->potion_buffs[p].speed_multiplier = 1.0f;
                game->potion_buffs[p].damage_multiplier = 1.0f;
                s_potion_x[p] = 0.0f;
            }
            else
            {
                game->potion_buffs[p].seconds_left = (float)rem;
            }
        }
        else
        {
            s_potion_x[p] = 0.0f;
        }
    }

    // Keep legacy single potion_buff synced with potion 1 (Swiftness)
    game->potion_buff = game->potion_buffs[RR_POTION_SWIFTNESS];

    if (!game->primary_loadout || game->primary_loadout->elements.size < 7)
        return;

    uint32_t slot_count = 10;
    if (game->player_info && game->player_info->slot_count > 0)
        slot_count = game->player_info->slot_count;
    if (slot_count > game->primary_loadout->elements.size - 2)
        slot_count = game->primary_loadout->elements.size - 2;

    struct rr_ui_element *first_slot = game->primary_loadout->elements.start[1];
    struct rr_ui_element *last_slot = game->primary_loadout->elements.start[slot_count];

    if (first_slot && last_slot && first_slot->abs_x != 0 && last_slot->abs_x != 0)
    {
        float center_x = (first_slot->abs_x + last_slot->abs_x) * 0.5f;
        float scale = game->renderer ? game->renderer->scale : 1.0f;

        uint8_t active_pids[7];
        uint8_t active_count = 0;
        for (uint8_t p = 1; p < 7; ++p)
        {
            if (game->potion_buffs[p].active && game->potion_buffs[p].seconds_left > 0.0f)
            {
                active_pids[active_count++] = p;
            }
        }

        uint8_t sponge_active = rr_player_has_sponge(game);
        uint8_t drop_active = rr_player_has_drop_buff(game);
        uint8_t water_active = rr_player_is_in_water(game);
        uint8_t total_active = drop_active + (sponge_active ? 1 : 0) +
                               active_count + (water_active ? 1 : 0);
        if (total_active == 0) total_active = 1;

        // Dynamic Pushing: Calculate each active potion's unique position
        for (uint8_t i = 0; i < active_count; ++i)
        {
            uint8_t pid = active_pids[i];
            uint8_t rank = drop_active + (sponge_active ? 1 : 0) + i;
            float target_x = center_x + ((float)rank - (float)(total_active - 1) * 0.5f) * 52.0f * scale;

            if (s_potion_x[pid] == 0.0f)
                s_potion_x[pid] = center_x; // Cut into center and smoothly push outward!

            s_potion_x[pid] += (target_x - s_potion_x[pid]) * 0.18f;
        }

        // Set bounds of this container element to enclose the active area
        this->abs_x = center_x;
        this->abs_y = first_slot->abs_y - 54.0f * scale;
        this->abs_width = this->width = fmaxf(45.0f * scale, (float)total_active * 52.0f * scale);
        this->abs_height = this->height = 45.0f * scale;
    }
}

static void potion_buff_display_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *r = game->renderer;
    if (!r) return;
    float scale = r->scale;

    if (!game->primary_loadout || game->primary_loadout->elements.size < 7)
        return;

    uint32_t slot_count = 10;
    if (game->player_info && game->player_info->slot_count > 0)
        slot_count = game->player_info->slot_count;
    if (slot_count > game->primary_loadout->elements.size - 2)
        slot_count = game->primary_loadout->elements.size - 2;

    struct rr_ui_element *first_slot = game->primary_loadout->elements.start[1];
    if (!first_slot) return;
    float icon_y = first_slot->abs_y - 54.0f * scale;

    float mouse_x = game->input_data->mouse_x;
    float mouse_y = game->input_data->mouse_y;

    // Render every active potion at its independently pushed position
    for (uint8_t pid = 1; pid < 7; ++pid)
    {
        if (!game->potion_buffs[pid].active || game->potion_buffs[pid].seconds_left <= 0.0f)
            continue;

        float px = s_potion_x[pid];
        if (px == 0.0f) continue;

        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(r, &state);
        rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
        rr_renderer_translate(r, px, icon_y);
        rr_renderer_scale(r, scale);

        // 1. Background circle
        uint32_t bg_col = 0xff28153c;  // Dark mystic violet
        uint32_t border_col = 0xffffb74d; // Amber gold
        uint8_t rarity = game->potion_buffs[pid].rarity;
        if (rarity < rr_rarity_id_max)
            border_col = RR_RARITY_COLORS[rarity];

        rr_renderer_set_fill(r, bg_col);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 0, 0, 18.0f);
        rr_renderer_fill(r);

        // 2. Cooldown progress arc
        float total_dur = game->potion_buffs[pid].total_duration;
        if (total_dur > 0.0f)
        {
            float pct = game->potion_buffs[pid].seconds_left / total_dur;
            if (pct > 1.0f) pct = 1.0f;
            float end_angle = -1.5707963f + pct * 6.2831853f;
            rr_renderer_set_stroke(r, (border_col & 0x00ffffff) | 0x88000000);
            rr_renderer_set_line_width(r, 4.0f);
            rr_renderer_begin_path(r);
            rr_renderer_arc(r, 0, 0, 18.0f);
            rr_renderer_stroke(r);
        }

        // 3. Crisp outer border
        rr_renderer_set_stroke(r, border_col);
        rr_renderer_set_line_width(r, 2.6f);
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 0, 0, 18.0f);
        rr_renderer_stroke(r);

        // 4. Breathing glowing aura
        float pulse = 1.0f + sinf(game->daily_streak.local_timer * 4.5f + (float)pid) * 0.08f;
        rr_renderer_begin_path(r);
        rr_renderer_arc(r, 0, 0, 21.0f * pulse);
        rr_renderer_set_stroke(r, (border_col & 0x00ffffff) | 0x44000000);
        rr_renderer_set_line_width(r, 1.8f);
        rr_renderer_stroke(r);

        // 5. Render specific potion bottle
        {
            struct rr_renderer_context_state p_st;
            rr_renderer_context_state_init(r, &p_st);
            rr_renderer_translate(r, 0, 1.0f);
            render_potion_bottle(r, pid, rarity, 0.65f);
            rr_renderer_context_state_free(r, &p_st);
        }

        // 6. Countdown text above circle
        int total_sec = (int)game->potion_buffs[pid].seconds_left;
        int mins = total_sec / 60;
        int secs = total_sec % 60;
        char time_str[16];
        if (mins > 0)
            snprintf(time_str, sizeof(time_str), "%d:%02d", mins, secs);
        else
            snprintf(time_str, sizeof(time_str), "%ds", secs);

        rr_renderer_set_text_align(r, 1);    // Center
        rr_renderer_set_text_baseline(r, 1); // Middle
        rr_renderer_set_text_size(r, 13.5f);
        rr_renderer_set_line_width(r, 2.8f);
        rr_renderer_set_stroke(r, 0xff1a1a1a);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_stroke_text(r, time_str, 0, -22.0f);
        rr_renderer_fill_text(r, time_str, 0, -22.0f);

        rr_renderer_context_state_free(r, &state);

        // Hover check for this specific potion
        float dist = hypotf(mouse_x - px, mouse_y - icon_y);
        if (dist <= 24.0f * scale)
        {
            game->cursor = rr_game_cursor_pointer;

            // Render rich tooltip above this potion icon
            char title_str[64];
            snprintf(title_str, sizeof(title_str), "%s %s Potion",
                     (rarity < rr_rarity_id_max) ? RR_RARITY_NAMES[rarity] : "",
                     s_potion_names[pid]);

            char eff_str[64];
            get_potion_effect_display_str(pid, rarity, eff_str, sizeof(eff_str));

            char dur_str[64];
            snprintf(dur_str, sizeof(dur_str), "%s (%dm %02ds left)",
                     eff_str, mins, secs);

            float tt_w = 210.0f * scale;
            float tt_h = 56.0f * scale;
            float tt_x = px - tt_w * 0.5f;
            float tt_y = icon_y - 70.0f * scale;

            struct rr_renderer_context_state tt_st;
            rr_renderer_context_state_init(r, &tt_st);
            rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);

            rr_renderer_begin_path(r);
            rr_renderer_round_rect(r, tt_x, tt_y, tt_w, tt_h, 8.0f * scale);
            rr_renderer_set_fill(r, 0xf2180e26);
            rr_renderer_fill(r);
            rr_renderer_set_line_width(r, 2.0f * scale);
            rr_renderer_set_stroke(r, border_col);
            rr_renderer_stroke(r);

            rr_renderer_set_text_align(r, 1);
            rr_renderer_set_text_baseline(r, 1);
            rr_renderer_set_text_size(r, 13.0f * scale);
            rr_renderer_set_fill(r, border_col);
            rr_renderer_fill_text(r, title_str, px, tt_y + 18.0f * scale);

            rr_renderer_set_text_size(r, 11.0f * scale);
            rr_renderer_set_fill(r, 0xffffffff);
            rr_renderer_fill_text(r, dur_str, px, tt_y + 38.0f * scale);

            rr_renderer_context_state_free(r, &tt_st);
        }
    }
}

static void potion_buff_display_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    (void)game;
}

static void potion_buff_display_poll_events(struct rr_ui_element *this, struct rr_game *game)
{
    if (!potion_buff_display_should_show(this, game) || this->completely_hidden)
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }
    potion_buff_display_animate(this, game);
    rr_ui_element_check_if_focused(this, game);
}

struct rr_ui_element *rr_ui_potion_buff_display_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 45.0f;
    this->abs_height = this->height = 45.0f;
    this->no_reposition = 1;
    this->should_show = potion_buff_display_should_show;
    this->animate = potion_buff_display_animate;
    this->on_render = potion_buff_display_on_render;
    this->on_event = potion_buff_display_on_event;
    this->poll_events = potion_buff_display_poll_events;
    return this;
}

// =========================================================================
// Potion Drink Confirmation Modal
// =========================================================================

static uint8_t potion_confirm_modal_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (game->cache.hide_ui)
        return 0;
    return game->witch_drink_confirm_open;
}

static void potion_confirm_modal_animate(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    (void)game;
}

static void potion_confirm_modal_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    struct rr_renderer *r = game->renderer;
    if (!r) return;
    float scale = r->scale;
    float scr_w = (float)r->width / scale;

    float ui_scale = 1.0f;
    if (scr_w < 500.0f)
        ui_scale = fmaxf(0.80f, (scr_w - 20.0f) / 420.0f);

    float w = fminf(410.0f, scr_w - 24.0f);
    float h = 188.0f;
    float half_w = w * 0.5f;
    float half_h = h * 0.5f;

    // Fullscreen dim background
    struct rr_renderer_context_state bg_st;
    rr_renderer_context_state_init(r, &bg_st);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_set_fill(r, 0x880a0614);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, 0, 0, (float)r->width, (float)r->height);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &bg_st);

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(r, (float)r->width * 0.5f, (float)r->height * 0.5f);
    rr_renderer_scale(r, scale * ui_scale);

    float corner_radius = 14.0f;

    // Modal Background
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -half_w, -half_h, w, h, corner_radius);
    rr_renderer_set_fill(r, 0xf61c1130);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_set_stroke(r, 0xffffa726); // Amber Gold
    rr_renderer_stroke(r);

    // Top Header Accent bar
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -half_w + 3.0f, -half_h + 3.0f, w - 6.0f, 36.0f, 4.0f);
    rr_renderer_set_fill(r, 0xff281b3d);
    rr_renderer_fill(r);

    // Title
    rr_renderer_set_text_align(r, 1);
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_size(r, 16.5f);
    rr_renderer_set_fill(r, 0xffffe082);
    rr_renderer_fill_text(r, "Drink Potion?", 0, -half_h + 20.0f);

    // Close Button [X] at top-right
    float close_size = 24.0f;
    float close_x = half_w - close_size * 0.5f - 6.0f;
    float close_y = -half_h + close_size * 0.5f + 6.0f;

    float mouse_x = game->input_data->mouse_x;
    float mouse_y = game->input_data->mouse_y;
    float center_x = (float)r->width * 0.5f;
    float center_y = (float)r->height * 0.5f;
    float eff_scale = scale * ui_scale;
    float rel_x = (mouse_x - center_x) / eff_scale;
    float rel_y = (mouse_y - center_y) / eff_scale;
    uint8_t hover_close = (fabsf(rel_x - close_x) <= close_size * 0.5f &&
                           fabsf(rel_y - close_y) <= close_size * 0.5f);

    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(r, &cstate);
    rr_renderer_translate(r, close_x, close_y);
    if (hover_close)
        rr_renderer_add_color_filter(r, 0xff000000, 0.2f);
    rr_renderer_set_fill(r, 0x80fc3434);
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -close_size * 0.5f, -close_size * 0.5f,
                           close_size, close_size, 4.0f);
    rr_renderer_fill(r);

    rr_renderer_set_line_width(r, close_size / 6.0f);
    rr_renderer_set_line_cap(r, 1);
    rr_renderer_set_stroke(r, 0xcfffffff);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -close_size * 0.25f, -close_size * 0.25f);
    rr_renderer_line_to(r, close_size * 0.25f, close_size * 0.25f);
    rr_renderer_move_to(r, -close_size * 0.25f, close_size * 0.25f);
    rr_renderer_line_to(r, close_size * 0.25f, -close_size * 0.25f);
    rr_renderer_stroke(r);
    rr_renderer_context_state_free(r, &cstate);

    uint8_t potion_id = game->witch_drink_confirm_potion_id;
    uint8_t rarity = game->witch_drink_confirm_rarity;
    const char *rarity_name = (rarity < rr_rarity_id_max) ? RR_RARITY_NAMES[rarity] : "";
    const char *potion_name = (potion_id < 7) ? s_potion_names[potion_id] : "Mystic";
    char potion_eff[64];
    get_potion_effect_display_str(potion_id, rarity, potion_eff, sizeof(potion_eff));
    int dur_sec = 300 + 30 * (int)rarity;

    // Non-stacking rule check: Is THIS specific potion type already active?
    uint8_t already_active = (potion_id < 7 &&
                              game->potion_buffs[potion_id].active &&
                              game->potion_buffs[potion_id].seconds_left > 0.0f);

    if (already_active)
    {
        // Warning: Cannot drink same potion type again until expired!
        int rem_sec = (int)game->potion_buffs[potion_id].seconds_left;
        int r_mins = rem_sec / 60;
        int r_secs = rem_sec % 60;

        rr_renderer_set_text_size(r, 13.5f);
        rr_renderer_set_fill(r, 0xffffb74d);
        rr_renderer_fill_text(r, "This potion type is already active!", 0, -half_h + 58.0f);

        char rem_buf[64];
        snprintf(rem_buf, sizeof(rem_buf), "Time remaining: %d min %02d sec", r_mins, r_secs);
        rr_renderer_set_text_size(r, 12.0f);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_fill_text(r, rem_buf, 0, -half_h + 80.0f);

        rr_renderer_set_text_size(r, 11.5f);
        rr_renderer_set_fill(r, 0xffef9a9a);
        rr_renderer_fill_text(r, "You can drink DIFFERENT potions, but not the same one!", 0, -half_h + 102.0f);
    }
    else
    {
        // Allowed: New potion or different type
        rr_renderer_set_text_size(r, 13.0f);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_fill_text(r, "Do you want to use this potion?", 0, -half_h + 58.0f);

        char pdesc[128];
        if (dur_sec % 60 == 0)
            snprintf(pdesc, sizeof(pdesc), "%s %s Potion (%s for %dm)",
                     rarity_name, potion_name, potion_eff, dur_sec / 60);
        else
            snprintf(pdesc, sizeof(pdesc), "%s %s Potion (%s for %dm %02ds)",
                     rarity_name, potion_name, potion_eff, dur_sec / 60, dur_sec % 60);

        rr_renderer_set_text_size(r, 12.0f);
        rr_renderer_set_fill(r, (rarity < rr_rarity_id_max) ? RR_RARITY_COLORS[rarity] : 0xffffcc80);
        rr_renderer_fill_text(r, pdesc, 0, -half_h + 82.0f);

        rr_renderer_set_text_size(r, 11.5f);
        rr_renderer_set_fill(r, 0xff80cbc4);
        rr_renderer_fill_text(r, "Tip: You can drink multiple different potion buffs at once!", 0, -half_h + 104.0f);
    }

    // Buttons
    float btn_w = 120.0f;
    float btn_h = 36.0f;
    float btn_y = half_h - 44.0f;
    float btn_radius = 4.0f;

    // Button [Drink] / [Already Active]
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -btn_w - 12.0f, btn_y, btn_w, btn_h, btn_radius);
    rr_renderer_set_fill(r, already_active ? 0xff423b4d : 0xff43a047);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_set_stroke(r, already_active ? 0xff665a75 : 0xffffffff);
    rr_renderer_stroke(r);

    rr_renderer_set_text_size(r, already_active ? 11.5f : 14.0f);
    rr_renderer_set_fill(r, already_active ? 0xffaaaaaa : 0xffffffff);
    rr_renderer_fill_text(r, already_active ? "Already Active" : "Drink", -btn_w * 0.5f - 12.0f, btn_y + btn_h * 0.5f);

    // Button [Cancel] / [Close]
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, 12.0f, btn_y, btn_w, btn_h, btn_radius);
    rr_renderer_set_fill(r, 0xff5c6bc0);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.8f);
    rr_renderer_set_stroke(r, 0xffffffff);
    rr_renderer_stroke(r);

    rr_renderer_set_text_size(r, 14.0f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill_text(r, "Close", 12.0f + btn_w * 0.5f, btn_y + btn_h * 0.5f);

    rr_renderer_context_state_free(r, &state);
}

static void potion_confirm_modal_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (!(game->input_data->mouse_buttons_up_this_tick & 1))
        return;

    struct rr_renderer *r = game->renderer;
    if (!r) return;
    float scale = r->scale;
    float scr_w = (float)r->width / scale;

    float ui_scale = 1.0f;
    if (scr_w < 500.0f)
        ui_scale = fmaxf(0.80f, (scr_w - 20.0f) / 420.0f);

    float w = fminf(410.0f, scr_w - 24.0f);
    float h = 188.0f;
    float half_w = w * 0.5f;
    float half_h = h * 0.5f;

    float mouse_x = game->input_data->mouse_x;
    float mouse_y = game->input_data->mouse_y;
    float center_x = (float)r->width * 0.5f;
    float center_y = (float)r->height * 0.5f;
    float eff_scale = scale * ui_scale;
    float rel_x = (mouse_x - center_x) / eff_scale;
    float rel_y = (mouse_y - center_y) / eff_scale;

    // Check [X] close button
    float close_size = 24.0f;
    float close_x = half_w - close_size * 0.5f - 6.0f;
    float close_y = -half_h + close_size * 0.5f + 6.0f;
    if (fabsf(rel_x - close_x) <= close_size * 0.75f &&
        fabsf(rel_y - close_y) <= close_size * 0.75f)
    {
        game->witch_drink_confirm_open = 0;
        return;
    }

    // Check Outside click to dismiss
    if (fabsf(rel_x) > half_w || fabsf(rel_y) > half_h)
    {
        game->witch_drink_confirm_open = 0;
        return;
    }

    float btn_w = 120.0f;
    float btn_h = 36.0f;
    float btn_y = half_h - 44.0f;

    uint8_t potion_id = game->witch_drink_confirm_potion_id;
    uint8_t rarity = game->witch_drink_confirm_rarity;

    // Check [Close] / [Cancel] Click
    if (rel_x >= 12.0f && rel_x <= 12.0f + btn_w &&
        rel_y >= btn_y && rel_y <= btn_y + btn_h)
    {
        game->witch_drink_confirm_open = 0;
        return;
    }

    // Check [Drink] Click
    if (rel_x >= -btn_w - 12.0f && rel_x <= -12.0f &&
        rel_y >= btn_y && rel_y <= btn_y + btn_h)
    {
        // Non-stacking rule: Cannot drink if same potion type is already active!
        if (potion_id >= 1 && potion_id < 7 &&
            game->potion_buffs[potion_id].active &&
            game->potion_buffs[potion_id].seconds_left > 0.0f)
        {
            // Do NOT drink, keep potion safe in bag!
            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "%s Potion is already active! Wait for it to expire before drinking another.",
                     s_potion_names[potion_id]);
            game->witch_drink_confirm_open = 0;
            return;
        }

        // Check inventory
        if (potion_id >= 1 && potion_id < 7 && game->potion_inventory[potion_id][rarity] > 0)
        {
            if (!game->is_dev)
                game->potion_inventory[potion_id][rarity]--;
            else
                game->potion_inventory[potion_id][rarity] = 1000;

            float duration = 300.0f + 30.0f * (float)rarity; // Base 5m (300s), +10% (30s) per rarity tier
            double now = RR_GET_NOW_SEC();

            // Activate buff for THIS specific potion type!
            game->potion_buffs[potion_id].active = 1;
            game->potion_buffs[potion_id].potion_id = potion_id;
            game->potion_buffs[potion_id].rarity = rarity;
            game->potion_buffs[potion_id].seconds_left = duration;
            game->potion_buffs[potion_id].total_duration = duration;
            game->potion_buffs[potion_id].expire_time = now + (double)duration;

            float buff_mult = 1.0f + (2.0f + 2.0f * (float)rarity) / 100.0f; // Base +2%, +2% per tier
            if (potion_id == 1) // Swiftness
            {
                game->potion_buffs[potion_id].speed_multiplier = buff_mult;
                game->potion_buff = game->potion_buffs[1];
            }
            else if (potion_id == 2) // Strength
            {
                game->potion_buffs[potion_id].damage_multiplier = buff_mult;
            }

            rr_storage_save_potions(game);
            rr_game_send_potion_drink(game, potion_id, rarity);

            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "Drank %s Potion! Buff active for %.1f minutes!", s_potion_names[potion_id], duration / 60.0f);
        }

        game->witch_drink_confirm_open = 0;
    }
}

static void potion_confirm_modal_poll_events(struct rr_ui_element *this, struct rr_game *game)
{
    if (!potion_confirm_modal_should_show(this, game))
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }
    potion_confirm_modal_animate(this, game);
    game->focused = this;
    if (game->input_data->mouse_buttons_down_this_tick & 1)
        game->pressed = this;
}

struct rr_ui_element *rr_ui_potion_confirm_modal_init(struct rr_game *game)
{
    (void)game;
    struct rr_ui_element *this = rr_ui_element_init();
    this->width = 410.0f;
    this->height = 188.0f;
    this->should_show = potion_confirm_modal_should_show;
    this->animate = potion_confirm_modal_animate;
    this->on_render = potion_confirm_modal_on_render;
    this->on_event = potion_confirm_modal_on_event;
    this->poll_events = potion_confirm_modal_poll_events;
    return this;
}
