#include <math.h>
#include <stdio.h>
#include <string.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>
#include <Client/Ui/Ui.h>

#include <Shared/Component/Health.h>
#include <Shared/StaticData.h>

static float sponge_display_lerp = 0.0f;
static struct rr_ui_element *sponge_tooltip = NULL;

bool rr_player_has_sponge(struct rr_game *game)
{
    if (!game->simulation_ready || game->cache.hide_ui ||
        !game->player_info || game->player_info->flower_id == RR_NULL_ENTITY)
        return false;
    for (uint32_t i = 0; i < game->player_info->slot_count; ++i)
    {
        if (game->player_info->slots[i].id == rr_petal_id_sponge)
        {
            float pool = rr_sponge_decode_damage(
                game->player_info->slots[i].client_health,
                game->player_info->slots[i].client_stack);
            if (pool > 0.0f || sponge_display_lerp > 0.5f)
                return true;
        }
    }
    return false;
}

static float s_sponge_curr_x = 0.0f;

static void sponge_update_pos(struct rr_ui_element *this, struct rr_game *game)
{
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

        uint8_t sponge_active = rr_player_has_sponge(game);
        uint8_t drop_active = rr_player_has_drop_buff(game);
        uint8_t active_potions = 0;
        for (uint8_t p = 1; p < 7; ++p)
        {
            if (game->potion_buffs[p].active && game->potion_buffs[p].seconds_left > 0.0f)
                active_potions++;
        }
        uint8_t water_active = rr_player_is_in_water(game);

        uint8_t total_active = drop_active + (sponge_active ? 1 : 0) +
                               active_potions + (water_active ? 1 : 0);
        if (total_active == 0) total_active = 1;

        // Drop bonus is rank 0, sponge is rank 1 when it is visible.
        uint8_t sponge_rank = drop_active ? 1 : 0;
        float target_x = center_x + ((float)sponge_rank - (float)(total_active - 1) * 0.5f) * 52.0f * scale;

        if (s_sponge_curr_x == 0.0f)
            s_sponge_curr_x = center_x; // Start from center then smoothly push outward

        s_sponge_curr_x += (target_x - s_sponge_curr_x) * 0.18f;

        this->abs_x = s_sponge_curr_x;
        this->abs_y = first_slot->abs_y - 54.0f * scale;
    }
}

static void sponge_display_animate(struct rr_ui_element *this, struct rr_game *game)
{
    sponge_update_pos(this, game);
}

static uint8_t sponge_display_should_show(struct rr_ui_element *this,
                                          struct rr_game *game)
{
    (void)this;
    return rr_player_has_sponge(game) ? 1 : 0;
}

static void sponge_display_poll_events(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    if (!sponge_display_should_show(this, game) || this->completely_hidden)
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }
    sponge_update_pos(this, game);
    rr_ui_element_check_if_focused(this, game);
}

static void sponge_display_on_event(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    if (!sponge_tooltip)
    {
        sponge_tooltip = rr_ui_set_background(
            rr_ui_v_container_init(
                rr_ui_tooltip_container_init(), 10, 5,
                rr_ui_set_justify(rr_ui_text_init("Sponge Shield", 16, 0xffff8888), -1, 0),
                rr_ui_set_justify(rr_ui_text_init("Absorbs damage taken", 13, 0xffffffff), -1, 0),
                NULL),
            0xcc301010);
        sponge_tooltip->stroke = 0xffe04040;
        sponge_tooltip->stroke_width = 2;
    }
    rr_ui_render_tooltip_above(this, sponge_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

static void sponge_display_on_render(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    int best_idx = -1;
    uint8_t best_rarity = 0;
    for (uint32_t i = 0; i < game->player_info->slot_count; ++i)
    {
        if (game->player_info->slots[i].id == rr_petal_id_sponge &&
            game->player_info->slots[i].rarity >= best_rarity)
        {
            best_rarity = game->player_info->slots[i].rarity;
            best_idx = i;
        }
    }
    if (best_idx < 0) return;

    struct rr_renderer *r = game->renderer;
    char num[24];
    float target = rr_sponge_decode_damage(
        game->player_info->slots[best_idx].client_health,
        game->player_info->slots[best_idx].client_stack);

    if (target > sponge_display_lerp)
    {
        sponge_display_lerp = target;
    }
    else
    {
        float diff = sponge_display_lerp - target;
        if (diff > 0.0f)
        {
            float step = diff * 0.35f;
            if (step < 0.5f || diff < 1.0f) step = diff;
            sponge_display_lerp -= step;
        }
    }
    if (target == 0.0f && sponge_display_lerp < 0.5f)
        sponge_display_lerp = 0.0f;
    float dpt = sponge_display_lerp;

    // Format number matching florr.io style (e.g. "1.21k", "1.7", "500", "2.5m")
    if (dpt >= 1000000.0f)
    {
        float m = dpt / 1000000.0f;
        if (m >= 100.0f)
            snprintf(num, sizeof(num), "%.0fm", m);
        else if (m >= 10.0f)
            snprintf(num, sizeof(num), "%.1fm", m);
        else
            snprintf(num, sizeof(num), "%.2fm", m);
    }
    else if (dpt >= 1000.0f)
    {
        float k = dpt / 1000.0f;
        if (k >= 100.0f)
            snprintf(num, sizeof(num), "%.0fk", k);
        else if (k >= 10.0f)
            snprintf(num, sizeof(num), "%.1fk", k);
        else
            snprintf(num, sizeof(num), "%.2fk", k);
    }
    else if (dpt >= 10.0f)
    {
        snprintf(num, sizeof(num), "%.0f", dpt);
    }
    else if (dpt > 0.05f)
    {
        snprintf(num, sizeof(num), "%.1f", dpt);
    }
    else
    {
        snprintf(num, sizeof(num), "0");
    }

    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(r, this->abs_x, this->abs_y);
    rr_renderer_scale(r, r->scale);

    // 1. Red circle background fill (#B74D42)
    rr_renderer_set_fill(r, 0xffb74d42);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 18.0f);
    rr_renderer_fill(r);

    // 2. Outer stroke border (#A5463C)
    rr_renderer_set_stroke(r, 0xffa5463c);
    rr_renderer_set_line_width(r, 2.6f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 18.0f);
    rr_renderer_stroke(r);

    // 3. Render Sponge Petal inside the circle (scaled to 0.625f, +25% from 0.50f)
    {
        struct rr_renderer_context_state st_petal;
        rr_renderer_context_state_init(r, &st_petal);
        rr_renderer_scale(r, 0.625f);
        rr_renderer_draw_petal(r, rr_petal_id_sponge, 0, best_rarity);
        rr_renderer_context_state_free(r, &st_petal);
    }

    // 4. Floating number text above the circle
    rr_renderer_set_text_align(r, 1);     // Center horizontally
    rr_renderer_set_text_baseline(r, 1);  // Middle baseline
    rr_renderer_set_text_size(r, 13.8f);
    rr_renderer_set_line_width(r, 2.8f);
    rr_renderer_set_stroke(r, 0xff1a1a1a);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_stroke_text(r, num, 0, -22.0f);
    rr_renderer_fill_text(r, num, 0, -22.0f);

    rr_renderer_context_state_free(r, &st);
}

struct rr_ui_element *rr_ui_sponge_display_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 45.0f;
    this->abs_height = this->height = 45.0f;
    this->no_reposition = 1;
    this->should_show = sponge_display_should_show;
    this->on_render = sponge_display_on_render;
    this->animate = sponge_display_animate;
    this->poll_events = sponge_display_poll_events;
    this->on_event = sponge_display_on_event;
    return this;
}
