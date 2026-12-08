#include <Client/Ui/InGame/WitchDialogue.h>
#include <Client/Ui/Engine.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Renderer/RenderWitchNPC.h>
#include <Client/InputData.h>
#include <Client/Storage.h>
#include <Client/Assets/RenderFunctions.h>
#include <Shared/Bitset.h>
#include <Shared/StaticData.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Recipe definition for potions & special alchemical petals
#define RR_WITCH_RECIPE_COUNT 7
struct rr_potion_recipe_def
{
    uint8_t potion_id;
    uint8_t ingredient_count; // 2, 3, or 4 ingredients
    uint8_t petals[4];
    uint8_t petal_req[4];
    const char *name;
    const char *petal_names[4];
    const char *effect_desc;
    const char *dialogue_intro;
    uint8_t is_petal_craft;
    uint8_t result_petal_id;
};

static const struct rr_potion_recipe_def s_recipes[RR_WITCH_RECIPE_COUNT] = {
    {
        RR_POTION_SWIFTNESS, 2,
        {rr_petal_id_droplet, rr_petal_id_feather, 0, 0},
        {1, 1, 0, 0},
        "Swiftness",
        {"Droplet", "Feather", "", ""},
        "+10% Speed",
        "Ah, Swiftness Elixir! Fuses Droplet & Feather petals to give you +10% Movement Speed!",
        0, 0
    },
    {
        RR_POTION_STRENGTH, 2,
        {rr_petal_id_stinger, rr_petal_id_fossil, 0, 0},
        {1, 1, 0, 0},
        "Strength",
        {"Stinger", "Fossil", "", ""},
        "+15% Damage",
        "Strength Potion! Bottled primal fury from Stinger & Fossil. Boosts all damage by +15%!",
        0, 0
    },
    {
        RR_POTION_QUICK_PETAL, 3,
        {rr_petal_id_berry, rr_petal_id_feather, rr_petal_id_leaf, 0},
        {1, 1, 1, 0},
        "Quick Petal",
        {"Berry", "Feather", "Leaf", ""},
        "+15% Reload",
        "Quick Petal Potion! Blends Berry, Feather & Leaf so your petals attack rapidly!",
        0, 0
    },
    {
        RR_POTION_VITALITY, 3,
        {rr_petal_id_cactus, rr_petal_id_azalea, rr_petal_id_leaf, 0},
        {1, 1, 1, 0},
        "Vitality",
        {"Cactus", "Azalea", "Leaf", ""},
        "+20% HP & Regen",
        "Vitality Potion! Distilled from Cactus, Azalea & Leaf, boosting maximum HP and regeneration!",
        0, 0
    },
    {
        RR_POTION_FORTUNE, 3,
        {rr_petal_id_magnet, rr_petal_id_third_eye, rr_petal_id_seed, 0},
        {1, 1, 1, 0},
        "Fortune",
        {"Magnet", "Third Eye", "Seed", ""},
        "+15% Drop Luck",
        "Fortune Potion! Blessed by Magnet, Third Eye & Seed, giving +15% luck for rare creature drops!",
        0, 0
    },
    {
        RR_POTION_SHIELD, 2,
        {rr_petal_id_chitin, rr_petal_id_cactus, 0, 0},
        {1, 1, 0, 0},
        "Iron Skin",
        {"Chitin", "Cactus", "", ""},
        "-15% Dmg Taken",
        "Iron Skin Potion! Fuses Chitin & Cactus petals to grant you -15% damage reduction!",
        0, 0
    },
    {
        7, 4,
        {rr_petal_id_lightning, rr_petal_id_leaf, rr_petal_id_fireball, rr_petal_id_snowflake},
        {2, 2, 2, 2},
        "Elemental",
        {"Lightning", "Leaf", "Fireball", "Snowflake"},
        "Fusion Petal",
        "The Elemental Fusion! Synthesizes 2 Lightning, 2 Leaf, 2 Fireball & 2 Snowflake petals into the legendary Elemental Petal!",
        1,
        rr_petal_id_elemental
    }
};

#define RR_BREW_RARITY_COUNT 10
static const char *s_rarity_labels[RR_BREW_RARITY_COUNT] = {
    "Common", "Unusual", "Rare", "Epic", "Legendary", "Mythic", "Exotic", "Ancient", "Hyper", "Omega"
};

static void get_potion_effect_str(uint8_t potion_id, uint8_t rarity, char *out, size_t out_sz)
{
    int buff_pct = 2 + 2 * (int)rarity;
    switch (potion_id)
    {
        case RR_POTION_SWIFTNESS:
            snprintf(out, out_sz, "+%d%% Speed", buff_pct);
            break;
        case RR_POTION_STRENGTH:
            snprintf(out, out_sz, "+%d%% Damage", buff_pct);
            break;
        case RR_POTION_QUICK_PETAL:
            snprintf(out, out_sz, "+%d%% Reload", buff_pct);
            break;
        case RR_POTION_VITALITY:
            snprintf(out, out_sz, "+%d%% HP & Regen", buff_pct);
            break;
        case RR_POTION_FORTUNE:
            snprintf(out, out_sz, "+%d%% Drop Luck", buff_pct);
            break;
        case RR_POTION_SHIELD:
            snprintf(out, out_sz, "-%d%% Dmg Taken", buff_pct);
            break;
        default:
            snprintf(out, out_sz, "+%d%% Buff", buff_pct);
            break;
    }
}

static float s_dialogue_open_progress = 0.0f;
static float s_brewing_slide_down = 0.0f;

// Dimensions: +30% larger (490 * 1.30 = 637, 435 * 1.30 = 566)
#define WITCH_BASE_WIDTH 637.0f
#define WITCH_BASE_HEIGHT 566.0f

static uint8_t witch_dialogue_modal_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (game->cache.hide_ui)
        return 0;
    return game->witch_dialogue_open;
}

static void witch_dialogue_modal_animate(struct rr_ui_element *this, struct rr_game *game)
{
    static uint8_t s_prev_dialogue_open = 0;
    if (game->witch_dialogue_open && !s_prev_dialogue_open)
    {
        game->witch_crafting_open = 0;
        s_dialogue_open_progress = 0.0f; // Smooth slide-up on open
        s_brewing_slide_down = 0.0f;
        if (game->witch_selected_recipe_id == 0)
            game->witch_selected_recipe_id = 1;
        if (game->witch_dialogue_custom_msg[0] == 0)
        {
            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "Greetings, adventurer! Step closer to my cauldron. Bring me wild petals and I shall brew you wondrous magical potions!");
        }
    }
    s_prev_dialogue_open = game->witch_dialogue_open;

    float dist = 9999.0f;
    uint8_t near_npc = rr_witch_npc_is_near_player(game, &dist);

    if (game->witch_dialogue_open)
    {
        // Smooth slide-up transition from bottom to exact screen center
        s_dialogue_open_progress += (1.0f - s_dialogue_open_progress) * 0.22f;
        if (1.0f - s_dialogue_open_progress < 0.005f)
            s_dialogue_open_progress = 1.0f;

        if (rr_bitset_get_bit(game->input_data->keys_pressed_this_tick, 27)) // Escape
        {
            game->witch_dialogue_open = 0;
            s_dialogue_open_progress = 0.0f;
            s_brewing_slide_down = 0.0f;
        }
        else if (!near_npc && s_dialogue_open_progress > 0.6f && dist > RR_WITCH_INTERACT_RADIUS + 60.0f)
        {
            // Auto close if player walked far away
            game->witch_dialogue_open = 0;
            s_dialogue_open_progress = 0.0f;
            s_brewing_slide_down = 0.0f;
        }
    }
    else
    {
        s_dialogue_open_progress = 0.0f;
        s_brewing_slide_down = 0.0f;
    }

    // Brewing Cauldron Slide-Down & Return Logic
    if (game->witch_cauldron_anim.active)
    {
        s_brewing_slide_down += (1.0f - s_brewing_slide_down) * 0.22f;
        if (1.0f - s_brewing_slide_down < 0.005f)
            s_brewing_slide_down = 1.0f;

        float elapsed = game->daily_streak.local_timer - game->witch_cauldron_anim.start_time;
        if (elapsed >= game->witch_cauldron_anim.duration)
        {
            game->witch_cauldron_anim.active = 0;
            const char *pname = "Swiftness";
            uint8_t pid = game->witch_selected_recipe_id;
            if (pid >= 1 && pid <= RR_WITCH_RECIPE_COUNT)
                pname = s_recipes[pid - 1].name;

            uint8_t r_idx = game->witch_cauldron_anim.rarity;
            if (r_idx >= RR_BREW_RARITY_COUNT) r_idx = 0;

            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "✨ Transmutation complete! %u %s %s are ready in your bag! What shall we craft next?",
                     game->witch_cauldron_anim.count, s_rarity_labels[r_idx], pname);
        }
    }
    else
    {
        s_brewing_slide_down += (0.0f - s_brewing_slide_down) * 0.18f;
        if (s_brewing_slide_down < 0.005f)
            s_brewing_slide_down = 0.0f;
    }

    if (game->witch_crafting_amount == 0)
        game->witch_crafting_amount = 1;
    if (game->witch_selected_recipe_id == 0)
        game->witch_selected_recipe_id = 1;

    // All recipes and rarities are unlocked for all players (quests removed)
    for (int k = 1; k <= RR_WITCH_RECIPE_COUNT; ++k)
        for (int r = 0; r < rr_rarity_id_max; ++r)
            game->potion_recipe_unlocked[k][r] = 1;

    if (game->potion_quest.active_quest_id > 0)
    {
        memset(&game->potion_quest, 0, sizeof(game->potion_quest));
        rr_storage_save_potions(game);
    }

    if (game->renderer)
    {
        float scale = game->renderer->scale > 0.05f ? game->renderer->scale : 1.0f;
        float scr_w = (float)game->renderer->width / scale;
        float scr_h = (float)game->renderer->height / scale;

        float base_w = WITCH_BASE_WIDTH;
        float base_h = WITCH_BASE_HEIGHT;
        // Responsive scaling: adjusts smoothly to fit any screen size including mobile
        float ui_scale = fminf(1.0f, fminf((scr_w - 20.0f) / base_w, (scr_h - 20.0f) / base_h));
        if (ui_scale < 0.30f) ui_scale = 0.30f;

        this->width = base_w;
        this->height = base_h;
        this->abs_width = base_w * scale * ui_scale;
        this->abs_height = base_h * scale * ui_scale;
        this->abs_x = (float)game->renderer->width * 0.5f;
        this->abs_y = (float)game->renderer->height * 0.5f;
    }
}

// Render formatted 2-line dialogue speech text
static void render_dialogue_speech(struct rr_renderer *r, const char *msg, float x, float y)
{
    if (!msg || !msg[0])
        return;

    char line1[80] = {0};
    char line2[96] = {0};
    size_t len = strlen(msg);

    if (len <= 54)
    {
        rr_renderer_set_text_align(r, 0);
        rr_renderer_set_text_baseline(r, 1);
        rr_renderer_set_text_size(r, 13.5f);
        rr_renderer_set_fill(r, 0xfff3e5f5);
        rr_renderer_fill_text(r, msg, x, y + 10.0f);
        return;
    }

    size_t split = 52;
    if (split > len) split = len;
    while (split > 28 && msg[split] != ' ')
        split--;

    if (msg[split] == ' ')
    {
        strncpy(line1, msg, split);
        line1[split] = '\0';
        strncpy(line2, msg + split + 1, sizeof(line2) - 1);
    }
    else
    {
        strncpy(line1, msg, sizeof(line1) - 1);
    }

    rr_renderer_set_text_align(r, 0);
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_size(r, 13.0f);
    rr_renderer_set_fill(r, 0xfff3e5f5);
    rr_renderer_fill_text(r, line1, x, y);
    if (line2[0])
    {
        rr_renderer_fill_text(r, line2, x, y + 18.0f);
    }
}

static void witch_dialogue_modal_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    if (!witch_dialogue_modal_should_show(this, game))
        return;

    struct rr_renderer *r = game->renderer;
    float scale = r->scale > 0.05f ? r->scale : 1.0f;
    float scr_w = (float)r->width / scale;
    float scr_h = (float)r->height / scale;

    float base_w = WITCH_BASE_WIDTH;
    float base_h = WITCH_BASE_HEIGHT;
    // Responsive scaling for all screens including mobile
    float ui_scale = fminf(1.0f, fminf((scr_w - 20.0f) / base_w, (scr_h - 20.0f) / base_h));
    if (ui_scale < 0.30f) ui_scale = 0.30f;

    float w = base_w;
    float h = base_h;
    float half_w = w * 0.5f;
    float half_h = h * 0.5f;
    float t_time = game->daily_streak.local_timer;

    // 1. Fullscreen Dim Backdrop with smooth fade-in
    float bg_alpha_factor = s_dialogue_open_progress;
    if (bg_alpha_factor < 0.0f) bg_alpha_factor = 0.0f;
    if (bg_alpha_factor > 1.0f) bg_alpha_factor = 1.0f;
    uint32_t bg_alpha = (uint32_t)(0x90 * bg_alpha_factor);

    struct rr_renderer_context_state bg_st;
    rr_renderer_context_state_init(r, &bg_st);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_set_fill(r, (bg_alpha << 24) | 0x090611);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, 0, 0, (float)r->width, (float)r->height);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &bg_st);

    // 2. Slide-up from bottom + Slide-down on brewing
    float slide_up_offset = (1.0f - s_dialogue_open_progress) * ((float)r->height * 0.65f + 120.0f);
    float brew_down_offset = s_brewing_slide_down * ((float)r->height * 0.75f + 360.0f);
    float center_x = (float)r->width * 0.5f;
    float center_y = (float)r->height * 0.5f + slide_up_offset + brew_down_offset;

    float eff_scale = scale * ui_scale;
    float mouse_x = (game->input_data->mouse_x - center_x) / eff_scale;
    float mouse_y = (game->input_data->mouse_y - center_y) / eff_scale;

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(r, center_x, center_y);
    rr_renderer_scale(r, eff_scale);

    // ==========================================
    // Modal Background: SHARP SQUARE CORNERS (NO ROUNDING)
    // ==========================================
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -half_w, -half_h, w, h);
    rr_renderer_set_fill(r, 0xf8150d22);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.5f);
    rr_renderer_set_stroke(r, 0xffffa726); // Warm Amber Gold outer border
    rr_renderer_stroke(r);

    // Inner subtle neon violet accent line (square, no rounding)
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -half_w + 3.0f, -half_h + 3.0f, w - 6.0f, h - 6.0f);
    rr_renderer_set_line_width(r, 1.2f);
    rr_renderer_set_stroke(r, 0x44ab47bc);
    rr_renderer_stroke(r);

    // ==========================================
    // 1. Top Header Bar (Square, no rounding)
    // ==========================================
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -half_w + 5.0f, -half_h + 5.0f, w - 10.0f, 38.0f);
    rr_renderer_set_fill(r, 0xff28173e);
    rr_renderer_fill(r);

    // Header Title
    rr_renderer_set_text_align(r, 1);    // Center
    rr_renderer_set_text_baseline(r, 1); // Middle
    rr_renderer_set_text_size(r, 18.0f);
    rr_renderer_set_fill(r, 0xffffe082);
    rr_renderer_fill_text(r, "🔮 Sky's Alchemy Workshop ⚗️", 0, -half_h + 24.0f);

    // Close Button [X] at top-right (Square, no rounding)
    float close_size = 26.0f;
    float close_x = half_w - close_size * 0.5f - 10.0f;
    float close_y = -half_h + 24.0f;
    uint8_t hover_close = (fabsf(mouse_x - close_x) <= close_size * 0.5f &&
                           fabsf(mouse_y - close_y) <= close_size * 0.5f);
    if (hover_close)
        game->cursor = rr_game_cursor_pointer;

    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(r, &cstate);
    rr_renderer_translate(r, close_x, close_y);
    if (hover_close)
    {
        rr_renderer_begin_path(r);
        rr_renderer_rect(r, -close_size * 0.5f - 2.0f, -close_size * 0.5f - 2.0f,
                         close_size + 4.0f, close_size + 4.0f);
        rr_renderer_set_fill(r, 0x55ff5252);
        rr_renderer_fill(r);
    }
    rr_renderer_set_fill(r, hover_close ? 0xffff5252 : 0x80fc3434);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -close_size * 0.5f, -close_size * 0.5f,
                     close_size, close_size);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, hover_close ? 2.5f : 2.0f);
    rr_renderer_set_stroke(r, hover_close ? 0xffffffff : 0xcfffffff);
    rr_renderer_begin_path(r);
    rr_renderer_move_to(r, -close_size * 0.25f, -close_size * 0.25f);
    rr_renderer_line_to(r, close_size * 0.25f, close_size * 0.25f);
    rr_renderer_move_to(r, -close_size * 0.25f, close_size * 0.25f);
    rr_renderer_line_to(r, close_size * 0.25f, -close_size * 0.25f);
    rr_renderer_stroke(r);
    rr_renderer_context_state_free(r, &cstate);

    // ==========================================
    // 2. Recipe Tabs Selection (7 Recipes, Square, no rounding)
    // ==========================================
    float tabs_y = -half_h + 48.0f;
    float tab_h = 52.0f;
    float tab_w = 82.0f;
    float tab_spacing = 5.0f;
    float tabs_start_x = -half_w + 17.5f;

    uint8_t selected_recipe_id = game->witch_selected_recipe_id;
    if (selected_recipe_id < 1 || selected_recipe_id > RR_WITCH_RECIPE_COUNT)
        selected_recipe_id = 1;

    uint8_t selected_rarity = game->witch_crafting_rarity;
    if (selected_rarity >= RR_BREW_RARITY_COUNT)
        selected_rarity = 0;

    for (int t_idx = 0; t_idx < RR_WITCH_RECIPE_COUNT; ++t_idx)
    {
        float tx = tabs_start_x + (float)t_idx * (tab_w + tab_spacing);
        uint8_t pid = s_recipes[t_idx].potion_id;
        uint8_t is_selected = (pid == selected_recipe_id);

        uint8_t hover_tab = (mouse_x >= tx && mouse_x <= tx + tab_w &&
                             mouse_y >= tabs_y && mouse_y <= tabs_y + tab_h);
        if (hover_tab)
            game->cursor = rr_game_cursor_pointer;

        if (hover_tab && !is_selected)
        {
            rr_renderer_begin_path(r);
            rr_renderer_rect(r, tx - 2.0f, tabs_y - 2.0f, tab_w + 4.0f, tab_h + 4.0f);
            rr_renderer_set_fill(r, 0x33ffe082);
            rr_renderer_fill(r);
        }

        rr_renderer_begin_path(r);
        rr_renderer_rect(r, tx, tabs_y, tab_w, tab_h);
        if (is_selected)
            rr_renderer_set_fill(r, hover_tab ? 0xff452b69 : 0xff382156);
        else
            rr_renderer_set_fill(r, hover_tab ? 0xff2d1a45 : 0xff1b0f2a);
        rr_renderer_fill(r);

        rr_renderer_set_line_width(r, is_selected ? 2.2f : (hover_tab ? 1.8f : 1.2f));
        if (is_selected)
            rr_renderer_set_stroke(r, 0xffffa726); // Gold for selected
        else if (hover_tab)
            rr_renderer_set_stroke(r, 0xffffe082); // Bright glow for hover
        else
            rr_renderer_set_stroke(r, 0xff412d5e);
        rr_renderer_stroke(r);

        // Icon: Petal or Potion bottle
        if (s_recipes[t_idx].is_petal_craft)
        {
            struct rr_renderer_context_state tb_st;
            rr_renderer_context_state_init(r, &tb_st);
            rr_renderer_translate(r, tx + tab_w * 0.5f, tabs_y + 16.0f);
            rr_renderer_scale(r, 0.65f);
            rr_renderer_draw_static_petal(r, s_recipes[t_idx].result_petal_id, selected_rarity, 0);
            rr_renderer_context_state_free(r, &tb_st);
        }
        else
        {
            struct rr_renderer_context_state tb_st;
            rr_renderer_context_state_init(r, &tb_st);
            rr_renderer_translate(r, tx + tab_w * 0.5f, tabs_y + 16.0f);
            render_potion_bottle(r, pid, selected_rarity, 0.48f);
            rr_renderer_context_state_free(r, &tb_st);
        }

        // Recipe Name
        rr_renderer_set_text_align(r, 1);
        rr_renderer_set_text_size(r, 10.0f);
        rr_renderer_set_fill(r, is_selected ? 0xffffe082 : (hover_tab ? 0xffffffff : 0xffb0bec5));
        rr_renderer_fill_text(r, s_recipes[t_idx].name, tx + tab_w * 0.5f, tabs_y + 34.0f);

        // Inventory Count Badge
        char bag_buf[24];
        uint32_t bag_cnt = s_recipes[t_idx].is_petal_craft ?
            game->inventory[s_recipes[t_idx].result_petal_id][selected_rarity] :
            game->potion_inventory[pid][selected_rarity];
        snprintf(bag_buf, sizeof(bag_buf), "x%u", bag_cnt);
        rr_renderer_set_text_size(r, 9.5f);
        rr_renderer_set_fill(r, 0xff81c784);
        rr_renderer_fill_text(r, bag_buf, tx + tab_w * 0.5f, tabs_y + 45.0f);
    }

    // ==========================================
    // 3. Rarity Selector Bar (Common -> Omega, 2 rows of 5, Square, no rounding)
    // ==========================================
    float rarity_bar_y = tabs_y + tab_h + 6.0f;
    float rarity_btn_h = 24.0f;
    float rarity_btn_w = 116.0f;
    float rarity_spacing_x = 6.0f;
    float rarity_spacing_y = 4.0f;
    float rarity_start_x = -half_w + 16.5f;

    for (int r_idx = 0; r_idx < RR_BREW_RARITY_COUNT; ++r_idx)
    {
        int row = r_idx / 5;
        int col = r_idx % 5;
        float rx = rarity_start_x + (float)col * (rarity_btn_w + rarity_spacing_x);
        float ry = rarity_bar_y + (float)row * (rarity_btn_h + rarity_spacing_y);
        uint8_t is_sel_r = (r_idx == selected_rarity);

        uint8_t hover_r = (mouse_x >= rx && mouse_x <= rx + rarity_btn_w &&
                           mouse_y >= ry && mouse_y <= ry + rarity_btn_h);
        if (hover_r)
            game->cursor = rr_game_cursor_pointer;

        uint32_t col_val = (r_idx < rr_rarity_id_max) ? RR_RARITY_COLORS[r_idx] : 0xffffffff;

        // Hover glow
        if (hover_r && !is_sel_r)
        {
            rr_renderer_begin_path(r);
            rr_renderer_rect(r, rx - 1.5f, ry - 1.5f, rarity_btn_w + 3.0f, rarity_btn_h + 3.0f);
            rr_renderer_set_fill(r, 0x44ffffff);
            rr_renderer_fill(r);
        }

        rr_renderer_begin_path(r);
        rr_renderer_rect(r, rx, ry, rarity_btn_w, rarity_btn_h);
        if (is_sel_r)
            rr_renderer_set_fill(r, 0xff3b245c);
        else
            rr_renderer_set_fill(r, hover_r ? 0xff25173a : 0xff160d24);
        rr_renderer_fill(r);

        rr_renderer_set_line_width(r, is_sel_r ? 2.0f : 1.0f);
        rr_renderer_set_stroke(r, is_sel_r ? col_val : (hover_r ? 0xffffe082 : (col_val & 0x7fffffff)));
        rr_renderer_stroke(r);

        // Text (All unlocked, clean labels)
        rr_renderer_set_text_align(r, 1);
        rr_renderer_set_text_baseline(r, 1);
        rr_renderer_set_text_size(r, 11.0f);
        if (is_sel_r)
            rr_renderer_set_fill(r, col_val);
        else if (hover_r)
            rr_renderer_set_fill(r, 0xffffffff);
        else
            rr_renderer_set_fill(r, 0xffd1c4e9);

        rr_renderer_fill_text(r, s_rarity_labels[r_idx], rx + rarity_btn_w * 0.5f, ry + rarity_btn_h * 0.5f);
    }

    // ==========================================
    // 4. Middle Section: The Alchemy Crucible (Square, no rounding)
    // ==========================================
    float card_y = rarity_bar_y + (rarity_btn_h * 2.0f + rarity_spacing_y) + 6.0f;
    float card_h = 260.0f;
    float card_w = w - 24.0f;

    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -half_w + 12.0f, card_y, card_w, card_h);
    rr_renderer_set_fill(r, 0xff241538);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, 0xffffb74d);
    rr_renderer_stroke(r);

    const struct rr_potion_recipe_def *cur_rec = &s_recipes[selected_recipe_id - 1];
    uint8_t ing_count = cur_rec->ingredient_count;
    uint32_t craft_amount = game->witch_crafting_amount;
    if (craft_amount == 0) craft_amount = 1;

    // Check max possible based on selected rarity ingredients
    uint32_t max_possible = 999999;
    uint8_t can_craft = 1;
    for (uint8_t i = 0; i < ing_count; ++i)
    {
        uint32_t req = cur_rec->petal_req[i];
        uint32_t cnt = game->inventory[cur_rec->petals[i]][selected_rarity];
        uint32_t possible = req > 0 ? (cnt / req) : 0;
        if (possible < max_possible) max_possible = possible;
        if (cnt < req * craft_amount) can_craft = 0;
    }
    if (max_possible == 999999 || max_possible == 0) max_possible = 1;

    float slots_y = card_y + 60.0f;
    float slot_size = (ing_count == 4) ? 54.0f : ((ing_count == 2) ? 68.0f : 62.0f);

    // Render Ingredient Slots (Square, no rounding)
    for (uint8_t s = 0; s < ing_count; ++s)
    {
        float sx;
        if (ing_count == 4)
            sx = -225.0f + (float)s * 75.0f;
        else if (ing_count == 2)
            sx = (s == 0) ? -175.0f : -20.0f;
        else
            sx = (s == 0) ? -210.0f : ((s == 1) ? -95.0f : 20.0f);

        uint8_t pet_id = cur_rec->petals[s];
        uint32_t pet_cnt = game->inventory[pet_id][selected_rarity];
        uint32_t req_cnt = cur_rec->petal_req[s] * craft_amount;
        uint8_t hover_s = (fabsf(mouse_x - sx) <= slot_size * 0.5f &&
                           fabsf(mouse_y - slots_y) <= slot_size * 0.5f);
        if (hover_s)
            game->cursor = rr_game_cursor_pointer;

        if (hover_s)
        {
            rr_renderer_begin_path(r);
            rr_renderer_rect(r, sx - slot_size * 0.5f - 2.0f, slots_y - slot_size * 0.5f - 2.0f,
                             slot_size + 4.0f, slot_size + 4.0f);
            rr_renderer_set_fill(r, 0x4440c4ff);
            rr_renderer_fill(r);
        }

        rr_renderer_begin_path(r);
        rr_renderer_rect(r, sx - slot_size * 0.5f, slots_y - slot_size * 0.5f,
                         slot_size, slot_size);
        rr_renderer_set_fill(r, hover_s ? 0xff28173d : 0xff1c102b);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, hover_s ? 2.5f : 2.0f);
        rr_renderer_set_stroke(r, hover_s ? 0xff40c4ff : ((pet_cnt >= req_cnt) ? 0xff4caf50 : 0xffe53935));
        rr_renderer_stroke(r);

        // Vector petal with selected rarity
        struct rr_renderer_context_state s_st;
        rr_renderer_context_state_init(r, &s_st);
        rr_renderer_translate(r, sx, slots_y - 4.0f);
        rr_renderer_scale(r, (ing_count == 4) ? 0.95f : ((ing_count == 2) ? 1.20f : 1.05f));
        rr_renderer_draw_static_petal(r, pet_id, selected_rarity, 0);
        rr_renderer_context_state_free(r, &s_st);

        // Petal Name badge (Square, no rounding)
        rr_renderer_begin_path(r);
        rr_renderer_rect(r, sx - 28.0f, slots_y + 16.0f, 56.0f, 13.0f);
        rr_renderer_set_fill(r, 0xd010091c);
        rr_renderer_fill(r);
        rr_renderer_set_text_align(r, 1);
        rr_renderer_set_text_size(r, 9.5f);
        rr_renderer_set_fill(r, hover_s ? 0xff80d8ff : 0xffffffff);
        rr_renderer_fill_text(r, cur_rec->petal_names[s], sx, slots_y + 22.5f);

        // Count below Slot
        char cnt_buf[32];
        snprintf(cnt_buf, sizeof(cnt_buf), "%u / %u", pet_cnt, req_cnt);
        rr_renderer_set_text_size(r, 12.0f);
        rr_renderer_set_fill(r, (pet_cnt >= req_cnt) ? 0xffa5d6a7 : 0xffef9a9a);
        rr_renderer_fill_text(r, cnt_buf, sx, slots_y + 44.0f);

        // Plus Operator "+" between ingredient slots
        if (s < ing_count - 1)
        {
            float plus_x;
            if (ing_count == 4)
                plus_x = sx + 37.5f;
            else if (ing_count == 2)
                plus_x = -97.5f;
            else
                plus_x = (s == 0) ? -152.5f : -37.5f;
            float plus_pulse = 0.85f + 0.15f * sinf(t_time * 3.5f);
            rr_renderer_set_text_size(r, 22.0f * plus_pulse);
            rr_renderer_set_fill(r, 0xffffca28);
            rr_renderer_fill_text(r, "+", plus_x, slots_y);
        }
    }

    // Transmutation Arrow "➔"
    float arrow_x = (ing_count == 4) ? 70.0f : ((ing_count == 2) ? 75.0f : 105.0f);
    float arrow_pulse = 0.65f + 0.35f * sinf(t_time * 5.0f);
    rr_renderer_set_text_size(r, 26.0f);
    rr_renderer_set_fill(r, can_craft ? 0xffffca28 : 0xff887d99);
    rr_renderer_fill_text(r, "➔", arrow_x, slots_y);

    float chev_x = arrow_x - 14.0f + fmodf(t_time * 32.0f, 28.0f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, chev_x, slots_y, 3.0f * arrow_pulse);
    rr_renderer_set_fill(r, 0xffffe082);
    rr_renderer_fill(r);

    // Result Slot: Crafted Potion Bottle or Petal (Square, no rounding)
    float res_x = (ing_count == 4) ? 160.0f : ((ing_count == 2) ? 175.0f : 190.0f);
    float res_size = 74.0f;
    uint8_t hover_res = (fabsf(mouse_x - res_x) <= res_size * 0.5f &&
                         fabsf(mouse_y - slots_y) <= res_size * 0.5f);
    if (hover_res)
        game->cursor = rr_game_cursor_pointer;

    if (hover_res)
    {
        rr_renderer_begin_path(r);
        rr_renderer_rect(r, res_x - res_size * 0.5f - 2.0f, slots_y - res_size * 0.5f - 2.0f,
                         res_size + 4.0f, res_size + 4.0f);
        rr_renderer_set_fill(r, 0x55ffb74d);
        rr_renderer_fill(r);
    }

    rr_renderer_begin_path(r);
    rr_renderer_rect(r, res_x - res_size * 0.5f, slots_y - res_size * 0.5f,
                     res_size, res_size);
    rr_renderer_set_fill(r, hover_res ? 0xff41225e : 0xff321b47);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, hover_res ? 3.0f : 2.5f);
    rr_renderer_set_stroke(r, hover_res ? 0xffffe082 : 0xffffb74d);
    rr_renderer_stroke(r);

    // Sparkles
    for (int p = 0; p < 3; ++p)
    {
        float p_t = t_time * 1.8f + p * 1.1f;
        float p_phase = fmodf(p_t, 1.8f) / 1.8f;
        float px = res_x + sinf(p_t * 3.5f) * 14.0f;
        float py = slots_y - 8.0f - p_phase * 26.0f;
        float pr = (1.0f - p_phase) * 3.2f;
        if (pr > 0.4f)
        {
            rr_renderer_begin_path(r);
            rr_renderer_arc(r, px, py, pr);
            rr_renderer_set_fill(r, 0x88ffa726);
            rr_renderer_fill(r);
        }
    }

    // Floating Result Item with selected rarity
    float potion_bob = sinf(t_time * 3.2f) * 3.0f;
    struct rr_renderer_context_state res_st;
    rr_renderer_context_state_init(r, &res_st);
    rr_renderer_translate(r, res_x, slots_y - 6.0f + potion_bob);
    if (cur_rec->is_petal_craft)
    {
        rr_renderer_scale(r, 1.45f);
        rr_renderer_draw_static_petal(r, cur_rec->result_petal_id, selected_rarity, 0);
    }
    else
    {
        render_potion_bottle(r, cur_rec->potion_id, selected_rarity, 0.95f);
    }
    rr_renderer_context_state_free(r, &res_st);

    // Name badge on result slot (Square, no rounding)
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, res_x - 34.0f, slots_y + 16.0f, 68.0f, 14.0f);
    rr_renderer_set_fill(r, 0xd010091c);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 1.0f);
    rr_renderer_set_stroke(r, 0xffffb74d);
    rr_renderer_stroke(r);
    rr_renderer_set_text_size(r, 10.0f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill_text(r, cur_rec->name, res_x, slots_y + 23.0f);

    // Effect badge below result
    char eff_buf[64];
    if (cur_rec->is_petal_craft)
    {
        snprintf(eff_buf, sizeof(eff_buf), "Elemental Fusion");
    }
    else
    {
        char eff_type[32];
        get_potion_effect_str(cur_rec->potion_id, selected_rarity, eff_type, sizeof(eff_type));
        int dur_sec = 300 + 30 * (int)selected_rarity;
        if (dur_sec % 60 == 0)
            snprintf(eff_buf, sizeof(eff_buf), "%s (%dm)", eff_type, dur_sec / 60);
        else
            snprintf(eff_buf, sizeof(eff_buf), "%s (%dm %02ds)", eff_type, dur_sec / 60, dur_sec % 60);
    }
    rr_renderer_set_text_size(r, 11.5f);
    rr_renderer_set_fill(r, 0xff80cbc4);
    rr_renderer_fill_text(r, eff_buf, res_x, slots_y + 44.0f);

    // Multiplier Selector Buttons: [ 1x ] [ 5x ] [ 10x ] [ MAX ] (Square, no rounding)
    float mult_y = card_y + 142.0f;
    float mult_btn_w = 64.0f;
    float mult_btn_h = 30.0f;
    float mult_xs[4] = {-105.0f, -35.0f, 35.0f, 105.0f};
    const char *mult_labels[4] = {"1x", "5x", "10x", "MAX"};

    for (int i = 0; i < 4; ++i)
    {
        uint8_t is_selected = 0;
        if (i == 0 && craft_amount == 1) is_selected = 1;
        else if (i == 1 && craft_amount == 5) is_selected = 1;
        else if (i == 2 && craft_amount == 10) is_selected = 1;
        else if (i == 3 && craft_amount == max_possible && craft_amount > 10) is_selected = 1;

        uint8_t hover_mult = (fabsf(mouse_x - mult_xs[i]) <= mult_btn_w * 0.5f &&
                              fabsf(mouse_y - mult_y) <= mult_btn_h * 0.5f);
        if (hover_mult)
            game->cursor = rr_game_cursor_pointer;

        if (hover_mult)
        {
            rr_renderer_begin_path(r);
            rr_renderer_rect(r, mult_xs[i] - mult_btn_w * 0.5f - 2.0f, mult_y - mult_btn_h * 0.5f - 2.0f,
                             mult_btn_w + 4.0f, mult_btn_h + 4.0f);
            rr_renderer_set_fill(r, 0x44ffffff);
            rr_renderer_fill(r);
        }

        rr_renderer_begin_path(r);
        rr_renderer_rect(r, mult_xs[i] - mult_btn_w * 0.5f, mult_y - mult_btn_h * 0.5f,
                         mult_btn_w, mult_btn_h);
        if (is_selected)
            rr_renderer_set_fill(r, hover_mult ? 0xffffb74d : 0xffffa726);
        else
            rr_renderer_set_fill(r, hover_mult ? 0xff492d6e : 0xff321f47);
        rr_renderer_fill(r);

        rr_renderer_set_line_width(r, hover_mult ? 2.0f : 1.4f);
        rr_renderer_set_stroke(r, (is_selected || hover_mult) ? 0xffffffff : 0xff543b70);
        rr_renderer_stroke(r);

        rr_renderer_set_text_size(r, 13.0f);
        rr_renderer_set_fill(r, is_selected ? 0xff1e1108 : (hover_mult ? 0xffffe082 : 0xffffffff));
        rr_renderer_fill_text(r, mult_labels[i], mult_xs[i], mult_y);
    }

    // Main Action Button (BREW ONLY - Quests removed, Square, no rounding)
    float btn_y = card_y + 205.0f;
    float btn_w = 340.0f;
    float btn_h = 44.0f;

    uint8_t hover_act = (fabsf(mouse_x) <= btn_w * 0.5f &&
                         fabsf(mouse_y - btn_y) <= btn_h * 0.5f);
    if (hover_act)
        game->cursor = rr_game_cursor_pointer;

    if (hover_act || can_craft)
    {
        float pulse = hover_act ? 1.0f : (0.5f + 0.5f * sinf(t_time * 4.5f));
        rr_renderer_begin_path(r);
        rr_renderer_rect(r, -btn_w * 0.5f - 3.5f * pulse,
                         btn_y - btn_h * 0.5f - 3.0f * pulse,
                         btn_w + 7.0f * pulse,
                         btn_h + 6.0f * pulse);
        rr_renderer_set_fill(r, can_craft ? (hover_act ? 0x6666bb6a : 0x4443a047) : 0x33ffffff);
        rr_renderer_fill(r);
    }

    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -btn_w * 0.5f, btn_y - btn_h * 0.5f,
                     btn_w, btn_h);
    if (can_craft)
        rr_renderer_set_fill(r, hover_act ? 0xff4caf50 : 0xff43a047);
    else
        rr_renderer_set_fill(r, hover_act ? 0xff4c3e59 : 0xff3d3447);
    rr_renderer_fill(r);

    rr_renderer_set_line_width(r, hover_act ? 2.4f : 1.8f);
    rr_renderer_set_stroke(r, (can_craft || hover_act) ? 0xffffffff : 0xff5e526e);
    rr_renderer_stroke(r);

    char brew_lbl[64];
    if (can_craft)
    {
        if (cur_rec->is_petal_craft)
            snprintf(brew_lbl, sizeof(brew_lbl), "⚡ Craft %s %s x%u",
                     s_rarity_labels[selected_rarity], cur_rec->name, craft_amount);
        else
            snprintf(brew_lbl, sizeof(brew_lbl), "🧪 Brew %s %s x%u",
                     s_rarity_labels[selected_rarity], cur_rec->name, craft_amount);
    }
    else
        snprintf(brew_lbl, sizeof(brew_lbl), "Not Enough %s Petals", s_rarity_labels[selected_rarity]);

    rr_renderer_set_text_size(r, 15.0f);
    rr_renderer_set_fill(r, can_craft ? 0xffffffff : (hover_act ? 0xffcccccc : 0xffaaaaaa));
    rr_renderer_fill_text(r, brew_lbl, 0, btn_y);

    // ==========================================
    // 5. BOTTOM SECTION: THE WITCH'S DIALOGUE BOX (Square, no rounding)
    // ==========================================
    float dial_box_h = 100.0f;
    float dial_box_y = half_h - dial_box_h - 12.0f;
    float dial_box_w = w - 24.0f;

    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -half_w + 12.0f, dial_box_y, dial_box_w, dial_box_h);
    rr_renderer_set_fill(r, 0xf6190e29);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, 0xffffb74d);
    rr_renderer_stroke(r);

    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -half_w + 14.0f, dial_box_y + 2.0f, dial_box_w - 4.0f, dial_box_h - 4.0f);
    rr_renderer_set_line_width(r, 1.0f);
    rr_renderer_set_stroke(r, 0x44ba68c8);
    rr_renderer_stroke(r);

    // Left Column: Sky the Witch Vector Avatar (from RenderWitchNPC.c)
    float av_cx = -half_w + 54.0f;
    float av_cy = dial_box_y + dial_box_h * 0.5f;
    rr_witch_npc_draw_avatar(r, av_cx, av_cy, 34.0f, t_time);

    // Right Column: Speaker Tag & Speech Text
    float speech_x = -half_w + 102.0f;
    float speech_y = dial_box_y + 20.0f;

    rr_renderer_set_text_align(r, 0);
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_size(r, 14.0f);
    rr_renderer_set_fill(r, 0xffffe082);
    rr_renderer_fill_text(r, "🧙‍♀️ Sky the Witch:", speech_x, speech_y);

    const char *speech_msg = game->witch_dialogue_custom_msg[0] ?
        game->witch_dialogue_custom_msg :
        "Bring wild petals to transmute into potent magical potions!";
    render_dialogue_speech(r, speech_msg, speech_x, speech_y + 24.0f);

    rr_renderer_context_state_free(r, &state);
}

static void witch_dialogue_modal_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    if (!witch_dialogue_modal_should_show(this, game))
        return;

    // Ignore clicks if panel is currently pushed down for brewing
    if (s_brewing_slide_down > 0.15f)
        return;

    if (!(game->input_data->mouse_buttons_up_this_tick & 1))
        return;

    float scale = game->renderer ? game->renderer->scale : 1.0f;
    if (scale <= 0.05f) scale = 1.0f;

    float scr_w = (float)game->renderer->width / scale;
    float scr_h = (float)game->renderer->height / scale;

    float base_w = WITCH_BASE_WIDTH;
    float base_h = WITCH_BASE_HEIGHT;
    // Responsive scaling
    float ui_scale = fminf(1.0f, fminf((scr_w - 20.0f) / base_w, (scr_h - 20.0f) / base_h));
    if (ui_scale < 0.30f) ui_scale = 0.30f;

    float mouse_x = game->input_data->mouse_x;
    float mouse_y = game->input_data->mouse_y;

    float slide_up_offset = (1.0f - s_dialogue_open_progress) * ((float)game->renderer->height * 0.65f + 120.0f);
    float brew_down_offset = s_brewing_slide_down * ((float)game->renderer->height * 0.75f + 360.0f);
    float center_x = (float)game->renderer->width * 0.5f;
    float center_y = (float)game->renderer->height * 0.5f + slide_up_offset + brew_down_offset;
    float eff_scale = scale * ui_scale;

    float rel_x = (mouse_x - center_x) / eff_scale;
    float rel_y = (mouse_y - center_y) / eff_scale;

    float half_w = base_w * 0.5f;
    float half_h = base_h * 0.5f;

    // Check click outside modal frame -> close (only after panel is mostly slid up to prevent instant close on open-click)
    if (fabsf(rel_x) > half_w || fabsf(rel_y) > half_h)
    {
        if (s_dialogue_open_progress > 0.85f)
        {
            game->witch_dialogue_open = 0;
            return;
        }
        return;
    }

    // Check Close Button [X]
    float close_size = 26.0f;
    float close_x = half_w - close_size * 0.5f - 10.0f;
    float close_y = -half_h + 24.0f;
    if (fabsf(rel_x - close_x) <= close_size * 0.75f &&
        fabsf(rel_y - close_y) <= close_size * 0.75f)
    {
        game->witch_dialogue_open = 0;
        return;
    }

    // Check Recipe Tabs (1..7) Click
    float tabs_y = -half_h + 48.0f;
    float tab_h = 52.0f;
    float tab_w = 82.0f;
    float tab_spacing = 5.0f;
    float tabs_start_x = -half_w + 17.5f;

    for (int t_idx = 0; t_idx < RR_WITCH_RECIPE_COUNT; ++t_idx)
    {
        float tx = tabs_start_x + (float)t_idx * (tab_w + tab_spacing);
        if (rel_x >= tx && rel_x <= tx + tab_w &&
            rel_y >= tabs_y && rel_y <= tabs_y + tab_h)
        {
            game->witch_selected_recipe_id = s_recipes[t_idx].potion_id;
            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "%s", s_recipes[t_idx].dialogue_intro);
            return;
        }
    }

    // Check Rarity Selector (Common -> Omega, 2 rows of 5) Click
    float rarity_bar_y = tabs_y + tab_h + 6.0f;
    float rarity_btn_h = 24.0f;
    float rarity_btn_w = 116.0f;
    float rarity_spacing_x = 6.0f;
    float rarity_spacing_y = 4.0f;
    float rarity_start_x = -half_w + 16.5f;

    for (int r_idx = 0; r_idx < RR_BREW_RARITY_COUNT; ++r_idx)
    {
        int row = r_idx / 5;
        int col = r_idx % 5;
        float rx = rarity_start_x + (float)col * (rarity_btn_w + rarity_spacing_x);
        float ry = rarity_bar_y + (float)row * (rarity_btn_h + rarity_spacing_y);
        if (rel_x >= rx && rel_x <= rx + rarity_btn_w &&
            rel_y >= ry && rel_y <= ry + rarity_btn_h)
        {
            game->witch_crafting_rarity = r_idx;
            uint8_t pid = game->witch_selected_recipe_id;
            if (pid < 1 || pid > RR_WITCH_RECIPE_COUNT) pid = 1;
            char eff_str[32];
            get_potion_effect_str(pid, r_idx, eff_str, sizeof(eff_str));
            int dur_sec = 300 + 30 * r_idx;
            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "Selected %s tier for %s (%s, %dm %02ds)! Place %s petals into the crucible.",
                     s_rarity_labels[r_idx], s_recipes[pid - 1].name, eff_str, dur_sec / 60, dur_sec % 60, s_rarity_labels[r_idx]);
            return;
        }
    }

    uint8_t selected_recipe_id = game->witch_selected_recipe_id;
    if (selected_recipe_id < 1 || selected_recipe_id > RR_WITCH_RECIPE_COUNT)
        selected_recipe_id = 1;
    const struct rr_potion_recipe_def *cur_rec = &s_recipes[selected_recipe_id - 1];

    uint8_t selected_rarity = game->witch_crafting_rarity;
    if (selected_rarity >= RR_BREW_RARITY_COUNT)
        selected_rarity = 0;

    uint8_t ing_count = cur_rec->ingredient_count;
    uint32_t max_possible = 999999;
    for (uint8_t i = 0; i < ing_count; ++i)
    {
        uint32_t req = cur_rec->petal_req[i];
        uint32_t cnt = game->inventory[cur_rec->petals[i]][selected_rarity];
        uint32_t possible = req > 0 ? (cnt / req) : 0;
        if (possible < max_possible) max_possible = possible;
    }
    if (max_possible == 999999 || max_possible == 0) max_possible = 1;

    // Check Multiplier Buttons [1x] [5x] [10x] [MAX]
    float card_y = rarity_bar_y + (rarity_btn_h * 2.0f + rarity_spacing_y) + 6.0f;
    float mult_y = card_y + 142.0f;
    float mult_btn_w = 64.0f;
    float mult_btn_h = 30.0f;
    float mult_xs[4] = {-105.0f, -35.0f, 35.0f, 105.0f};

    for (int i = 0; i < 4; ++i)
    {
        if (rel_x >= mult_xs[i] - mult_btn_w * 0.5f && rel_x <= mult_xs[i] + mult_btn_w * 0.5f &&
            rel_y >= mult_y - mult_btn_h * 0.5f && rel_y <= mult_y + mult_btn_h * 0.5f)
        {
            if (i == 0) game->witch_crafting_amount = 1;
            else if (i == 1) game->witch_crafting_amount = (max_possible >= 5) ? 5 : max_possible;
            else if (i == 2) game->witch_crafting_amount = (max_possible >= 10) ? 10 : max_possible;
            else if (i == 3) game->witch_crafting_amount = max_possible;

            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "Batch set to %ux %s %s! Check your petal stock in the bag.",
                     game->witch_crafting_amount, s_rarity_labels[selected_rarity], cur_rec->name);
            return;
        }
    }

    // Check Action Button (Brew Directly, Quests Removed)
    float btn_y = card_y + 205.0f;
    float btn_w = 340.0f;
    float btn_h = 44.0f;

    if (rel_x >= -btn_w * 0.5f && rel_x <= btn_w * 0.5f &&
        rel_y >= btn_y - btn_h * 0.5f && rel_y <= btn_y + btn_h * 0.5f)
    {
        uint32_t craft_amount = game->witch_crafting_amount;
        if (craft_amount == 0) craft_amount = 1;

        uint8_t can_craft = 1;
        for (uint8_t i = 0; i < ing_count; ++i)
        {
            uint32_t total_req = cur_rec->petal_req[i] * craft_amount;
            if (game->inventory[cur_rec->petals[i]][selected_rarity] < total_req)
            {
                can_craft = 0;
                break;
            }
        }

        if (can_craft)
        {
            // Deduct petals
            for (uint8_t i = 0; i < ing_count; ++i)
            {
                game->inventory[cur_rec->petals[i]][selected_rarity] -= cur_rec->petal_req[i] * craft_amount;
            }

            if (cur_rec->is_petal_craft)
            {
                // Grant Elemental Petal
                game->inventory[cur_rec->result_petal_id][selected_rarity] += craft_amount;
            }
            else
            {
                // Grant potions of selected rarity
                game->potion_inventory[selected_recipe_id][selected_rarity] += craft_amount;
                rr_storage_save_potions(game);
            }
            rr_game_cache_data(game);

            // Trigger map cauldron bubbling animation & slide panel DOWN off-screen
            game->witch_cauldron_anim.active = 1;
            game->witch_cauldron_anim.start_time = game->daily_streak.local_timer;
            game->witch_cauldron_anim.duration = 2.8f;
            game->witch_cauldron_anim.potion_id = selected_recipe_id;
            game->witch_cauldron_anim.rarity = selected_rarity;
            game->witch_cauldron_anim.count = craft_amount;

            if (cur_rec->is_petal_craft)
            {
                snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                         "⚡ Into the crucible! The elements harmonize... Fused %u %s Elemental Petal(s)!",
                         craft_amount, s_rarity_labels[selected_rarity]);
            }
            else
            {
                snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                         "Into the cauldron they go! Simmer and bubble... Transmuting %s potions!",
                         s_rarity_labels[selected_rarity]);
            }
        }
        else
        {
            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "Alas! You lack sufficient %s petals for this transmutation. Hunt in the wild to gather more!",
                     s_rarity_labels[selected_rarity]);
        }
        return;
    }
}

static void witch_dialogue_modal_poll_events(struct rr_ui_element *this, struct rr_game *game)
{
    if (!witch_dialogue_modal_should_show(this, game))
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }
    game->focused = this;
    if (game->input_data->mouse_buttons_down_this_tick & 1)
        game->pressed = this;
}

struct rr_ui_element *rr_ui_witch_dialogue_modal_init(struct rr_game *game)
{
    (void)game;
    struct rr_ui_element *this = rr_ui_element_init();
    this->width = WITCH_BASE_WIDTH;
    this->height = WITCH_BASE_HEIGHT;
    this->should_show = witch_dialogue_modal_should_show;
    this->animate = witch_dialogue_modal_animate;
    this->on_render = witch_dialogue_modal_on_render;
    this->on_event = witch_dialogue_modal_on_event;
    this->poll_events = witch_dialogue_modal_poll_events;
    return this;
}
