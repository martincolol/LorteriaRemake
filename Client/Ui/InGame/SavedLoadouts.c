#include "SavedLoadouts.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Storage.h>
#include <Client/Ui/Engine.h>
#include <Shared/Utilities.h>

#include "LoadoutDrag.h"
#include "PetalFlyAnim.h"

static struct rr_saved_loadout_data g_saved_loadouts = {0};

static const char *g_hotkey_labels[12] = {
    "[L+1]", "[L+2]", "[L+3]", "[L+4]", "[L+5]", "[L+6]",
    "[L+7]", "[L+8]", "[L+9]", "[L+0]", "[L+-]", "[L+=]"
};

void rr_saved_loadouts_load_storage(void)
{
    uint32_t len = rr_local_storage_get_bytes("rrolf_saved_loadouts_v1", g_saved_loadouts.entries);
    if (len > 0)
    {
        for (int i = 0; i < RR_MAX_SAVED_LOADOUTS; ++i)
        {
            if (g_saved_loadouts.entries[i].is_saved > 1)
                g_saved_loadouts.entries[i].is_saved = 0;
            for (int s = 0; s < RR_MAX_SLOT_COUNT * 2; ++s)
            {
                if (g_saved_loadouts.entries[i].slots[s].id >= rr_petal_id_max ||
                    g_saved_loadouts.entries[i].slots[s].rarity >= rr_rarity_id_max)
                {
                    g_saved_loadouts.entries[i].slots[s].id = 0;
                    g_saved_loadouts.entries[i].slots[s].rarity = 0;
                }
            }
        }
        g_saved_loadouts.loaded = 1;
    }
}

void rr_saved_loadouts_save_storage(void)
{
    rr_local_storage_store_bytes("rrolf_saved_loadouts_v1",
                                 g_saved_loadouts.entries,
                                 sizeof(g_saved_loadouts.entries));
}

void rr_saved_loadouts_init(struct rr_game *game)
{
    (void)game;
    if (!g_saved_loadouts.loaded)
    {
        memset(&g_saved_loadouts, 0, sizeof g_saved_loadouts);
        rr_saved_loadouts_load_storage();
    }
}

void rr_saved_loadouts_save(struct rr_game *game, uint8_t preset_index)
{
    if (preset_index >= RR_MAX_SAVED_LOADOUTS)
        return;

    struct rr_saved_loadout_entry *entry = &g_saved_loadouts.entries[preset_index];
    memset(entry->slots, 0, sizeof entry->slots);

    if (game->simulation_ready && game->player_info != NULL)
    {
        uint8_t count = game->player_info->slot_count;
        if (count > RR_MAX_SLOT_COUNT)
            count = RR_MAX_SLOT_COUNT;

        for (uint8_t i = 0; i < count; ++i)
        {
            entry->slots[i].id = game->player_info->slots[i].id;
            entry->slots[i].rarity = game->player_info->slots[i].rarity;
            entry->slots[i + RR_MAX_SLOT_COUNT].id = game->player_info->secondary_slots[i].id;
            entry->slots[i + RR_MAX_SLOT_COUNT].rarity = game->player_info->secondary_slots[i].rarity;
        }
    }
    else
    {
        for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT * 2; ++i)
        {
            entry->slots[i].id = game->cache.loadout[i].id;
            entry->slots[i].rarity = game->cache.loadout[i].rarity;
        }
    }

    entry->is_saved = 1;
    rr_saved_loadouts_save_storage();
}

void rr_saved_loadouts_clear(struct rr_game *game, uint8_t preset_index)
{
    (void)game;
    if (preset_index >= RR_MAX_SAVED_LOADOUTS)
        return;

    struct rr_saved_loadout_entry *entry = &g_saved_loadouts.entries[preset_index];
    entry->is_saved = 0;
    memset(entry->slots, 0, sizeof entry->slots);
    rr_saved_loadouts_save_storage();
}

void rr_saved_loadouts_apply(struct rr_game *game, uint8_t preset_index)
{
    if (preset_index >= RR_MAX_SAVED_LOADOUTS)
        return;

    struct rr_saved_loadout_entry *entry = &g_saved_loadouts.entries[preset_index];
    if (!entry->is_saved)
        return;

    if (game->simulation_ready && game->player_info != NULL)
    {
        if (game->flower_dead)
            return;

        uint8_t slot_count = game->player_info->slot_count;
        if (slot_count > RR_MAX_SLOT_COUNT)
            slot_count = RR_MAX_SLOT_COUNT;

        // Phase 1: Unequip slots that do not match the target preset
        for (uint8_t i = 0; i < slot_count; ++i)
        {
            // Primary slot
            uint8_t cur_id = game->player_info->slots[i].id;
            uint8_t cur_rarity = game->player_info->slots[i].rarity;
            uint8_t tgt_id = entry->slots[i].id;
            uint8_t tgt_rarity = entry->slots[i].rarity;

            if (cur_id != 0 && (cur_id != tgt_id || cur_rarity != tgt_rarity))
            {
                float sx = 0, sy = 0;
                rr_ui_get_slot_screen_pos(i, &sx, &sy);
                rr_petal_fly_anim_start_unequip(game, cur_id, cur_rarity, sx, sy);
                rr_game_send_unequip_petal(game, i);
                game->player_info->slots[i].id = 0;
                game->player_info->slots[i].rarity = 0;
                game->cache.loadout[i].id = 0;
                game->cache.loadout[i].rarity = 0;
            }

            // Secondary slot
            cur_id = game->player_info->secondary_slots[i].id;
            cur_rarity = game->player_info->secondary_slots[i].rarity;
            tgt_id = entry->slots[i + RR_MAX_SLOT_COUNT].id;
            tgt_rarity = entry->slots[i + RR_MAX_SLOT_COUNT].rarity;

            if (cur_id != 0 && (cur_id != tgt_id || cur_rarity != tgt_rarity))
            {
                float sx = 0, sy = 0;
                rr_ui_get_slot_screen_pos(i + RR_MAX_SLOT_COUNT, &sx, &sy);
                rr_petal_fly_anim_start_unequip(game, cur_id, cur_rarity, sx, sy);
                rr_game_send_unequip_petal(game, i + RR_MAX_SLOT_COUNT);
                game->player_info->secondary_slots[i].id = 0;
                game->player_info->secondary_slots[i].rarity = 0;
                game->cache.loadout[i + RR_MAX_SLOT_COUNT].id = 0;
                game->cache.loadout[i + RR_MAX_SLOT_COUNT].rarity = 0;
            }
        }

        rr_game_validate_loadout(game);

        // Phase 2: Equip target petals into currently empty slots from available inventory
        for (uint8_t i = 0; i < slot_count; ++i)
        {
            // Primary slot
            uint8_t tgt_id = entry->slots[i].id;
            uint8_t tgt_rarity = entry->slots[i].rarity;
            if (game->player_info->slots[i].id == 0 && tgt_id != 0 &&
                tgt_id < rr_petal_id_max && tgt_rarity < rr_rarity_id_max)
            {
                if (game->loadout_counts[tgt_id][tgt_rarity] < game->inventory[tgt_id][tgt_rarity])
                {
                    game->player_info->slots[i].id = tgt_id;
                    game->player_info->slots[i].rarity = tgt_rarity;
                    game->cache.loadout[i].id = tgt_id;
                    game->cache.loadout[i].rarity = tgt_rarity;
                    game->loadout_counts[tgt_id][tgt_rarity]++;

                    rr_game_send_equip_petal(game, i, tgt_id, tgt_rarity);
                    float sx = 0, sy = 0;
                    rr_ui_get_slot_screen_pos(i, &sx, &sy);
                    rr_petal_fly_anim_start_equip(game, tgt_id, tgt_rarity, i, sx, sy);
                }
            }

            // Secondary slot
            tgt_id = entry->slots[i + RR_MAX_SLOT_COUNT].id;
            tgt_rarity = entry->slots[i + RR_MAX_SLOT_COUNT].rarity;
            if (game->player_info->secondary_slots[i].id == 0 && tgt_id != 0 &&
                tgt_id < rr_petal_id_max && tgt_rarity < rr_rarity_id_max)
            {
                if (game->loadout_counts[tgt_id][tgt_rarity] < game->inventory[tgt_id][tgt_rarity])
                {
                    game->player_info->secondary_slots[i].id = tgt_id;
                    game->player_info->secondary_slots[i].rarity = tgt_rarity;
                    game->cache.loadout[i + RR_MAX_SLOT_COUNT].id = tgt_id;
                    game->cache.loadout[i + RR_MAX_SLOT_COUNT].rarity = tgt_rarity;
                    game->loadout_counts[tgt_id][tgt_rarity]++;

                    rr_game_send_equip_petal(game, i + RR_MAX_SLOT_COUNT, tgt_id, tgt_rarity);
                    float sx = 0, sy = 0;
                    rr_ui_get_slot_screen_pos(i + RR_MAX_SLOT_COUNT, &sx, &sy);
                    rr_petal_fly_anim_start_equip(game, tgt_id, tgt_rarity, i + RR_MAX_SLOT_COUNT, sx, sy);
                }
            }
        }

        rr_game_validate_loadout(game);
    }
    else
    {
        // Lobby mode
        for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT * 2; ++i)
        {
            game->cache.loadout[i].id = entry->slots[i].id;
            game->cache.loadout[i].rarity = entry->slots[i].rarity;
        }
        rr_game_validate_loadout(game);
    }
}

// =========================================================================
// Loadout Toggle Button (on loadout bar)
// =========================================================================

static void toggle_button_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    float btn_w = 26.0f;
    float btn_h = 60.0f;
    float btn_cx = 0.0f; // Can giua khong de lech de gan sat o loadout
    float mx = (game->input_data->mouse_x - this->abs_x) / renderer->scale;
    float my = (game->input_data->mouse_y - this->abs_y) / renderer->scale;
    // Ve theo don vi UI de khop hitbox
    rr_renderer_scale(renderer, renderer->scale);
    uint8_t is_hover = fabsf(mx - btn_cx) <= btn_w * 0.5f && fabsf(my) <= btn_h * 0.5f;
    uint8_t is_open = (game->menu_open == rr_game_menu_saved_loadouts);

    uint32_t fill_color = is_open ? 0xff626261 : (is_hover ? 0xff9c9895 : 0xff8b8784);
    uint32_t stroke_color = is_open ? 0xffffffff : (is_hover ? 0xffffffff : 0xff626261);

    rr_renderer_set_fill(renderer, fill_color);
    rr_renderer_set_stroke(renderer, stroke_color);
    rr_renderer_set_line_width(renderer, 2.0f);

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, btn_cx - btn_w * 0.5f, -btn_h * 0.5f,
                           btn_w, btn_h, 4.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Rotate text "Loadout" 90 degrees clockwise (L at top, t at bottom)
    rr_renderer_translate(renderer, btn_cx, 0.0f);
    rr_renderer_rotate(renderer, (float)M_PI * 0.5f);
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 10.5f);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_set_stroke(renderer, 0xff25201a);
    rr_renderer_set_fill(renderer, is_open ? 0xffffffff : (is_hover ? 0xffffffff : 0xffece8e3));

    rr_renderer_stroke_text(renderer, "Loadout", 0.0f, 0.0f);
    rr_renderer_fill_text(renderer, "Loadout", 0.0f, 0.0f);

    rr_renderer_context_state_free(renderer, &state);
}

static void toggle_button_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    float mx = (game->input_data->mouse_x - this->abs_x) / game->renderer->scale;
    float my = (game->input_data->mouse_y - this->abs_y) / game->renderer->scale;
    float btn_cx = 0.0f;
    float btn_w = 26.0f;
    float btn_h = 60.0f;

    if (fabsf(mx - btn_cx) <= btn_w * 0.5f && fabsf(my) <= btn_h * 0.5f)
    {
        game->cursor = rr_game_cursor_pointer;
        if ((game->input_data->mouse_buttons_up_this_tick & 1) && game->pressed == this)
        {
            if (game->menu_open == rr_game_menu_saved_loadouts)
                game->menu_open = rr_game_menu_none;
            else
                game->menu_open = rr_game_menu_saved_loadouts;
        }
    }
}

static uint8_t toggle_button_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    return game->simulation_ready && !game->cache.hide_ui;
}

struct rr_ui_element *rr_ui_saved_loadouts_toggle_button_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    // Kich thuoc 26px vua khop voi nut, khong bi du thua khoang trong voi o loadout
    this->abs_width = this->width = 26.0f;
    this->abs_height = this->height = 60.0f;
    this->on_render = toggle_button_on_render;
    this->on_event = toggle_button_on_event;
    this->should_show = toggle_button_should_show;
    return this;
}

// =========================================================================
// Saved Loadouts Panel Modal
// =========================================================================

#define PANEL_WIDTH 650.0f
#define PANEL_HEIGHT 460.0f
#define VIEWPORT_TOP -160.0f
#define VIEWPORT_HEIGHT 365.0f
#define ROW_HEIGHT 54.0f
#define ROW_GAP 6.0f
#define ROW_STEP (ROW_HEIGHT + ROW_GAP)
#define TOTAL_ROWS RR_MAX_SAVED_LOADOUTS
#define TOTAL_CONTENT_H (TOTAL_ROWS * ROW_STEP)
#define MAX_SCROLL (TOTAL_CONTENT_H - VIEWPORT_HEIGHT)

static void draw_mini_slot(struct rr_renderer *renderer, float cx, float cy,
                           uint8_t id, uint8_t rarity, uint8_t is_saved)
{
    float sz = 20.0f;
    if (is_saved && id != 0)
    {
        struct rr_renderer_context_state s;
        rr_renderer_context_state_init(renderer, &s);
        rr_renderer_translate(renderer, cx, cy);
        float scale = sz / 56.0f;
        rr_renderer_scale(renderer, scale);
        rr_renderer_draw_background(renderer, rarity, 1);
        rr_renderer_draw_static_petal(renderer, id, rarity, 1);
        rr_renderer_context_state_free(renderer, &s);
    }
    else
    {
        rr_renderer_set_fill(renderer, is_saved ? 0x803e3c3a : 0x403e3c3a);
        rr_renderer_set_stroke(renderer, is_saved ? 0xff626261 : 0x80626261);
        rr_renderer_set_line_width(renderer, 1.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, cx - sz * 0.5f, cy - sz * 0.5f, sz, sz, 2.0f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);
    }
}

static void panel_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    if (game->menu_open != rr_game_menu_saved_loadouts)
        return;

    struct rr_renderer *renderer = game->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    // Ve theo don vi UI (nhan scale) de khop voi hitbox (chuot chia scale)
    rr_renderer_scale(renderer, renderer->scale);

    float pw = this->width;
    float ph = this->height;
    float mx = (game->input_data->mouse_x - this->abs_x) / renderer->scale;
    float my = (game->input_data->mouse_y - this->abs_y) / renderer->scale;

    // 1. Panel Background: Border #626261, Background #8B8784
    rr_renderer_set_fill(renderer, 0xff8b8784);
    rr_renderer_set_stroke(renderer, 0xff626261);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -pw * 0.5f, -ph * 0.5f, pw, ph, 8.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Header Area
    rr_renderer_set_text_align(renderer, 0); // left
    rr_renderer_set_text_baseline(renderer, 1); // middle

    // Title
    rr_renderer_set_text_size(renderer, 18.0f);
    rr_renderer_set_line_width(renderer, 2.5f);
    rr_renderer_set_stroke(renderer, 0xff252525);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_stroke_text(renderer, "Saved Loadouts", -pw * 0.5f + 25.0f, -ph * 0.5f + 28.0f);
    rr_renderer_fill_text(renderer, "Saved Loadouts", -pw * 0.5f + 25.0f, -ph * 0.5f + 28.0f);

    // Subtitle / Hotkey instructions
    rr_renderer_set_text_size(renderer, 11.5f);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_set_stroke(renderer, 0xff252525);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_stroke_text(renderer, "Quick Load: Hold L + [1 - 0, -, =] (Presets 1 - 12)",
                            -pw * 0.5f + 200.0f, -ph * 0.5f + 29.0f);
    rr_renderer_fill_text(renderer, "Quick Load: Hold L + [1 - 0, -, =] (Presets 1 - 12)",
                          -pw * 0.5f + 200.0f, -ph * 0.5f + 29.0f);

    // Close button [X] at top-right
    float close_x = pw * 0.5f - 26.0f;
    float close_y = -ph * 0.5f + 26.0f;
    uint8_t close_hover = (fabsf(mx - close_x) <= 13.0f && fabsf(my - close_y) <= 13.0f);

    rr_renderer_set_fill(renderer, close_hover ? 0xff993333 : 0xff4d2626);
    rr_renderer_set_stroke(renderer, close_hover ? 0xffcc4444 : 0xff663333);
    rr_renderer_set_line_width(renderer, 1.5f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, close_x - 12.0f, close_y - 12.0f, 24.0f, 24.0f, 4.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_align(renderer, 1); // center
    rr_renderer_set_text_size(renderer, 13.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_stroke_text(renderer, "X", close_x, close_y);
    rr_renderer_fill_text(renderer, "X", close_x, close_y);

    // Header divider line
    rr_renderer_set_stroke(renderer, 0xff626261);
    rr_renderer_set_line_width(renderer, 2.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -pw * 0.5f + 15.0f, VIEWPORT_TOP - 8.0f);
    rr_renderer_line_to(renderer, pw * 0.5f - 15.0f, VIEWPORT_TOP - 8.0f);
    rr_renderer_stroke(renderer);

    // 3. Scrolled Rows Area (Clipped)
    struct rr_renderer_context_state clip_state;
    rr_renderer_context_state_init(renderer, &clip_state);

    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, -pw * 0.5f + 10.0f, VIEWPORT_TOP,
                     pw - 20.0f, VIEWPORT_HEIGHT);
    rr_renderer_clip(renderer);

    float scroll_y = g_saved_loadouts.scroll_y;
    int hovered_petal_id = 0;
    int hovered_petal_rarity = 0;

    for (int i = 0; i < RR_MAX_SAVED_LOADOUTS; ++i)
    {
        float row_y = VIEWPORT_TOP + 31.0f + i * ROW_STEP - scroll_y;

        // Skip rendering if row is completely outside visible viewport
        if (row_y + ROW_HEIGHT * 0.5f < VIEWPORT_TOP ||
            row_y - ROW_HEIGHT * 0.5f > VIEWPORT_TOP + VIEWPORT_HEIGHT)
            continue;

        struct rr_saved_loadout_entry *entry = &g_saved_loadouts.entries[i];
        uint8_t row_hover = (fabsf(mx) <= 295.0f && fabsf(my - row_y) <= ROW_HEIGHT * 0.5f &&
                             my >= VIEWPORT_TOP && my <= VIEWPORT_TOP + VIEWPORT_HEIGHT);

        // Row background
        rr_renderer_set_fill(renderer, (i % 2 == 0) ? 0xd0615e5b : 0xd06c6865);
        rr_renderer_set_stroke(renderer, row_hover ? 0xffffffff : 0xff626261);
        rr_renderer_set_line_width(renderer, 1.5f);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, -295.0f, row_y - ROW_HEIGHT * 0.5f,
                               590.0f, ROW_HEIGHT, 5.0f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        // Preset number: #1 .. #20
        char num_str[16];
        snprintf(num_str, sizeof num_str, "#%d", i + 1);
        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_set_text_size(renderer, 13.5f);
        rr_renderer_set_line_width(renderer, 2.0f);
        rr_renderer_set_stroke(renderer, 0xff252525);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_stroke_text(renderer, num_str, -265.0f, (i < 12) ? (row_y - 8.0f) : row_y);
        rr_renderer_fill_text(renderer, num_str, -265.0f, (i < 12) ? (row_y - 8.0f) : row_y);

        // Hotkey badge for presets 0..11
        if (i < 12)
        {
            float badge_w = 34.0f, badge_h = 15.0f;
            float badge_y = row_y + 11.0f;
            rr_renderer_set_fill(renderer, 0xff484644);
            rr_renderer_set_stroke(renderer, 0xff626261);
            rr_renderer_set_line_width(renderer, 1.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_round_rect(renderer, -265.0f - badge_w * 0.5f,
                                   badge_y - badge_h * 0.5f, badge_w, badge_h, 3.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            rr_renderer_set_text_size(renderer, 9.5f);
            rr_renderer_set_line_width(renderer, 1.5f);
            rr_renderer_set_stroke(renderer, 0xff252525);
            rr_renderer_set_fill(renderer, 0xffffe89e);
            rr_renderer_stroke_text(renderer, g_hotkey_labels[i], -265.0f, badge_y);
            rr_renderer_fill_text(renderer, g_hotkey_labels[i], -265.0f, badge_y);
        }

        // Mini Loadout Bar (Primary row on top, Secondary row on bottom)
        float slot_start_x = -228.0f;
        float slot_step = 22.0f;

        for (int s = 0; s < RR_MAX_SLOT_COUNT; ++s)
        {
            float cx = slot_start_x + s * slot_step;
            float cy_pri = row_y - 12.0f;
            float cy_sec = row_y + 12.0f;

            // Primary slot s
            uint8_t p_id = entry->slots[s].id;
            uint8_t p_rar = entry->slots[s].rarity;
            draw_mini_slot(renderer, cx, cy_pri, p_id, p_rar, entry->is_saved);

            if (entry->is_saved && p_id != 0 &&
                fabsf(mx - cx) <= 10.0f && fabsf(my - cy_pri) <= 10.0f)
            {
                hovered_petal_id = p_id;
                hovered_petal_rarity = p_rar;
            }

            // Secondary slot s
            uint8_t s_id = entry->slots[s + RR_MAX_SLOT_COUNT].id;
            uint8_t s_rar = entry->slots[s + RR_MAX_SLOT_COUNT].rarity;
            draw_mini_slot(renderer, cx, cy_sec, s_id, s_rar, entry->is_saved);

            if (entry->is_saved && s_id != 0 &&
                fabsf(mx - cx) <= 10.0f && fabsf(my - cy_sec) <= 10.0f)
            {
                hovered_petal_id = s_id;
                hovered_petal_rarity = s_rar;
            }
        }

        // Action Buttons: [Save], [Load], [Clear]
        // Save button
        float save_bx = 95.0f;
        float btn_w = 48.0f, btn_h = 28.0f;
        uint8_t save_hover = (fabsf(mx - save_bx) <= btn_w * 0.5f && fabsf(my - row_y) <= btn_h * 0.5f &&
                              my >= VIEWPORT_TOP && my <= VIEWPORT_TOP + VIEWPORT_HEIGHT);

        rr_renderer_set_fill(renderer, save_hover ? 0xff388f4b : 0xff2d753d);
        rr_renderer_set_stroke(renderer, save_hover ? 0xff4ab562 : 0xff21562d);
        rr_renderer_set_line_width(renderer, 1.5f);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, save_bx - btn_w * 0.5f, row_y - btn_h * 0.5f,
                               btn_w, btn_h, 4.0f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        rr_renderer_set_text_size(renderer, 11.5f);
        rr_renderer_set_line_width(renderer, 1.8f);
        rr_renderer_set_stroke(renderer, 0xff14100c);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_stroke_text(renderer, "Save", save_bx, row_y);
        rr_renderer_fill_text(renderer, "Save", save_bx, row_y);

        // Load button
        float load_bx = 155.0f;
        uint8_t load_hover = (fabsf(mx - load_bx) <= btn_w * 0.5f && fabsf(my - row_y) <= btn_h * 0.5f &&
                              my >= VIEWPORT_TOP && my <= VIEWPORT_TOP + VIEWPORT_HEIGHT);

        if (entry->is_saved)
        {
            rr_renderer_set_fill(renderer, load_hover ? 0xff2d80bc : 0xff236594);
            rr_renderer_set_stroke(renderer, load_hover ? 0xff3ba4f0 : 0xff194360);
        }
        else
        {
            rr_renderer_set_fill(renderer, 0xff2a2520);
            rr_renderer_set_stroke(renderer, 0xff3b332b);
        }
        rr_renderer_set_line_width(renderer, 1.5f);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, load_bx - btn_w * 0.5f, row_y - btn_h * 0.5f,
                               btn_w, btn_h, 4.0f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        rr_renderer_set_fill(renderer, entry->is_saved ? 0xffffffff : 0xff665d53);
        rr_renderer_stroke_text(renderer, "Load", load_bx, row_y);
        rr_renderer_fill_text(renderer, "Load", load_bx, row_y);

        // Clear button (only visible if preset is saved)
        if (entry->is_saved)
        {
            float clr_bx = 215.0f;
            float clr_w = 44.0f;
            uint8_t clr_hover = (fabsf(mx - clr_bx) <= clr_w * 0.5f && fabsf(my - row_y) <= btn_h * 0.5f &&
                                 my >= VIEWPORT_TOP && my <= VIEWPORT_TOP + VIEWPORT_HEIGHT);

            rr_renderer_set_fill(renderer, clr_hover ? 0xffa33939 : 0xff822d2d);
            rr_renderer_set_stroke(renderer, clr_hover ? 0xffcc4747 : 0xff541d1d);
            rr_renderer_set_line_width(renderer, 1.5f);
            rr_renderer_begin_path(renderer);
            rr_renderer_round_rect(renderer, clr_bx - clr_w * 0.5f, row_y - btn_h * 0.5f,
                                   clr_w, btn_h, 4.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_stroke_text(renderer, "Clear", clr_bx, row_y);
            rr_renderer_fill_text(renderer, "Clear", clr_bx, row_y);
        }
    }

    rr_renderer_context_state_free(renderer, &clip_state);

    // 4. Scrollbar Track & Thumb
    float sb_x = pw * 0.5f - 14.0f;
    float sb_track_y = VIEWPORT_TOP;
    float sb_track_h = VIEWPORT_HEIGHT;
    float sb_w = 6.0f;

    rr_renderer_set_fill(renderer, 0x40000000);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, sb_x - sb_w * 0.5f, sb_track_y, sb_w, sb_track_h, 3.0f);
    rr_renderer_fill(renderer);

    float thumb_h = sb_track_h * (VIEWPORT_HEIGHT / TOTAL_CONTENT_H);
    if (thumb_h < 30.0f) thumb_h = 30.0f;
    float thumb_y = sb_track_y + (scroll_y / (MAX_SCROLL > 0 ? MAX_SCROLL : 1.0f)) * (sb_track_h - thumb_h);

    uint8_t sb_hover = (fabsf(mx - sb_x) <= 8.0f && my >= sb_track_y && my <= sb_track_y + sb_track_h);
    rr_renderer_set_fill(renderer, (g_saved_loadouts.is_dragging_scrollbar || sb_hover) ? 0xb0ffffff : 0x70ffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, sb_x - sb_w * 0.5f, thumb_y, sb_w, thumb_h, 3.0f);
    rr_renderer_fill(renderer);

    // 5. Tooltip if hovering over a mini petal
    if (hovered_petal_id > 0 && hovered_petal_id < rr_petal_id_max &&
        hovered_petal_rarity < rr_rarity_id_max)
    {
        rr_ui_set_tooltip_metadata(game->petal_tooltips[hovered_petal_id][hovered_petal_rarity], 1, 255);
        rr_ui_render_tooltip_above(this, game->petal_tooltips[hovered_petal_id][hovered_petal_rarity], game);
    }

    rr_renderer_context_state_free(renderer, &state);
}

static void panel_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    if (game->menu_open != rr_game_menu_saved_loadouts)
        return;

    float pw = this->width;
    float ph = this->height;
    float mx = (game->input_data->mouse_x - this->abs_x) / game->renderer->scale;
    float my = (game->input_data->mouse_y - this->abs_y) / game->renderer->scale;

    // Mouse wheel scrolling
    if (fabsf(game->input_data->scroll_delta) > 0.001f && rr_ui_mouse_over(this, game))
    {
        game->block_fov_adjustment = 1;
        g_saved_loadouts.scroll_target += game->input_data->scroll_delta * 1.5f;
        if (g_saved_loadouts.scroll_target < 0.0f)
            g_saved_loadouts.scroll_target = 0.0f;
        if (g_saved_loadouts.scroll_target > MAX_SCROLL)
            g_saved_loadouts.scroll_target = MAX_SCROLL;
    }

    // Scrollbar Dragging
    float sb_x = pw * 0.5f - 14.0f;
    float sb_track_y = VIEWPORT_TOP;
    float sb_track_h = VIEWPORT_HEIGHT;
    float thumb_h = sb_track_h * (VIEWPORT_HEIGHT / TOTAL_CONTENT_H);
    if (thumb_h < 30.0f) thumb_h = 30.0f;
    float track_avail = sb_track_h - thumb_h;

    if ((game->input_data->mouse_buttons_down_this_tick & 1) &&
        fabsf(mx - sb_x) <= 12.0f && my >= sb_track_y && my <= sb_track_y + sb_track_h)
    {
        g_saved_loadouts.is_dragging_scrollbar = 1;
        g_saved_loadouts.drag_start_mouse_y = my;
        g_saved_loadouts.drag_start_scroll_y = g_saved_loadouts.scroll_y;
    }

    if (g_saved_loadouts.is_dragging_scrollbar)
    {
        if (game->input_data->mouse_buttons & 1)
        {
            float dy = my - g_saved_loadouts.drag_start_mouse_y;
            if (track_avail > 0.0f)
            {
                g_saved_loadouts.scroll_target = g_saved_loadouts.drag_start_scroll_y + (dy / track_avail) * MAX_SCROLL;
                if (g_saved_loadouts.scroll_target < 0.0f)
                    g_saved_loadouts.scroll_target = 0.0f;
                if (g_saved_loadouts.scroll_target > MAX_SCROLL)
                    g_saved_loadouts.scroll_target = MAX_SCROLL;
            }
        }
        else
        {
            g_saved_loadouts.is_dragging_scrollbar = 0;
        }
    }

    // Close button [X]
    float close_x = pw * 0.5f - 26.0f;
    float close_y = -ph * 0.5f + 26.0f;
    if (fabsf(mx - close_x) <= 13.0f && fabsf(my - close_y) <= 13.0f)
    {
        game->cursor = rr_game_cursor_pointer;
        if (game->input_data->mouse_buttons_up_this_tick & 1)
        {
            game->menu_open = rr_game_menu_none;
            return;
        }
    }

    // Per-row button clicks
    float scroll_y = g_saved_loadouts.scroll_y;
    for (int i = 0; i < RR_MAX_SAVED_LOADOUTS; ++i)
    {
        float row_y = VIEWPORT_TOP + 31.0f + i * ROW_STEP - scroll_y;
        if (row_y + ROW_HEIGHT * 0.5f < VIEWPORT_TOP ||
            row_y - ROW_HEIGHT * 0.5f > VIEWPORT_TOP + VIEWPORT_HEIGHT)
            continue;

        struct rr_saved_loadout_entry *entry = &g_saved_loadouts.entries[i];
        float btn_w = 48.0f, btn_h = 28.0f;

        // Save button
        float save_bx = 95.0f;
        if (fabsf(mx - save_bx) <= btn_w * 0.5f && fabsf(my - row_y) <= btn_h * 0.5f &&
            my >= VIEWPORT_TOP && my <= VIEWPORT_TOP + VIEWPORT_HEIGHT)
        {
            game->cursor = rr_game_cursor_pointer;
            if (game->input_data->mouse_buttons_up_this_tick & 1)
            {
                rr_saved_loadouts_save(game, (uint8_t)i);
                return;
            }
        }

        // Load button
        float load_bx = 155.0f;
        if (fabsf(mx - load_bx) <= btn_w * 0.5f && fabsf(my - row_y) <= btn_h * 0.5f &&
            my >= VIEWPORT_TOP && my <= VIEWPORT_TOP + VIEWPORT_HEIGHT)
        {
            if (entry->is_saved)
            {
                game->cursor = rr_game_cursor_pointer;
                if (game->input_data->mouse_buttons_up_this_tick & 1)
                {
                    rr_saved_loadouts_apply(game, (uint8_t)i);
                    return;
                }
            }
        }

        // Clear button
        if (entry->is_saved)
        {
            float clr_bx = 215.0f;
            float clr_w = 44.0f;
            if (fabsf(mx - clr_bx) <= clr_w * 0.5f && fabsf(my - row_y) <= btn_h * 0.5f &&
                my >= VIEWPORT_TOP && my <= VIEWPORT_TOP + VIEWPORT_HEIGHT)
            {
                game->cursor = rr_game_cursor_pointer;
                if (game->input_data->mouse_buttons_up_this_tick & 1)
                {
                    rr_saved_loadouts_clear(game, (uint8_t)i);
                    return;
                }
            }
        }

        // Click directly on the mini loadout area to Load
        float slot_min_x = -228.0f - 11.0f;
        float slot_max_x = -228.0f + 11 * 22.0f + 11.0f;
        if (entry->is_saved && mx >= slot_min_x && mx <= slot_max_x &&
            fabsf(my - row_y) <= 22.0f &&
            my >= VIEWPORT_TOP && my <= VIEWPORT_TOP + VIEWPORT_HEIGHT)
        {
            game->cursor = rr_game_cursor_pointer;
            if (game->input_data->mouse_buttons_up_this_tick & 1)
            {
                rr_saved_loadouts_apply(game, (uint8_t)i);
                return;
            }
        }
    }
}

static void panel_poll_events(struct rr_ui_element *this, struct rr_game *game)
{
    if (game->menu_open != rr_game_menu_saved_loadouts)
        return;
    if (game->cache.hide_ui && game->simulation_ready)
        return;
    if (this->completely_hidden)
        return;

    rr_ui_element_check_if_focused(this, game);
}

static void panel_animate(struct rr_ui_element *this, struct rr_game *game)
{
    if (game->menu_open != rr_game_menu_saved_loadouts ||
        (game->cache.hide_ui && game->simulation_ready))
    {
        this->completely_hidden = 1;
        this->width = 0.0f;
        this->height = 0.0f;
        return;
    }

    this->completely_hidden = 0;
    this->width = this->abs_width;
    this->height = this->abs_height;

    // Smooth scrolling animation
    g_saved_loadouts.scroll_y = rr_lerp(g_saved_loadouts.scroll_y,
                                        g_saved_loadouts.scroll_target,
                                        16.0f * game->lerp_delta);
}

static uint8_t panel_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    return game->menu_open == rr_game_menu_saved_loadouts &&
           (!game->cache.hide_ui || !game->simulation_ready);
}

struct rr_ui_element *rr_ui_saved_loadouts_panel_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = PANEL_WIDTH;
    this->abs_height = PANEL_HEIGHT;
    this->width = 0.0f;
    this->height = 0.0f;
    this->completely_hidden = 1;
    this->on_render = panel_on_render;
    this->on_event = panel_on_event;
    this->poll_events = panel_poll_events;
    this->animate = panel_animate;
    this->should_show = panel_should_show;
    return this;
}
