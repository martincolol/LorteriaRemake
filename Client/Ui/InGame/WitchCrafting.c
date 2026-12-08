#include <Client/Ui/InGame/WitchCrafting.h>
#include <Client/Ui/Engine.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Renderer/RenderWitchNPC.h>
#include <Client/InputData.h>
#include <Client/Storage.h>
#include <Client/Assets/RenderFunctions.h>
#include <Shared/Bitset.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static uint8_t witch_crafting_modal_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (game->witch_crafting_open)
    {
        game->witch_dialogue_open = 1;
        game->witch_crafting_open = 0;
    }
    return 0;
}

static float s_craft_open_lerp = 0.0f;

static void witch_crafting_modal_animate(struct rr_ui_element *this, struct rr_game *game)
{
    if (!game->renderer)
        return;

    float scale = game->renderer->scale > 0.05f ? game->renderer->scale : 1.0f;
    float scr_w = (float)game->renderer->width / scale;
    float scr_h = (float)game->renderer->height / scale;

    float base_w = 460.0f;
    float base_h = 300.0f;
    float ui_scale = fminf(1.0f, fminf((scr_w - 24.0f) / base_w, (scr_h - 24.0f) / base_h));
    if (ui_scale < 0.60f) ui_scale = 0.60f;

    this->width = base_w;
    this->height = base_h;
    this->abs_width = base_w * scale * ui_scale;
    this->abs_height = base_h * scale * ui_scale;
    this->abs_x = (float)game->renderer->width * 0.5f;
    this->abs_y = (float)game->renderer->height * 0.5f;

    if (game->witch_crafting_open)
    {
        // Smooth spring pop-in lerp
        s_craft_open_lerp += (1.0f - s_craft_open_lerp) * 0.28f;
        if (rr_bitset_get_bit(game->input_data->keys_pressed_this_tick, 27)) // Escape
        {
            game->witch_crafting_open = 0;
            s_craft_open_lerp = 0.0f;
        }
    }
    else
    {
        s_craft_open_lerp = 0.0f;
    }

    if (game->witch_crafting_amount == 0)
        game->witch_crafting_amount = 1;
}

static void witch_crafting_modal_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *r = game->renderer;
    float scale = r->scale > 0.05f ? r->scale : 1.0f;
    float scr_w = (float)r->width / scale;
    float scr_h = (float)r->height / scale;

    float base_w = 460.0f;
    float base_h = 300.0f;
    float ui_scale = fminf(1.0f, fminf((scr_w - 24.0f) / base_w, (scr_h - 24.0f) / base_h));
    if (ui_scale < 0.60f) ui_scale = 0.60f;

    // Pop-in spring scale animation
    float anim_factor = 0.82f + 0.18f * s_craft_open_lerp;
    float t = game->daily_streak.local_timer;

    float w = base_w;
    float h = base_h;
    float half_w = w * 0.5f;
    float half_h = h * 0.5f;
    uint8_t rarity = game->witch_crafting_rarity;

    // 1. Fullscreen Dim Backdrop (Click outside closes modal)
    struct rr_renderer_context_state bg_st;
    rr_renderer_context_state_init(r, &bg_st);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_set_fill(r, 0x90090611);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, 0, 0, (float)r->width, (float)r->height);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &bg_st);

    // 2. Modal Frame Centered at Screen Center with Pop-In Animation
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(r, &state);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(r, (float)r->width * 0.5f, (float)r->height * 0.5f);
    rr_renderer_scale(r, scale * ui_scale * anim_factor);

    float corner_radius = h * 0.04f; // 4% subtle rounded corners

    // Modal Background (Sleek dark violet with amber gold border)
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -half_w, -half_h, w, h, corner_radius);
    rr_renderer_set_fill(r, 0xf6160e24);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_set_stroke(r, 0xffffa726); // Warm Amber Gold
    rr_renderer_stroke(r);

    // Inner subtle panel bevel
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -half_w + 3.0f, -half_h + 3.0f, w - 6.0f, h - 6.0f, corner_radius * 0.8f);
    rr_renderer_set_line_width(r, 1.2f);
    rr_renderer_set_stroke(r, 0x33ffffff);
    rr_renderer_stroke(r);

    // Header bar
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -half_w + 5.0f, -half_h + 5.0f, w - 10.0f, 38.0f, 4.0f);
    rr_renderer_set_fill(r, 0xff28173e);
    rr_renderer_fill(r);

    // Decorative mini cauldron icons on header
    rr_renderer_set_text_align(r, 1);
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_size(r, 16.5f);
    rr_renderer_set_fill(r, 0xffffe082);
    rr_renderer_fill_text(r, "⚗️ Witch's Alchemical Brewer 🧪", 0, -half_h + 23.0f);

    // Close Button [X] at top-right
    float close_size = 24.0f;
    float close_x = half_w - close_size * 0.5f - 8.0f;
    float close_y = -half_h + 23.0f;

    float center_x = (float)r->width * 0.5f;
    float center_y = (float)r->height * 0.5f;
    float eff_scale = scale * ui_scale * anim_factor;
    float mouse_x = (game->input_data->mouse_x - center_x) / eff_scale;
    float mouse_y = (game->input_data->mouse_y - center_y) / eff_scale;
    uint8_t hover_close = (fabsf(mouse_x - close_x) <= close_size * 0.5f &&
                           fabsf(mouse_y - close_y) <= close_size * 0.5f);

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

    // Subtitle recipe description (English)
    rr_renderer_set_text_size(r, 11.5f);
    rr_renderer_set_fill(r, 0xffd1c4e9);
    rr_renderer_fill_text(r, "Recipe: 1 Droplet Petal + 1 Feather Petal  ➔  1 Swiftness Potion (+10% Speed)",
                          0, -half_h + 58.0f);

    uint32_t droplet_count = game->inventory[rr_petal_id_droplet][rarity];
    uint32_t feather_count = game->inventory[rr_petal_id_feather][rarity];
    uint32_t craft_amount = game->witch_crafting_amount;

    // Slots container
    float slots_y = -half_h + 114.0f;
    float slot_size = 56.0f;

    // Slot 1: Droplet Petal
    float slot1_x = -130.0f;
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, slot1_x - slot_size * 0.5f, slots_y - slot_size * 0.5f,
                           slot_size, slot_size, 6.0f);
    rr_renderer_set_fill(r, 0xff231735);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.2f);
    rr_renderer_set_stroke(r, (droplet_count >= craft_amount) ? 0xff4caf50 : 0xffe53935);
    rr_renderer_stroke(r);

    // Draw Droplet Petal inside Slot 1
    struct rr_renderer_context_state s1_st;
    rr_renderer_context_state_init(r, &s1_st);
    rr_renderer_translate(r, slot1_x, slots_y);
    rr_renderer_scale(r, 0.85f);
    rr_renderer_draw_static_petal(r, rr_petal_id_droplet, rarity, 0);
    rr_renderer_context_state_free(r, &s1_st);

    // Droplet count
    char s1_buf[32];
    snprintf(s1_buf, sizeof(s1_buf), "%u / %u", droplet_count, craft_amount);
    rr_renderer_set_text_align(r, 1);
    rr_renderer_set_text_size(r, 11.5f);
    rr_renderer_set_fill(r, (droplet_count >= craft_amount) ? 0xffa5d6a7 : 0xffef9a9a);
    rr_renderer_fill_text(r, s1_buf, slot1_x, slots_y + 38.0f);

    // Plus sign "+" with glowing pulse
    float plus_pulse = 0.85f + 0.15f * sinf(t * 3.5f);
    rr_renderer_set_text_size(r, 21.0f * plus_pulse);
    rr_renderer_set_fill(r, 0xffffca28);
    rr_renderer_fill_text(r, "+", -68.0f, slots_y);

    // Slot 2: Feather Petal
    float slot2_x = -8.0f;
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, slot2_x - slot_size * 0.5f, slots_y - slot_size * 0.5f,
                           slot_size, slot_size, 6.0f);
    rr_renderer_set_fill(r, 0xff231735);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.2f);
    rr_renderer_set_stroke(r, (feather_count >= craft_amount) ? 0xff4caf50 : 0xffe53935);
    rr_renderer_stroke(r);

    // Draw Feather Petal inside Slot 2
    struct rr_renderer_context_state s2_st;
    rr_renderer_context_state_init(r, &s2_st);
    rr_renderer_translate(r, slot2_x, slots_y);
    rr_renderer_scale(r, 0.85f);
    rr_renderer_draw_static_petal(r, rr_petal_id_feather, rarity, 0);
    rr_renderer_context_state_free(r, &s2_st);

    // Feather count
    char s2_buf[32];
    snprintf(s2_buf, sizeof(s2_buf), "%u / %u", feather_count, craft_amount);
    rr_renderer_set_text_size(r, 11.5f);
    rr_renderer_set_fill(r, (feather_count >= craft_amount) ? 0xffa5d6a7 : 0xffef9a9a);
    rr_renderer_fill_text(r, s2_buf, slot2_x, slots_y + 38.0f);

    // Animated Transmutation Beam / Arrow (➔ / »»)
    float arrow_pulse = 0.65f + 0.35f * sinf(t * 5.0f);
    rr_renderer_set_text_size(r, 22.0f);
    rr_renderer_set_fill(r, (droplet_count >= craft_amount && feather_count >= craft_amount) ?
                         0xffffca28 : 0xff887d99);
    rr_renderer_fill_text(r, "➔", 54.0f, slots_y);

    // Glowing energy chevrons moving along the path
    float chev_x = 42.0f + fmodf(t * 30.0f, 24.0f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, chev_x, slots_y, 2.5f * arrow_pulse);
    rr_renderer_set_fill(r, 0xffffe082);
    rr_renderer_fill(r);

    // Result Slot: Swiftness Potion Bottle
    float slot3_x = 120.0f;
    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, slot3_x - slot_size * 0.5f, slots_y - slot_size * 0.5f,
                           slot_size, slot_size, 6.0f);
    rr_renderer_set_fill(r, 0xff321f44);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.5f);
    rr_renderer_set_stroke(r, 0xffffb74d);
    rr_renderer_stroke(r);

    // Glowing alchemical magic aura behind the potion bottle
    float aura_pulse = 1.0f + 0.12f * sinf(t * 4.0f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, slot3_x, slots_y, 20.0f * aura_pulse);
    rr_renderer_set_fill(r, 0x33ffa726);
    rr_renderer_fill(r);

    // Floating sparkle bubbles drifting upwards from the bottle
    for (int p = 0; p < 3; ++p)
    {
        float p_t = t * 1.8f + p * 1.1f;
        float p_phase = fmodf(p_t, 1.8f) / 1.8f;
        float px = slot3_x + sinf(p_t * 3.5f) * 11.0f;
        float py = slots_y - 8.0f - p_phase * 22.0f;
        float pr = (1.0f - p_phase) * 2.8f;
        if (pr > 0.4f)
        {
            rr_renderer_begin_path(r);
            rr_renderer_arc(r, px, py, pr);
            rr_renderer_set_fill(r, 0x88ffa726);
            rr_renderer_fill(r);
        }
    }

    // Render Potion Bottle inside Result Slot with gentle floating bob
    float potion_bob = sinf(t * 3.2f) * 2.5f;
    struct rr_renderer_context_state s3_st;
    rr_renderer_context_state_init(r, &s3_st);
    rr_renderer_translate(r, slot3_x, slots_y + potion_bob);
    render_potion_bottle(r, RR_POTION_SWIFTNESS, rarity, 0.84f);
    rr_renderer_context_state_free(r, &s3_st);

    // Result stack count
    char s3_buf[32];
    snprintf(s3_buf, sizeof(s3_buf), "x%u", craft_amount);
    rr_renderer_set_text_size(r, 12.0f);
    rr_renderer_set_fill(r, 0xffffe082);
    rr_renderer_fill_text(r, s3_buf, slot3_x, slots_y + 38.0f);

    // Multiplier Selector Buttons: [1] [5] [10] [MAX]
    float mult_y = half_h - 96.0f;
    float mult_btn_w = 58.0f;
    float mult_btn_h = 30.0f;
    float mult_xs[4] = {-105.0f, -35.0f, 35.0f, 105.0f};
    const char *mult_labels[4] = {"1", "5", "10", "MAX"};

    uint32_t max_possible = (droplet_count < feather_count) ? droplet_count : feather_count;
    if (max_possible == 0) max_possible = 1;

    for (int i = 0; i < 4; ++i)
    {
        uint8_t is_selected = 0;
        if (i == 0 && craft_amount == 1) is_selected = 1;
        else if (i == 1 && craft_amount == 5) is_selected = 1;
        else if (i == 2 && craft_amount == 10) is_selected = 1;
        else if (i == 3 && craft_amount == max_possible && craft_amount > 10) is_selected = 1;

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, mult_xs[i] - mult_btn_w * 0.5f, mult_y - mult_btn_h * 0.5f,
                               mult_btn_w, mult_btn_h, 4.0f);
        rr_renderer_set_fill(r, is_selected ? 0xffffa726 : 0xff352549);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 1.6f);
        rr_renderer_set_stroke(r, is_selected ? 0xffffffff : 0xff5a4378);
        rr_renderer_stroke(r);

        rr_renderer_set_text_size(r, 12.0f);
        rr_renderer_set_fill(r, is_selected ? 0xff1e1108 : 0xffffffff);
        rr_renderer_fill_text(r, mult_labels[i], mult_xs[i], mult_y);
    }

    // Main Brew Button [Brew / Craft] with pulsating breathing aura
    float brew_btn_w = 210.0f;
    float brew_btn_h = 42.0f;
    float brew_btn_y = half_h - 42.0f;

    uint8_t can_craft = (droplet_count >= craft_amount && feather_count >= craft_amount && craft_amount > 0);

    // Glowing aura behind button when ready
    if (can_craft)
    {
        float btn_pulse = 0.5f + 0.5f * sinf(t * 4.5f);
        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, -brew_btn_w * 0.5f - 4.0f * btn_pulse,
                               brew_btn_y - brew_btn_h * 0.5f - 3.0f * btn_pulse,
                               brew_btn_w + 8.0f * btn_pulse,
                               brew_btn_h + 6.0f * btn_pulse, 7.0f);
        rr_renderer_set_fill(r, 0x4443a047);
        rr_renderer_fill(r);
    }

    rr_renderer_begin_path(r);
    rr_renderer_round_rect(r, -brew_btn_w * 0.5f, brew_btn_y - brew_btn_h * 0.5f,
                           brew_btn_w, brew_btn_h, 5.0f);
    rr_renderer_set_fill(r, can_craft ? 0xff43a047 : 0xff423b4f); // Vibrant Green if ready
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, can_craft ? 0xffffffff : 0xff615770);
    rr_renderer_stroke(r);

    rr_renderer_set_text_size(r, 14.5f);
    rr_renderer_set_fill(r, can_craft ? 0xffffffff : 0xffaaaaaa);
    rr_renderer_fill_text(r, can_craft ? "🧪 Brew Potion" : "Not Enough Petals", 0, brew_btn_y);

    rr_renderer_context_state_free(r, &state);
}

static void witch_crafting_modal_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    if (!(game->input_data->mouse_buttons_up_this_tick & 1))
        return;

    float scale = game->renderer ? game->renderer->scale : 1.0f;
    if (scale <= 0.05f) scale = 1.0f;

    float scr_w = (float)game->renderer->width / scale;
    float scr_h = (float)game->renderer->height / scale;

    float base_w = 460.0f;
    float base_h = 300.0f;
    float ui_scale = fminf(1.0f, fminf((scr_w - 24.0f) / base_w, (scr_h - 24.0f) / base_h));
    if (ui_scale < 0.60f) ui_scale = 0.60f;

    float mouse_x = game->input_data->mouse_x;
    float mouse_y = game->input_data->mouse_y;
    float center_x = (float)game->renderer->width * 0.5f;
    float center_y = (float)game->renderer->height * 0.5f;
    float eff_scale = scale * ui_scale;

    float rel_x = (mouse_x - center_x) / eff_scale;
    float rel_y = (mouse_y - center_y) / eff_scale;

    float half_w = base_w * 0.5f;
    float half_h = base_h * 0.5f;
    uint8_t rarity = game->witch_crafting_rarity;

    // Check click outside modal frame -> close
    if (fabsf(rel_x) > half_w || fabsf(rel_y) > half_h)
    {
        game->witch_crafting_open = 0;
        return;
    }

    // Check Close Button [X]
    float close_size = 24.0f;
    float close_x = half_w - close_size * 0.5f - 6.0f;
    float close_y = -half_h + 20.0f;
    if (fabsf(rel_x - close_x) <= close_size * 0.75f &&
        fabsf(rel_y - close_y) <= close_size * 0.75f)
    {
        game->witch_crafting_open = 0;
        return;
    }

    uint32_t droplet_count = game->inventory[rr_petal_id_droplet][rarity];
    uint32_t feather_count = game->inventory[rr_petal_id_feather][rarity];
    uint32_t max_possible = (droplet_count < feather_count) ? droplet_count : feather_count;
    if (max_possible == 0) max_possible = 1;

    // Check Multiplier Buttons [1] [5] [10] [MAX]
    float mult_y = half_h - 96.0f;
    float mult_btn_w = 58.0f;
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
            return;
        }
    }

    // Check [Brew Potion] button click
    float brew_btn_w = 200.0f;
    float brew_btn_h = 42.0f;
    float brew_btn_y = half_h - 42.0f;

    if (rel_x >= -brew_btn_w * 0.5f && rel_x <= brew_btn_w * 0.5f &&
        rel_y >= brew_btn_y - brew_btn_h * 0.5f && rel_y <= brew_btn_y + brew_btn_h * 0.5f)
    {
        uint32_t craft_amount = game->witch_crafting_amount;
        if (droplet_count >= craft_amount && feather_count >= craft_amount && craft_amount > 0)
        {
            // 1. Immediately close panel
            game->witch_crafting_open = 0;

            // 2. Deduct petals
            game->inventory[rr_petal_id_droplet][rarity] -= craft_amount;
            game->inventory[rr_petal_id_feather][rarity] -= craft_amount;

            // 3. Grant brewed potions into potion inventory
            game->potion_inventory[RR_POTION_SWIFTNESS][rarity] += craft_amount;
            rr_storage_save_potions(game);

            // 4. Trigger per-client brewing animation on the Cauldron!
            game->witch_cauldron_anim.active = 1;
            game->witch_cauldron_anim.start_time = game->daily_streak.local_timer;
            game->witch_cauldron_anim.duration = 2.6f;
            game->witch_cauldron_anim.potion_id = RR_POTION_SWIFTNESS;
            game->witch_cauldron_anim.rarity = rarity;
            game->witch_cauldron_anim.count = craft_amount;

            snprintf(game->witch_dialogue_custom_msg, sizeof(game->witch_dialogue_custom_msg),
                     "Brewing complete! Crafted Swiftness Potion x%u!", craft_amount);
        }
        return;
    }
}

static void witch_crafting_modal_poll_events(struct rr_ui_element *this, struct rr_game *game)
{
    if (!witch_crafting_modal_should_show(this, game))
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }
    witch_crafting_modal_animate(this, game);
    rr_ui_element_check_if_focused(this, game);
}

struct rr_ui_element *rr_ui_witch_crafting_modal_init(struct rr_game *game)
{
    (void)game;
    struct rr_ui_element *this = rr_ui_element_init();
    this->width = 460.0f;
    this->height = 300.0f;
    this->should_show = witch_crafting_modal_should_show;
    this->animate = witch_crafting_modal_animate;
    this->on_render = witch_crafting_modal_on_render;
    this->on_event = witch_crafting_modal_on_event;
    this->poll_events = witch_crafting_modal_poll_events;
    return this;
}
