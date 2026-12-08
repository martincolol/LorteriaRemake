#include <Client/Ui/Ui.h>

#include <math.h>
#include <stdlib.h>

#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>
#include <Shared/DesertWall.h>
#include <Shared/StaticData.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

bool rr_player_is_in_water(struct rr_game *game)
{
    if (!game->simulation_ready || game->cache.hide_ui)
        return false;
    struct rr_component_player_info *player_info = game->player_info;
    if (!player_info || player_info->arena == 0)
        return false;
    struct rr_component_arena *arena =
        rr_simulation_get_arena(game->simulation, player_info->arena);
    if (!arena || arena->biome != rr_biome_id_desert)
        return false;

    float px = (float)player_info->lerp_camera_x;
    float py = (float)player_info->lerp_camera_y;
    if (player_info->flower_id != RR_NULL_ENTITY &&
        rr_simulation_has_physical(game->simulation, player_info->flower_id))
    {
        struct rr_component_physical *phys =
            rr_simulation_get_physical(game->simulation, player_info->flower_id);
        if (phys)
        {
            px = phys->lerp_x;
            py = phys->lerp_y;
        }
    }

    float grid_size = RR_MAZES[rr_biome_id_desert].grid_size;

    return rr_trias_in_water(px, py, grid_size);
}

extern bool rr_player_has_sponge(struct rr_game *game);
static float s_water_curr_x = 0.0f;

static void oasis_update_pos(struct rr_ui_element *this, struct rr_game *game)
{
    if (!game->primary_loadout || game->primary_loadout->elements.size < 7)
        return;

    uint32_t slot_count = 10;
    if (game->player_info && game->player_info->slot_count > 0)
        slot_count = game->player_info->slot_count;
    if (slot_count > game->primary_loadout->elements.size - 2)
        slot_count = game->primary_loadout->elements.size - 2;

    // Elements in primary_loadout:
    // 0: "[X]" button
    // 1..slot_count: active slots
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

        // Water is rank after Drop Bonus, Sponge and all active Potions
        uint8_t water_rank = drop_active + (sponge_active ? 1 : 0) + active_potions;
        float target_x = center_x + ((float)water_rank - (float)(total_active - 1) * 0.5f) * 52.0f * scale;

        if (s_water_curr_x == 0.0f)
            s_water_curr_x = center_x;

        s_water_curr_x += (target_x - s_water_curr_x) * 0.18f;

        this->abs_x = s_water_curr_x;
        this->abs_y = first_slot->abs_y - 54.0f * scale;
    }
}

static void oasis_indicator_animate(struct rr_ui_element *this, struct rr_game *game)
{
    if (!rr_player_is_in_water(game))
        s_water_curr_x = 0.0f;
    oasis_update_pos(this, game);
}

static uint8_t oasis_indicator_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    return rr_player_is_in_water(game) ? 1 : 0;
}

static void oasis_indicator_poll_events(struct rr_ui_element *this, struct rr_game *game)
{
    if (!oasis_indicator_should_show(this, game) || this->completely_hidden)
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }
    oasis_update_pos(this, game);
    rr_ui_element_check_if_focused(this, game);
}

static void oasis_indicator_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    if (game->oasis_tooltip)
    {
        rr_ui_render_tooltip_above(this, game->oasis_tooltip, game);
        game->cursor = rr_game_cursor_pointer;
    }
}

static void oasis_indicator_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *r = game->renderer;
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(r, this->abs_x, this->abs_y);
    rr_renderer_scale(r, r->scale);

    // Active buff aura glow pulsing while standing in water
    static float pulse_t = 0.0f;
    pulse_t += 0.1f;
    float pulse = 0.5f + 0.5f * sinf(pulse_t);
    rr_renderer_set_fill(r, 0x484cd1db);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 25.0f + pulse * 4.0f);
    rr_renderer_fill(r);

    // 1. Shoreline dark soil / mud ring
    rr_renderer_set_fill(r, 0xff7E4935);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 20.0f);
    rr_renderer_fill(r);

    // 2. Sand rim
    rr_renderer_set_fill(r, 0xffD2AA67);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 16.5f);
    rr_renderer_fill(r);

    // 3. Oasis teal water
    rr_renderer_set_fill(r, 0xff257d87);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 13.5f);
    rr_renderer_fill(r);

    // 4. Inner turquoise water ripple
    rr_renderer_set_fill(r, 0x704cd1db);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 8.0f);
    rr_renderer_fill(r);

    // 5. Center water lily leaf & lotus flower
    rr_renderer_set_fill(r, 0xff53633A);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 1.2f, -1.2f, 4.5f);
    rr_renderer_fill(r);

    rr_renderer_set_fill(r, 0xfffcdbe4);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 1.2f, -1.2f, 2.4f);
    rr_renderer_fill(r);

    // 6. Crisp outer stroke
    rr_renderer_set_stroke(r, 0xff4cd1db);
    rr_renderer_set_line_width(r, 3.0f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 20.0f);
    rr_renderer_stroke(r);

    rr_renderer_context_state_free(r, &st);
}

struct rr_ui_element *rr_ui_oasis_status_indicator_init(struct rr_game *game)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 54.0f;
    this->abs_height = this->height = 54.0f;
    this->no_reposition = 1;
    this->data = game;
    this->poll_events = oasis_indicator_poll_events;
    this->animate = oasis_indicator_animate;
    this->on_render = oasis_indicator_on_render;
    this->on_event = oasis_indicator_on_event;
    this->should_show = oasis_indicator_should_show;
    return this;
}
